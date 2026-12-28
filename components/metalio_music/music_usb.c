/* SPDX-License-Identifier: Apache-2.0 */
#include "music_output.h"

#include "driver/usb_serial_jtag.h"
#include "esp_heap_caps.h"
#include "esp_attr.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "metalio_hw.h"
#include "usb/uac_host.h"
#include "usb/usb_host.h"
#include "tusb.h"

enum {
    CHARGER = 0x6b, OTG_CURRENT_LO = 0x0a, OTG_CURRENT_HI = 0x0b,
    OTG_VOLTAGE_LO = 0x0c, OTG_VOLTAGE_HI = 0x0d,
    CHARGE_CTRL = 0x16, BOOST_CTRL = 0x18, VBUS_STATUS = 0x1e,
    VBUS_FAULT = 0x1f, CHARGER_PART = 0x38, ENABLE_CHARGE = 1 << 5, ENABLE_OTG = 1 << 6,
};
static const uint8_t k_regs[] = {CHARGE_CTRL, OTG_CURRENT_LO, OTG_CURRENT_HI,
                                 OTG_VOLTAGE_LO, OTG_VOLTAGE_HI, BOOST_CTRL};
#define CHARGER_CHECKPOINT UINT32_C(0x43584231)
static RTC_NOINIT_ATTR struct {
    uint32_t valid;
    uint8_t registers[sizeof(k_regs)];
} s_checkpoint;

static void boost_off(void);
static bool s_boost_changed, s_routed, s_host, s_uac, s_stream;
static atomic_bool s_closing, s_lib_done, s_disconnected;
static QueueHandle_t s_candidates;
static uac_host_device_handle_t s_dac;
typedef struct { uint8_t addr, iface; } candidate_t;

void music_usb_recover(void) {
    uint8_t part, boost, charge;
    if (metalio_read(CHARGER, CHARGER_PART, &part, 1) != ESP_OK || part != 2) return;
    if (s_checkpoint.valid == CHARGER_CHECKPOINT &&
        !(s_checkpoint.registers[sizeof(k_regs) - 1] & ENABLE_OTG)) {
        s_boost_changed = true;
        boost_off();
        return;
    }
    if (metalio_read(CHARGER, BOOST_CTRL, &boost, 1) != ESP_OK || !(boost & ENABLE_OTG)) return;
    if (metalio_write8(CHARGER, BOOST_CTRL, boost & ~ENABLE_OTG) != ESP_OK ||
        metalio_read(CHARGER, CHARGE_CTRL, &charge, 1) != ESP_OK ||
        metalio_write8(CHARGER, CHARGE_CTRL, charge | ENABLE_CHARGE) != ESP_OK) {
        ESP_LOGE("music_usb", "Cannot clear USB boost left on by reset");
    }
}

bool music_usb_connected(void) {
    return s_stream && !atomic_load(&s_disconnected);
}

static bool charger_idle(void) {
    uint8_t status, part, fault, gauge[2];
    return !usb_serial_jtag_is_connected() &&
           metalio_read(CHARGER, CHARGER_PART, &part, 1) == ESP_OK && part == 2 &&
           metalio_read(CHARGER, VBUS_STATUS, &status, 1) == ESP_OK && !(status & 7) &&
           metalio_read(CHARGER, VBUS_FAULT, &fault, 1) == ESP_OK && (fault & 0x80) &&
           metalio_read(0x55, 0x0c, gauge, sizeof(gauge)) == ESP_OK &&
           (int16_t)((gauge[1] << 8) | gauge[0]) <= 10;
}

static esp_err_t boost_on(void) {
    if (!charger_idle()) return ESP_ERR_INVALID_STATE;
    for (size_t i = 0; i < sizeof(k_regs); ++i) {
        esp_err_t err = metalio_read(CHARGER, k_regs[i], &s_checkpoint.registers[i], 1);
        if (err != ESP_OK) return err;
    }
    if ((s_checkpoint.registers[5] & ENABLE_OTG) || !charger_idle()) return ESP_ERR_INVALID_STATE;
    // CX25601N: 5.04 V (63), 500 mA (25). The board's existing VOUT rail stays on.
    s_checkpoint.valid = CHARGER_CHECKPOINT;
    s_boost_changed = true;
    const uint8_t value[] = {
        s_checkpoint.registers[0] & ~(ENABLE_CHARGE | (1 << 4) | 3),
        (s_checkpoint.registers[1] & 0x3f) | 0x40, (s_checkpoint.registers[2] & 0x0f) | 0x90,
        (s_checkpoint.registers[3] & 0x3f) | 0xc0, (s_checkpoint.registers[4] & 0xe0) | 0x0f,
        s_checkpoint.registers[5] | ENABLE_OTG,
    };
    for (size_t i = 0; i < sizeof(k_regs); ++i) {
        if (i == 5 && !charger_idle()) return ESP_ERR_INVALID_STATE;
        const esp_err_t err = metalio_write8(CHARGER, k_regs[i], value[i]);
        if (err != ESP_OK) return err;
    }
    for (int i = 0; i < 20; ++i) {
        uint8_t status;
        vTaskDelay(pdMS_TO_TICKS(10));
        if (metalio_read(CHARGER, VBUS_STATUS, &status, 1) != ESP_OK) return ESP_FAIL;
        if ((status & 7) == 7) return ESP_OK;
    }
    return ESP_ERR_TIMEOUT;
}

