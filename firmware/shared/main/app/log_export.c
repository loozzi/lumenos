/*
 * SPDX-FileCopyrightText: 2026 mindreset
 * SPDX-License-Identifier: Apache-2.0
 *
 * 中文：捕获日志并导出SD诊断文件；文件I/O必须在环形缓冲锁外。
 * English: Capture logs and export SD diagnostics; keep file I/O outside the ring-buffer lock.
 */

#include "log_export.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include "read_pico_transfer.h"
#if DPREADER_BOARD_METALIO47
#include "metalio_cpu.h"
#include "metalio_sleep.h"
#include "esp_clk_tree.h"
#endif

#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_app_format.h"
#include "esp_ota_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "read_pico_sd.h"
#include "read_pico_crashlog.h"
#include "read_pico_pmu.h"
#include "ble_page_turner.h"
#include "crash_note.h"
#include "settings.h"
#include "battery_guard.h"
#if DPREADER_BOARD_METALIO47
#include "metalio_power_stats.h"
#include "metalio_gauge.h"
#include <stdlib.h>
#endif

#define LOG_BUF_SIZE (32 * 1024)

#if DPREADER_BOARD_METALIO47 && defined(ESP_PLATFORM)
#include "esp_attr.h"
#include "esp_private/cache_utils.h"
// PSRAM在app_main前初始化；cache关闭时不捕获/读取外部环形缓冲。
// PSRAM is ready before app_main; do not capture/read the external ring with cache suspended.
static EXT_RAM_BSS_ATTR char s_log_buf[LOG_BUF_SIZE];
static bool log_ring_accessible(void) { return spi_flash_cache_enabled(); }
#else
static char s_log_buf[LOG_BUF_SIZE];
static bool log_ring_accessible(void) { return true; }
#endif
static size_t s_log_head = 0;
static size_t s_log_total_written = 0;
static portMUX_TYPE s_log_lock = portMUX_INITIALIZER_UNLOCKED;
static vprintf_like_t s_prev_vprintf = NULL;
static bool s_in_vprintf = false;

static int log_export_vprintf(const char *fmt, va_list args) {
    if (!fmt) return 0;

    // Call through to previous vprintf first so serial/USB console is uninterrupted
    va_list args_copy;
    va_copy(args_copy, args);
    int ret = 0;
    if (s_prev_vprintf) {
        ret = s_prev_vprintf(fmt, args);
    } else {
        ret = vprintf(fmt, args);
    }

    // Guard against recursive calls
    if (s_in_vprintf || !log_ring_accessible()) {
        va_end(args_copy);
        return ret;
    }
    s_in_vprintf = true;

    char temp[256];
    int len = vsnprintf(temp, sizeof(temp), fmt, args_copy);
    va_end(args_copy);

    if (len > 0) {
        if ((size_t)len >= sizeof(temp)) len = (int)(sizeof(temp) - 1);

        portENTER_CRITICAL(&s_log_lock);
        for (int i = 0; i < len; ++i) {
            s_log_buf[s_log_head] = temp[i];
            s_log_head = (s_log_head + 1) % LOG_BUF_SIZE;
        }
        s_log_total_written += (size_t)len;
        portEXIT_CRITICAL(&s_log_lock);
    }

    s_in_vprintf = false;
    return ret;
}

void log_export_init(void) {
    if (s_prev_vprintf == NULL) {
        s_prev_vprintf = esp_log_set_vprintf(log_export_vprintf);
        ESP_LOGI("log_export", "Log capture initialized (buffer size=%u KB)", (unsigned)(LOG_BUF_SIZE / 1024));
    }
}

int log_export_get_recent(char *out, size_t max_len) {
    if (!out || max_len == 0) return 0;
    if(!log_ring_accessible()){out[0]=0;return 0;}
    out[0] = 0;

    portENTER_CRITICAL(&s_log_lock);
    size_t count = s_log_total_written < LOG_BUF_SIZE ? s_log_total_written : LOG_BUF_SIZE;
    if (count == 0) {
        portEXIT_CRITICAL(&s_log_lock);
        return 0;
    }

    size_t take = count;
    if (take >= max_len) take = max_len - 1;

    // Read backward or from head - take
    size_t start = (s_log_head + LOG_BUF_SIZE - take) % LOG_BUF_SIZE;
    for (size_t i = 0; i < take; ++i) {
        out[i] = s_log_buf[(start + i) % LOG_BUF_SIZE];
    }
    out[take] = 0;
    portEXIT_CRITICAL(&s_log_lock);

    return (int)take;
}

