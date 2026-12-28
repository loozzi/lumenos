/* SPDX-License-Identifier: Apache-2.0 */
#include "app.h"
#include "music_decode.h"
#include "music_output.h"
#include "read_pico_sd.h"
#include "ui_gesture.h"
#include "ui_kit.h"
#include "ui_menu.h"
#include "ui_nav.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern const app_desc_t app_apps;

#define MUSIC_ROOT "/sdcard/Music"
#define PATH_CAP 512
#define MAX_ENTRIES 256
#define ROWS 7
#define ROW_Y 364
#define ROW_H 79
#define BLOCK 384

typedef struct {
    char name[256];
    bool directory;
} entry_t;

typedef enum { IDLE, STARTING, PLAYING, PAUSED, FINISHED, FILE_ERROR, OUTPUT_ERROR, USB_ABSENT, USB_UNSUPPORTED, USB_REMOVED, USB_POWERED } state_t;

typedef struct {
    int decoded[BLOCK * 2];
    int32_t output[BLOCK * 2];
    int64_t sum[2];
    unsigned covered;
    size_t used;
} pcm_buffer_t;

static char s_directory[PATH_CAP], s_path[PATH_CAP];
static entry_t *s_entries;
static unsigned s_count, s_page;
static int s_track = -1;
static bool s_card, s_usb, s_truncated;
static atomic_bool s_running, s_cancel, s_pause;
static atomic_uint s_volume = 30, s_elapsed, s_duration, s_rate;
static atomic_int s_state;
static char s_title[256];
static state_t s_shown_state;
static unsigned s_shown_elapsed;
static const EpdRect k_back = {26, 57, 96, 67};
static const EpdRect k_progress = {44, 253, 596, 42};
static const EpdRect k_output = {381, 58, 277, 66};
static const EpdRect k_pager_prev = {32, 920, 153, 64};
static const EpdRect k_pager_next = {499, 920, 153, 64};
static const EpdRect k_prev = {32, 1004, 145, 76};
static const EpdRect k_play = {192, 1004, 300, 76};
static const EpdRect k_next = {507, 1004, 145, 76};
static const EpdRect k_quiet = {32, 1103, 145, 72};
static const EpdRect k_loud = {507, 1103, 145, 72};

static esp_err_t send_pcm(pcm_buffer_t *pcm) {
    if (!pcm->used) return ESP_OK;
    const esp_err_t err = s_usb ? music_usb_write(pcm->output, pcm->used)
                                : music_speaker_write(pcm->output, pcm->used);
    pcm->used = 0;
    return err;
}

// A box filter integrates source samples across each destination frame. Integer
// phase survives block boundaries, preventing per-block sample losses or drift.
static esp_err_t convert_pcm(pcm_buffer_t *pcm, size_t frames, unsigned source, unsigned target) {
    const unsigned volume = atomic_load(&s_volume);
    for (size_t i = 0; i < frames && !atomic_load(&s_cancel); ++i) {
        int32_t left = pcm->decoded[2 * i], right = pcm->decoded[2 * i + 1];
        if (!s_usb) left = right = (int32_t)(((int64_t)left + right) / 2);
        for (unsigned remaining = target; remaining;) {
            unsigned span = source - pcm->covered;
            if (span > remaining) span = remaining;
            pcm->sum[0] += (int64_t)left * span;
            pcm->sum[1] += (int64_t)right * span;
            remaining -= span;
            pcm->covered += span;
            if (pcm->covered != source) continue;

            for (unsigned ch = 0; ch < 2; ++ch) {
                const int32_t value = (int32_t)(pcm->sum[ch] * volume / ((int64_t)source * 100));
                pcm->output[2 * pcm->used + ch] = s_usb ? value : value & (int32_t)0xffff0000;
                pcm->sum[ch] = 0;
            }
            pcm->covered = 0;
            if (++pcm->used == BLOCK) {
                const esp_err_t err = send_pcm(pcm);
                if (err != ESP_OK) return err;
            }
        }
    }
    return ESP_OK;
}

static state_t output_error(esp_err_t err) {
    if (!s_usb) return OUTPUT_ERROR;
    if (err == ESP_ERR_NOT_FOUND) return USB_ABSENT;
    if (err == ESP_ERR_NOT_SUPPORTED) return USB_UNSUPPORTED;
    if (err == ESP_ERR_NOT_ALLOWED) return USB_POWERED;
    return OUTPUT_ERROR;
}