static void boost_off(void) {
    if (!s_boost_changed) return;
    bool restored = true;
    for (int i = sizeof(k_regs) - 1; i >= 0; --i) {
        esp_err_t err = metalio_write8(CHARGER, k_regs[i], s_checkpoint.registers[i]);
        if (err != ESP_OK) err = metalio_write8(CHARGER, k_regs[i], s_checkpoint.registers[i]);
        if (err != ESP_OK) restored = false;
    }
    if (!restored) ESP_LOGE("music_usb", "Cannot restore USB charger settings");
    s_boost_changed = !restored;
    if (restored) s_checkpoint.valid = 0;
}

static void usb_events(void *unused) {
    (void)unused;
    for (;;) {
        uint32_t flags = 0;
        usb_host_lib_handle_events(pdMS_TO_TICKS(50), &flags);
        if (!atomic_load(&s_closing)) continue;
        if (flags & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE) break;
        esp_err_t err = usb_host_device_free_all();
        if (err == ESP_OK) {
            usb_host_lib_info_t info;
            if (usb_host_lib_info(&info) == ESP_OK && !info.num_devices && !info.num_clients) break;
        }
    }
    atomic_store(&s_lib_done, true);
    vTaskDelete(NULL);
}

static void driver_event(uint8_t addr, uint8_t iface, uac_host_driver_event_t event, void *arg) {
    (void)arg;
    if (event == UAC_HOST_DRIVER_EVENT_TX_CONNECTED) {
        const candidate_t candidate = {.addr = addr, .iface = iface};
        xQueueSend(s_candidates, &candidate, 0);
    }
}

static void device_event(uac_host_device_handle_t handle, uac_host_device_event_t event, void *arg) {
    (void)handle;
    (void)arg;
    if (event == UAC_HOST_DRIVER_EVENT_DISCONNECTED) atomic_store(&s_disconnected, true);
}

static bool accept_configuration(const usb_device_desc_t *desc, uint8_t *configuration) {
    (void)desc;
    (void)configuration;
    return true;
}

static esp_err_t start_usb(void) {
    if (s_host || s_boost_changed || tud_inited()) return ESP_ERR_INVALID_STATE;
    if (!charger_idle()) return ESP_ERR_INVALID_STATE;
    s_candidates = xQueueCreate(6, sizeof(candidate_t));
    if (!s_candidates) return ESP_ERR_NO_MEM;
    atomic_store(&s_lib_done, false);
    atomic_store(&s_disconnected, false);
    atomic_store(&s_closing, false);
    const usb_host_config_t host = {
        .enum_filter_cb = accept_configuration, .root_port_unpowered = true,
        .intr_flags = ESP_INTR_FLAG_LOWMED, .fsls_only = true,
    };
    esp_err_t err = usb_host_install(&host);
    if (err != ESP_OK) return err;
    s_host = true;
    if (xTaskCreate(usb_events, "music_usb", 4608, NULL, 8, NULL) != pdPASS) {
        usb_host_uninstall();
        s_host = false;
        return ESP_ERR_NO_MEM;
    }
    const uac_host_driver_config_t uac = {
        .create_background_task = true, .task_priority = 8, .stack_size = 4608,
        .core_id = tskNO_AFFINITY, .callback = driver_event,
    };
    err = uac_host_install(&uac);
    if (err == ESP_OK) {
        s_uac = true;
        s_routed = true;
        err = metalio_usb_route_serial(false);
    }
    if (err == ESP_OK) err = boost_on();
    if (err == ESP_OK) err = usb_host_lib_set_root_port_power(true);
    return err;
}