void log_export_clear(void) {
    if(!log_ring_accessible())return;
    portENTER_CRITICAL(&s_log_lock);
    s_log_head = 0;
    s_log_total_written = 0;
    memset(s_log_buf, 0, sizeof(s_log_buf));
    portEXIT_CRITICAL(&s_log_lock);
}

// 锁内只复制固定大小快照，不执行SD/日志调用。/ Copy a bounded snapshot under the lock, without SD or logging calls.
static size_t log_snapshot(char *out) {
    if(!log_ring_accessible())return 0;
    portENTER_CRITICAL(&s_log_lock);
    size_t count=s_log_total_written<LOG_BUF_SIZE?s_log_total_written:LOG_BUF_SIZE;
    size_t start=(s_log_head+LOG_BUF_SIZE-count)%LOG_BUF_SIZE;
    size_t first=count<LOG_BUF_SIZE-start?count:LOG_BUF_SIZE-start;
    memcpy(out,s_log_buf+start,first);
    memcpy(out+first,s_log_buf,count-first);
    portEXIT_CRITICAL(&s_log_lock);
    return count;
}

void log_export_heap_checkpoint(const char *phase) {
    ESP_LOGI("heap", "%s internal free=%u min=%u largest=%u; psram free=%u min=%u largest=%u",
        phase?phase:"checkpoint",
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
        (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT),
        (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
}

esp_err_t log_export_to_sd(char *out_path, size_t out_path_size, char *err_msg, size_t err_msg_size) {
    log_export_heap_checkpoint("log_export.begin");
    read_pico_sd_info_t sd = {0};
    esp_err_t err = read_pico_sd_get_info(&sd);
    if (err != ESP_OK || !sd.mounted) {
        if (err_msg && err_msg_size) {
            snprintf(err_msg, err_msg_size, "Chưa lắp thẻ nhớ hoặc thẻ nhớ lỗi");
        }
        return ESP_ERR_INVALID_STATE;
    }

    const char *target = "/sdcard/dpreader_log.txt";
    const char *temporary = "/sdcard/dpreader_log.tmp";
    const char *previous = "/sdcard/dpreader_log.old";
    if (out_path && out_path_size) {
        snprintf(out_path, out_path_size, "%s", target);
    }

    // 不使用32KB任务栈数组；内存不足时返回错误，不能进入持锁写文件路径。
    // Avoid a 32KB task-stack array; return an allocation error rather than writing while locked.
    char *snapshot=heap_caps_malloc(LOG_BUF_SIZE,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!snapshot)snapshot=heap_caps_malloc(LOG_BUF_SIZE,MALLOC_CAP_8BIT);
    if(!snapshot){
        if(err_msg&&err_msg_size)snprintf(err_msg,err_msg_size,"Không đủ bộ nhớ để xuất log");
        return ESP_ERR_NO_MEM;
    }
    log_export_heap_checkpoint("log_export.snapshot");
    size_t snapshot_size=log_snapshot(snapshot);
    // 上次发布中断时先恢复旧日志；新文件写完前不触碰现有日志。
    // Recover an interrupted publish first; leave existing bytes untouched until the new write completes.
    struct stat old_info;
    if(stat(target,&old_info)!=0 && errno==ENOENT && stat(previous,&old_info)==0 && rename(previous,target)!=0) {
        heap_caps_free(snapshot);
        if(err_msg&&err_msg_size)snprintf(err_msg,err_msg_size,"Không thể khôi phục log cũ");
        return ESP_FAIL;
    }
    FILE *f = fopen(temporary, "w");
    if (!f) {
        heap_caps_free(snapshot);
        if (err_msg && err_msg_size) {
            snprintf(err_msg, err_msg_size, "Không thể tạo file trên thẻ nhớ");
        }
        return ESP_FAIL;
    }

    // 1. Header & Version
    const esp_app_desc_t *app_desc = esp_app_get_description();
    fprintf(f, "========================================================\n");
    fprintf(f, "LumenOS System & Diagnostic Log\n");
    fprintf(f, "Board: Metalio E-Ink4 Plus (ESP32-S31)\n");
    if (app_desc) {
        fprintf(f, "Firmware: %s\n", app_desc->version);
        fprintf(f, "Project: %s\n", app_desc->project_name);
        fprintf(f, "IDF Version: %s\n", app_desc->idf_ver);
        fprintf(f, "Build Date/Time: %s %s\n", app_desc->date, app_desc->time);
    }
    time_t now_sec = time(NULL);
    struct tm ti;
    localtime_r(&now_sec, &ti);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &ti);
    fprintf(f, "Export Time: %s (UTC+7)\n", time_str);
    fprintf(f, "Uptime: %lu ms\n", (unsigned long)(esp_timer_get_time() / 1000));
    fprintf(f, "========================================================\n\n");

    // 2. Hardware & Memory
    fprintf(f, "[1. HARDWARE & MEMORY]\n");
    fprintf(f, "Free Internal Heap: %u bytes\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    fprintf(f, "Min Free Internal Heap: %u bytes\n", (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
    fprintf(f, "Total PSRAM: %u bytes\n", (unsigned)heap_caps_get_total_size(MALLOC_CAP_SPIRAM));
    fprintf(f, "Free PSRAM: %u bytes\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    const pmu_snapshot_t *pmu = read_pico_pmu_get();
    if (pmu) {
        int pct = pmu_battery_percent(pmu);
        bool chg = pmu_battery_charging(pmu);
        fprintf(f, "Battery: %d%% (%u mV), Charging: %s\n",
                pct >= 0 ? pct : 0, (unsigned)pmu->battery_mv, chg ? "YES" : "NO");
    } else {
        fprintf(f, "Battery: No PMU snapshot\n");
    }
#if DPREADER_BOARD_METALIO47
    metalio_cpu_stats_t cpu=metalio_cpu_stats();
    uint32_t hz=0;
    esp_err_t clock_err=esp_clk_tree_src_get_freq_hz(SOC_MOD_CLK_CPU,ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED,&hz);
    fprintf(f,"CPU: MHz=%lu clock_result=%d DFS=%u pinned=%u unsafe=%u idle=%lu rejected=%lu wakes=%lu leases=%lu faults=%lu last_error=%d\n",
        (unsigned long)(hz/1000000),clock_err,cpu.enabled,cpu.ui_pinned,cpu.unsafe,
        (unsigned long)cpu.idle_windows,(unsigned long)cpu.rejected,(unsigned long)cpu.wakes,
        (unsigned long)cpu.leases,(unsigned long)cpu.faults,cpu.last_error);
    // 用户2026-11-25：导出电量/延迟计数，供用户在真机上自行估算耗电。
    // User 2026-11-25: export power/latency counters so the user can estimate drain on the device.
    metalio_power_stats_t power=metalio_power_stats(esp_timer_get_time());
    fprintf(f,"Power: wait_idle_ms=%llu waits_idle=%lu wait_legacy_ms=%llu waits_legacy=%lu\n",
        (unsigned long long)power.wait_idle_ms,(unsigned long)power.waits_idle,
        (unsigned long long)power.wait_legacy_ms,(unsigned long)power.waits_legacy);
    fprintf(f,"Power: scans GC=%lu GL=%lu DU=%lu light_sleeps=%lu light_sleep_ms=%llu maintenance_wakes=%lu\n",
        (unsigned long)power.scans[METALIO_SCAN_GC],(unsigned long)power.scans[METALIO_SCAN_GL],(unsigned long)power.scans[METALIO_SCAN_DU],
        (unsigned long)power.light_sleeps,(unsigned long long)power.light_sleep_ms,(unsigned long)power.maintenance_wakes);
    fprintf(f,"Power: lamp_on_ms=%llu lamp_level_ms=%llu locks=%lu lock_soc=%d lock_mv=%u unlock_soc=%d unlock_mv=%u battery_level=%u remaining_min=%d\n",
        (unsigned long long)power.lamp_on_ms,(unsigned long long)power.lamp_level_ms,(unsigned long)power.locks,
        power.lock_soc,(unsigned)power.lock_mv,power.unlock_soc,(unsigned)power.unlock_mv,
        (unsigned)battery_guard_level(),battery_guard_remaining_minutes());
    // 1.6.6：BQ27220实测平均电流（阅读/其他/锁屏）与电量计快照。/ 1.6.6: measured BQ27220 average current (reading/other/lock) and gauge snapshot.
    fprintf(f,"Power: avg_ma reading=%d other=%d locked=%d reading_ms=%llu other_ms=%llu lock_drain_mah=%lu lock_drain_ms=%llu locks_counted=%lu\n",
        metalio_power_average_ma(&power,METALIO_POWER_CTX_READING),metalio_power_average_ma(&power,METALIO_POWER_CTX_OTHER),
        metalio_power_average_ma(&power,METALIO_POWER_CTX_LOCKED),
        (unsigned long long)power.ctx_ms[METALIO_POWER_CTX_READING],(unsigned long long)power.ctx_ms[METALIO_POWER_CTX_OTHER],
        (unsigned long)power.lock_drain_mah,(unsigned long long)power.lock_drain_ms,(unsigned long)power.lock_drain_samples);
    metalio_gauge_t gauge;
    if(metalio_gauge_get(&gauge))
        fprintf(f,"Gauge: avg_ma=%d tte_min=%u ttf_min=%u remaining_mah=%u full_mah=%u design_mah=%u soh=%u cycles=%u temp_c=%s%d.%d status=%04x plugged=%u full=%u health_valid=%u seq=%lu\n",
            gauge.average_ma,(unsigned)gauge.time_to_empty,(unsigned)gauge.time_to_full,(unsigned)gauge.remaining_mah,
            (unsigned)gauge.full_mah,(unsigned)gauge.design_mah,(unsigned)gauge.health_percent,(unsigned)gauge.cycles,
            gauge.temp_decic<0?"-":"",abs(gauge.temp_decic)/10,abs(gauge.temp_decic)%10,(unsigned)gauge.status,gauge.plugged,gauge.full,gauge.health_valid,(unsigned long)gauge.seq);
    else fprintf(f,"Gauge: unavailable\n");
    static const char *const latency_names[METALIO_LATENCY_COUNT]={"turn","ui","unlock","boot","open","chapter"};
    for(unsigned k=0;k<METALIO_LATENCY_COUNT;++k) {
        const uint32_t *h=power.latency[k];
        const uint32_t p50=metalio_power_percentile(h,50),p95=metalio_power_percentile(h,95);
        fprintf(f,"Latency %s: <50=%lu <100=%lu <200=%lu <400=%lu <800=%lu <1600=%lu slower=%lu p50<=%s%lu p95<=%s%lu last=%lu max=%lu\n",latency_names[k],
            (unsigned long)h[0],(unsigned long)h[1],(unsigned long)h[2],(unsigned long)h[3],(unsigned long)h[4],(unsigned long)h[5],(unsigned long)h[6],
            p50==UINT32_MAX?">":"",(unsigned long)(p50==UINT32_MAX?1600:p50),p95==UINT32_MAX?">":"",(unsigned long)(p95==UINT32_MAX?1600:p95),
            (unsigned long)power.last_ms[k],(unsigned long)power.max_ms[k]);
    }
#endif
    fprintf(f, "\n");

    // 3. Storage
    fprintf(f, "[2. STORAGE]\n");
    fprintf(f, "SD Card Capacity: %llu MB\n", (unsigned long long)(sd.capacity_bytes / (1024 * 1024)));
    if (sd.space_valid) {
        fprintf(f, "SD Card Free: %llu MB\n", (unsigned long long)(sd.free_bytes / (1024 * 1024)));
    }
    fprintf(f, "\n");

    // 4. Bluetooth Page Turner
    fprintf(f, "[3. BLUETOOTH PAGE TURNER]\n");
    fprintf(f, "Enabled in settings: %s\n", app_settings_ble_turner() ? "YES" : "NO");
    fprintf(f, "BLE Stack Running: %s\n", ble_pt_running() ? "YES" : "NO");
    fprintf(f, "BLE Connected: %s\n", ble_pt_connected() ? "YES" : "NO");
    fprintf(f, "BLE Connecting: %u Scanning: %u Idle ready: %u Reconnect interval: %lu ms\n",
        ble_pt_connecting(),ble_pt_scanning(),ble_pt_idle_ready(),(unsigned long)ble_pt_reconnect_wait_ms());
    if (ble_pt_connected()) {
        fprintf(f, "Connected Device: %s\n", ble_pt_connected_name());
    }
    fprintf(f, "Bonded Devices: %u\n", (unsigned)ble_pt_bond_count());
    for (uint8_t i = 0; i < ble_pt_bond_count(); ++i) {
        const ble_pt_bond_t *b = ble_pt_bond(i);
        if (b) {
            fprintf(f, "  [%u] %s (%s)\n", i, b->name, b->addr);
        }
    }
    fprintf(f, "\n");

    read_pico_transfer_status_t wifi={0};
    read_pico_transfer_get_status(&wifi);
    fprintf(f,"[WIFI] state=%u mode=%u ready=%u configured=%u stations=%u received=%u last_error=%d\n\n",
        (unsigned)wifi.state,(unsigned)wifi.mode,wifi.network_ready,wifi.wifi_configured,
        wifi.sta_count,(unsigned)wifi.cur_bytes,wifi.last_error);

    // 5. Crash & Panic Records
    fprintf(f, "[4. CRASH & PANIC NOTES]\n");
    if (crash_note_valid()) {
        const char *panic_line = crash_note_text();
        fprintf(f, "Last Panic: %s\n", panic_line ? panic_line : "Unknown");
        const char *detail = crash_note_detail();
        if (detail) fprintf(f, "Panic Detail: %.*s\n", CRASH_NOTE_DETAIL_SIZE - 1, detail);
    } else {
        fprintf(f, "Last Panic: None (System clean)\n");
    }

    fprintf(f,"Reset reason: %d\n",(int)esp_reset_reason());
#if DPREADER_BOARD_METALIO47
    char sleep_summary[320];metalio_sleep_previous_summary(sleep_summary,sizeof(sleep_summary));
    fprintf(f,"%s\n",sleep_summary);
#endif
    uint8_t crash_count = rp_crash_log_count();
    fprintf(f, "RTC Crash/Boot Trail (%u lines):\n", crash_count);
    for (uint8_t i = 0; i < crash_count; ++i) {
        const char *line = rp_crash_log_line(i);
        if (line) {
            fprintf(f, "  [%u] %s\n", i, line);
        }
    }
    fprintf(f, "\n");

    // 6. Ring Buffer System Logs
    fprintf(f, "[5. SYSTEM RUNTIME LOG BUFFER (LAST %u KB)]\n", (unsigned)(LOG_BUF_SIZE / 1024));
    fprintf(f, "--------------------------------------------------------\n");

    bool payload_failed=snapshot_size && fwrite(snapshot,1,snapshot_size,f)!=snapshot_size;

    fprintf(f, "\n--------------------------------------------------------\n");
    fprintf(f, "=== END OF DIAGNOSTIC LOG ===\n");

    bool failed=payload_failed || ferror(f)!=0;
    if(fflush(f)!=0 || ferror(f))failed=true;
    if(!failed && fsync(fileno(f))!=0)failed=true;
    if(fclose(f)!=0)failed=true;
    heap_caps_free(snapshot);
    if(failed){
        (void)remove(temporary);
        if(err_msg&&err_msg_size)snprintf(err_msg,err_msg_size,"Không thể ghi đầy đủ log lên thẻ nhớ");
        return ESP_FAIL;
    }

    // FAT不覆盖重命名；保留可恢复的旧文件直到新文件已发布。
    // FAT rename cannot replace a file; retain a recoverable old file until publication succeeds.
    bool moved_old=false;
    if(stat(target,&old_info)==0) {
        if((remove(previous)!=0 && errno!=ENOENT) || rename(target,previous)!=0)failed=true;
        else moved_old=true;
    } else if(errno!=ENOENT)failed=true;
    if(!failed && rename(temporary,target)!=0) {
        failed=true;
        if(moved_old)(void)rename(previous,target);
    }
    if(failed) {
        (void)remove(temporary);
        if(err_msg&&err_msg_size)snprintf(err_msg,err_msg_size,"Không thể lưu log mới; log cũ được giữ lại");
        return ESP_FAIL;
    }
    if(moved_old)(void)remove(previous);
    log_export_heap_checkpoint("log_export.end");
    ESP_LOGI("log_export", "System logs exported successfully to %s", target);
    return ESP_OK;
}