static void play_worker(void *unused) {
    (void)unused;
    state_t result = FILE_ERROR;
    pcm_buffer_t *pcm = heap_caps_calloc(1, sizeof(*pcm), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    music_decoder_t *decoder = pcm ? music_decoder_open(s_path) : NULL;
    if (decoder && !atomic_load(&s_cancel)) {
        const unsigned source = music_decoder_rate(decoder);
        const uint64_t total = music_decoder_length(decoder);
        unsigned target = MUSIC_SPEAKER_RATE;
        atomic_store(&s_rate, source);
        atomic_store(&s_duration, (unsigned)(total / source));
        const esp_err_t opened = s_usb ? music_usb_open(source, &target, &s_cancel) : music_speaker_open(&s_cancel);
        result = opened == ESP_OK ? FINISHED : output_error(opened);
        if (opened == ESP_OK) {
            uint64_t frames_played = 0;
            atomic_store(&s_state, PLAYING);
            while (!atomic_load(&s_cancel)) {
                if (s_usb && !music_usb_connected()) {
                    result = USB_REMOVED;
                    break;
                }
                if (atomic_load(&s_pause)) {
                    if (s_usb) {
                        const esp_err_t err = music_usb_flush();
                        if (err != ESP_OK) {
                            result = music_usb_connected() ? OUTPUT_ERROR : USB_REMOVED;
                            break;
                        }
                    }
                    atomic_store(&s_state, PAUSED);
                    vTaskDelay(pdMS_TO_TICKS(25));
                    continue;
                }
                atomic_store(&s_state, PLAYING);
                const size_t frames = music_decoder_read(decoder, pcm->decoded, BLOCK);
                if (!frames) {
                    esp_err_t err = send_pcm(pcm);
                    if (err == ESP_OK && s_usb && !atomic_load(&s_cancel)) err = music_usb_flush();
                    if (err != ESP_OK) result = output_error(err);
                    else if (!frames_played || (total && frames_played < total)) result = FILE_ERROR;
                    // Let the queued PCM reach the output before muting or stopping VBUS.
                    for (int i = 0; i < 12 && !atomic_load(&s_cancel); ++i) vTaskDelay(pdMS_TO_TICKS(10));
                    break;
                }
                const esp_err_t err = convert_pcm(pcm, frames, source, target);
                if (err != ESP_OK) {
                    result = s_usb && !music_usb_connected() ? USB_REMOVED : output_error(err);
                    break;
                }
                frames_played += frames;
                atomic_store(&s_elapsed, (unsigned)(frames_played / source));
            }
        }
        if (s_usb) music_usb_close();
        else music_speaker_close();
    }
    music_decoder_close(decoder);
    free(pcm);
    atomic_store(&s_state, atomic_load(&s_cancel) ? IDLE : result);
    atomic_store(&s_running, false);
    vTaskDelete(NULL);
}

static void stop_playback(void) {
    atomic_store(&s_cancel, true);
    while (atomic_load(&s_running)) vTaskDelay(pdMS_TO_TICKS(10));
    atomic_store(&s_state, IDLE);
}

static bool child_path(char *out, const char *name) {
    const int n = snprintf(out, PATH_CAP, "%s/%s", s_directory, name);
    return n > 0 && n < PATH_CAP;
}

static bool music_extension(const char *name) {
    const char *ext = strrchr(name, '.');
    return ext && (!strcasecmp(ext, ".flac") || !strcasecmp(ext, ".wav") || !strcasecmp(ext, ".mp3"));
}

static int compare_entries(const void *left, const void *right) {
    const entry_t *a = left, *b = right;
    if (a->directory != b->directory) return a->directory ? -1 : 1;
    return strcasecmp(a->name, b->name);
}

static void scan(void) {
    s_count = s_page = 0;
    s_track = -1;
    s_truncated = false;
    read_pico_sd_info_t sd = {0};
    read_pico_sd_get_info(&sd);
    s_card = sd.mounted;
    if (!s_card || !s_entries) return;

    DIR *dir = opendir(s_directory);
    if (!dir) return;
    struct dirent *item;
    while ((item = readdir(dir))) {
        if (item->d_name[0] == '.') continue;
        bool directory = item->d_type == DT_DIR;
        if (item->d_type == DT_UNKNOWN) {
            char path[PATH_CAP];
            struct stat info;
            if (!child_path(path, item->d_name) || stat(path, &info) != 0) continue;
            directory = S_ISDIR(info.st_mode);
            if (!directory && !S_ISREG(info.st_mode)) continue;
        } else if (!directory && item->d_type != DT_REG) {
            continue;
        }
        if (!directory && !music_extension(item->d_name)) continue;
        if (s_count == MAX_ENTRIES) {
            s_truncated = true;
            break;
        }
        if (strlen(item->d_name) >= sizeof(s_entries[0].name)) continue;
        strcpy(s_entries[s_count].name, item->d_name);
        s_entries[s_count++].directory = directory;
    }
    closedir(dir);
    qsort(s_entries, s_count, sizeof(*s_entries), compare_entries);
}

static void start_track(int index) {
    if (index < 0 || index >= (int)s_count || s_entries[index].directory) return;
    stop_playback();
    s_track = index;
    strcpy(s_title, s_entries[index].name);
    atomic_store(&s_elapsed, 0);
    atomic_store(&s_duration, 0);
    atomic_store(&s_rate, 0);
    if (!child_path(s_path, s_entries[index].name)) {
        atomic_store(&s_state, FILE_ERROR);
        return;
    }
    atomic_store(&s_cancel, false);
    atomic_store(&s_pause, false);
    atomic_store(&s_running, true);
    atomic_store(&s_state, STARTING);
    if (xTaskCreatePinnedToCore(play_worker, "music_play", 8192, NULL, 6, NULL, 0) != pdPASS) {
        atomic_store(&s_running, false);
        atomic_store(&s_state, OUTPUT_ERROR);
    }
}

static void skip(int delta) {
    int index = s_track < 0 && delta > 0 ? 0 : s_track + delta;
    while (index >= 0 && index < (int)s_count && s_entries[index].directory) index += delta;
    if (index < 0 || index >= (int)s_count) return;
    start_track(index);
    s_page = index / ROWS;
}

static void toggle_play(void) {
    const state_t state = atomic_load(&s_state);
    if (state == PLAYING || state == PAUSED) {
        atomic_store(&s_pause, state == PLAYING);
    } else if (state == STARTING) {
        stop_playback();
    } else if (s_track >= 0) {
        start_track(s_track);
    } else {
        skip(1);
    }
}

static void enter(app_ctx_t *ctx) {
    (void)ctx;
    s_entries = heap_caps_malloc(MAX_ENTRIES * sizeof(*s_entries), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    strcpy(s_directory, MUSIC_ROOT);
    s_title[0] = 0;
    s_usb = false;
    scan();
}

static void clear_media(app_ctx_t *ctx) {
    (void)ctx;
    stop_playback();
    s_title[0] = 0;
    s_count = s_page = 0;
    s_track = -1;
    s_card = false;
}

static void exit_page(app_ctx_t *ctx) {
    clear_media(ctx);
    free(s_entries);
    s_entries = NULL;
}

static void media_ready(app_ctx_t *ctx) {
    clear_media(ctx);
    strcpy(s_directory, MUSIC_ROOT);
    scan();
}

static void before_lock(app_ctx_t *ctx) {
    (void)ctx;
    stop_playback();
    atomic_store(&s_elapsed, 0);
    s_shown_state = PLAYING;
}

static void button(uint8_t *fb, EpdRect rect, const char *text, bool selected) {
    ui_fill_round_rect(fb, rect, 14, UI_GRAY_BLACK);
    if (!selected) ui_fill_round_rect(fb, ui_inset_rect(rect, 2), 12, UI_GRAY_WHITE);
    ui_text_box(fb, rect, 24, text, EPD_DRAW_ALIGN_CENTER, selected);
}

static EpdRect row_rect(unsigned row) { return (EpdRect){32, ROW_Y + row * ROW_H, 620, ROW_H - 8}; }

static void draw_progress(uint8_t *fb, state_t state, unsigned elapsed, unsigned duration, unsigned rate) {
    if (rate && (state == PLAYING || state == PAUSED || state == FINISHED)) {
        char progress[80];
        if (duration) snprintf(progress, sizeof(progress), "%u:%02u / %u:%02u   ·   %u Hz",
            elapsed / 60, elapsed % 60, duration / 60, duration % 60, rate);
        else snprintf(progress, sizeof(progress), "%u:%02u   ·   %u Hz", elapsed / 60, elapsed % 60, rate);
        ui_text_box(fb, k_progress, 23, progress, EPD_DRAW_ALIGN_LEFT, false);
    }
}

static void render(app_ctx_t *ctx, uint8_t *fb) {
    (void)ctx;
    const state_t state = atomic_load(&s_state);
    const unsigned elapsed = atomic_load(&s_elapsed);
    const unsigned duration = atomic_load(&s_duration);
    const unsigned rate = atomic_load(&s_rate);
    ui_clear_page(fb);
    ui_nav_status(fb);
    button(fb, k_back, "‹", false);
    ui_text_box(fb, (EpdRect){140, 57, 225, 67}, 40, "Music", EPD_DRAW_ALIGN_LEFT, false);
    button(fb, k_output, s_usb ? "Đầu ra · USB-C" : "Đầu ra · Loa", false);

    if (*s_title) {
        char title[sizeof(s_title)];
        strcpy(title, s_title);
        ui_text_title_fit(title, 32, 590, title);
        ui_text_box(fb, (EpdRect){44, 152, 596, 55}, 32, title, EPD_DRAW_ALIGN_LEFT, false);
    }
    const char *status = "Chọn bài để phát";
    switch (state) {
        case STARTING: status = s_usb ? "Đang tìm tai nghe USB-C…" : "Đang mở bài…"; break;
        case PLAYING: status = "Đang phát"; break;
        case PAUSED: status = "Tạm dừng"; break;
        case FINISHED: status = "Đã phát xong"; break;
        case FILE_ERROR: status = "Tệp lỗi hoặc định dạng chưa hỗ trợ"; break;
        case OUTPUT_ERROR: status = s_usb ? "Không mở được đầu ra USB-C" : "Không mở được loa"; break;
        case USB_ABSENT: status = "Chưa phát hiện DAC USB-C"; break;
        case USB_UNSUPPORTED: status = "DAC chưa có chế độ PCM stereo phù hợp"; break;
        case USB_REMOVED: status = "Mất kết nối DAC USB-C"; break;
        case USB_POWERED: status = "Rút sạc hoặc máy tính khỏi cổng USB-C"; break;
        default: break;
    }
    ui_text_box(fb, (EpdRect){44, 207, 596, 46}, 24, status, EPD_DRAW_ALIGN_LEFT, false);
    draw_progress(fb, state, elapsed, duration, rate);
    char folder[PATH_CAP];
    snprintf(folder, sizeof(folder), "%s", s_directory + strlen("/sdcard"));
    ui_text_title_fit(folder, 25, 615, folder);
    ui_text_box(fb, (EpdRect){34, 307, 617, 50}, 25, folder, EPD_DRAW_ALIGN_LEFT, false);

    if (!s_count) {
        const char *hint = !s_card ? "Gắn thẻ nhớ để nghe nhạc"
                          : !s_entries ? "Thiếu bộ nhớ"
                          : "Chép FLAC, WAV hoặc MP3 vào thư mục Music";
        ui_text_box(fb, (EpdRect){32, 402, 620, 140}, 28, hint, EPD_DRAW_ALIGN_CENTER, false);
    }
    for (unsigned row = 0; row < ROWS && s_page * ROWS + row < s_count; ++row) {
        const unsigned i = s_page * ROWS + row;
        char label[sizeof(s_entries[i].name) + 8];
        snprintf(label, sizeof(label), "%s%s", s_entries[i].directory ? "›  " : "", s_entries[i].name);
        ui_text_title_fit(label, 25, 580, label);
        const EpdRect rect = row_rect(row);
        const bool selected = (int)i == s_track;
        if (selected) ui_fill_round_rect(fb, rect, 10, UI_GRAY_BLACK);
        else ui_hairline(fb, rect.y + rect.height, rect.x, rect.width, UI_GRAY_BLACK);
        ui_text_box(fb, ui_inset_rect(rect, 12), 25, label, EPD_DRAW_ALIGN_LEFT, selected);
    }
    if (s_count > ROWS) {
        char page[40];
        snprintf(page, sizeof(page), "%u / %u%s", s_page + 1, (s_count + ROWS - 1) / ROWS, s_truncated ? "  +" : "");
        ui_text_box(fb, (EpdRect){190, 920, 304, 64}, 24, page, EPD_DRAW_ALIGN_CENTER, false);
        if (s_page) button(fb, k_pager_prev, "‹", false);
        if ((s_page + 1) * ROWS < s_count) button(fb, k_pager_next, "›", false);
    }

    button(fb, k_prev, "Bài trước", false);
    button(fb, k_play, state == PLAYING ? "Tạm dừng" : state == STARTING ? "Dừng" : "Phát", true);
    button(fb, k_next, "Bài sau", false);
    button(fb, k_quiet, "−", false);
    button(fb, k_loud, "+", false);
    char volume[32];
    snprintf(volume, sizeof(volume), "Âm lượng %u%%", atomic_load(&s_volume));
    ui_text_box(fb, (EpdRect){190, 1103, 304, 72}, 24, volume, EPD_DRAW_ALIGN_CENTER, false);
}

static void back(app_ctx_t *ctx) {
    if (!strcmp(s_directory, MUSIC_ROOT)) {
        ctx->request_app = &app_apps;
        return;
    }
    stop_playback();
    *strrchr(s_directory, '/') = 0;
    s_title[0] = 0;
    scan();
}

static void change_volume(int delta) {
    const int volume = (int)atomic_load(&s_volume) + delta;
    atomic_store(&s_volume, (unsigned)(volume < 0 ? 0 : volume > 100 ? 100 : volume));
}

static app_redraw_t volume_key(app_ctx_t *ctx, int event) {
    (void)ctx;
    change_volume(event * 5);
    return APP_REDRAW_PAGE;
}

static app_redraw_t gesture(app_ctx_t *ctx, const ui_gesture_event_t *ev) {
    if (ev->type == UI_GESTURE_SWIPE_L || ev->type == UI_GESTURE_SWIPE_R) {
        if (ev->type == UI_GESTURE_SWIPE_L && (s_page + 1) * ROWS < s_count) ++s_page;
        else if (ev->type == UI_GESTURE_SWIPE_R && s_page) --s_page;
        else return APP_REDRAW_NONE;
        return APP_REDRAW_PAGE;
    }
    if (ev->type != UI_GESTURE_TAP) return APP_REDRAW_NONE;
    const int x = ev->x0, y = ev->y0;
    if (ui_rect_hit(k_back, x, y)) back(ctx);
    else if (ui_rect_hit(k_output, x, y)) {
        const state_t state = atomic_load(&s_state);
        stop_playback();
        s_usb = !s_usb;
        if (s_track >= 0 && state != PAUSED && state != FINISHED && state != IDLE) start_track(s_track);
    } else if (ui_rect_hit(k_prev, x, y)) skip(-1);
    else if (ui_rect_hit(k_play, x, y)) toggle_play();
    else if (ui_rect_hit(k_next, x, y)) skip(1);
    else if (ui_rect_hit(k_quiet, x, y)) change_volume(-5);
    else if (ui_rect_hit(k_loud, x, y)) change_volume(5);
    else if (s_page && ui_rect_hit(k_pager_prev, x, y)) --s_page;
    else if ((s_page + 1) * ROWS < s_count && ui_rect_hit(k_pager_next, x, y)) ++s_page;
    else {
        for (unsigned row = 0; row < ROWS && s_page * ROWS + row < s_count; ++row) {
            if (!ui_rect_hit(row_rect(row), x, y)) continue;
            const unsigned i = s_page * ROWS + row;
            if (s_entries[i].directory) {
                char path[PATH_CAP];
                if (!child_path(path, s_entries[i].name)) return APP_REDRAW_NONE;
                stop_playback();
                strcpy(s_directory, path);
                s_title[0] = 0;
                scan();
            } else {
                start_track(i);
            }
            return APP_REDRAW_PAGE;
        }
        return APP_REDRAW_NONE;
    }
    return APP_REDRAW_PAGE;
}

static app_redraw_t key(app_ctx_t *ctx, int key) {
    if (key == UI_KEY_1) back(ctx);
    else if (key == UI_KEY_2) return APP_REDRAW_FULL;
    else if (key == UI_KEY_3) toggle_play();
    return APP_REDRAW_PAGE;
}

static app_redraw_t tick(app_ctx_t *ctx) {
    const state_t current = atomic_load(&s_state);
    const unsigned elapsed = atomic_load(&s_elapsed);
    // Low cadence on e-paper. A play/pause or output failure is shown immediately.
    if (current == s_shown_state && (current != PLAYING || elapsed / 10 == s_shown_elapsed / 10)) {
        return APP_REDRAW_NONE;
    }
    const bool progress_only = current == s_shown_state;
    s_shown_state = current;
    s_shown_elapsed = elapsed;
    if (!progress_only) return APP_REDRAW_PAGE;
    ui_fill_rect_fast(k_progress, UI_GRAY_WHITE, ctx->fb);
    draw_progress(ctx->fb, current, elapsed, atomic_load(&s_duration), atomic_load(&s_rate));
    return APP_REDRAW_AREA;
}

static EpdRect area_hint(app_ctx_t *ctx) {
    (void)ctx;
    return k_progress;
}

const app_desc_t app_music = {
    .title = "Music", .detail = "Nghe nhạc từ thẻ nhớ", .owns_keys = true,
    .on_enter = enter, .on_exit = exit_page, .on_before_lock = before_lock,
    .on_media_lost = clear_media, .on_media_ready = media_ready,
    .render = render, .on_gesture = gesture, .on_key = key, .on_volume = volume_key, .on_tick = tick, .area_hint = area_hint,
};