static bool supports_rate(const uac_host_dev_alt_param_t *alt, unsigned rate) {
    if (alt->sample_freq_type == 0) {
        return rate >= alt->sample_freq_lower && rate <= alt->sample_freq_upper;
    }
    for (unsigned i = 0; i < alt->sample_freq_type && i < UAC_FREQ_NUM_MAX; ++i) {
        if (alt->sample_freq[i] == rate) return true;
    }
    return false;
}

static bool supports_pcm16(unsigned rate) {
    uac_host_dev_info_t info;
    if (uac_host_get_device_info(s_dac, &info) != ESP_OK) return false;
    bool found = false;
    for (unsigned i = 1; i <= info.iface_alt_num; ++i) {
        uac_host_dev_alt_param_t alt;
        if (uac_host_get_device_alt_param(s_dac, i, &alt) != ESP_OK) return false;
        if (alt.channels != 2 || alt.bit_resolution != 16 || !supports_rate(&alt, rate)) continue;
        // The driver selects by rate, channels and bit resolution. All matching
        // alternatives must use the same packing before we send 16-bit samples.
        if (alt.subframe_size != 2 || alt.format != 1) return false;
        found = true;
    }
    return found;
}

esp_err_t music_usb_open(unsigned source_rate, unsigned *rate, const atomic_bool *cancel) {
    esp_err_t err = start_usb();
    if (err != ESP_OK) return err;
    const int64_t deadline = esp_timer_get_time() + 2500000;
    bool found = false;
    while (!atomic_load(cancel) && esp_timer_get_time() < deadline) {
        candidate_t candidate;
        if (xQueueReceive(s_candidates, &candidate, pdMS_TO_TICKS(50)) != pdPASS) continue;
        found = true;
        const uac_host_device_config_t device = {
            .addr = candidate.addr, .iface_num = candidate.iface, .buffer_size = 8192,
            .buffer_threshold = 1024, .callback = device_event, .buffer_heap_caps = MALLOC_CAP_SPIRAM,
        };
        atomic_store(&s_disconnected, false);
        err = uac_host_device_open(&device, &s_dac);
        if (err != ESP_OK) continue;

        const unsigned rates[] = {source_rate <= 48000 ? source_rate : 48000, 48000, 44100};
        for (size_t i = 0; i < sizeof(rates) / sizeof(rates[0]) && !atomic_load(cancel); ++i) {
            if ((i && rates[i] == rates[0]) || !supports_pcm16(rates[i])) continue;
            const uac_host_stream_config_t stream = {.channels = 2, .bit_resolution = 16, .sample_freq = rates[i]};
            if (uac_host_device_start(s_dac, &stream) == ESP_OK) {
                s_stream = true;
                *rate = rates[i];
                return ESP_OK;
            }
        }
        if (uac_host_device_close(s_dac) != ESP_OK) return ESP_FAIL;
        s_dac = NULL;
    }
    return found ? ESP_ERR_NOT_SUPPORTED : ESP_ERR_NOT_FOUND;
}

esp_err_t music_usb_write(const int16_t *stereo, size_t frames) {
    if (atomic_load(&s_disconnected)) return ESP_ERR_NOT_FOUND;
    return uac_host_device_write(s_dac, (uint8_t *)stereo, frames * 2 * sizeof(*stereo), pdMS_TO_TICKS(150));
}

void music_usb_close(void) {
    if (s_dac) {
        if (s_stream && !atomic_load(&s_disconnected)) (void)uac_host_device_stop(s_dac);
        if (uac_host_device_close(s_dac) == ESP_OK) s_dac = NULL;
        s_stream = false;
    }
    if (s_host) (void)usb_host_lib_set_root_port_power(false);
    boost_off();
    if (s_routed && metalio_usb_route_serial(true) == ESP_OK) s_routed = false;
    if (s_dac) {
        if (uac_host_device_close(s_dac) != ESP_OK) return;
        s_dac = NULL;
    }
    if (s_uac) {
        if (uac_host_uninstall() != ESP_OK) return;
        s_uac = false;
    }
    if (s_host) {
        atomic_store(&s_closing, true);
        usb_host_lib_unblock();
        const int64_t deadline = esp_timer_get_time() + 500000;
        while (!atomic_load(&s_lib_done) && esp_timer_get_time() < deadline) vTaskDelay(pdMS_TO_TICKS(10));
        if (!atomic_load(&s_lib_done) || usb_host_uninstall() != ESP_OK) return;
        s_host = false;
    }
    if (s_candidates) {
        vQueueDelete(s_candidates);
        s_candidates = NULL;
    }
}
