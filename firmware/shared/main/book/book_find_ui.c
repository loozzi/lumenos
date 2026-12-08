/* SPDX-License-Identifier: Apache-2.0
 * 中文：书内查找整页。输入（Telex 键盘）→ 逐章扫描（每个 UI tick 一章，可停止）→ 结果列表 → 跳转。
 * 最多 200 条结果；最近 8 个查询存 NVS。只读书源，不改书、不写卡。
 * English: Full-page in-book search. Input (Telex keyboard) → per-chapter scan (one chapter per UI
 * tick, stoppable) → result list → jump. At most 200 results; the last 8 queries live in NVS.
 * Reads the book source only; never modifies the book or writes the card.
 */
#include "book_find_ui.h"
#include "book_find.h"
#include "book_source.h"
#include "html_text.h"
#include "ui_keyboard.h"
#include "ui_kit.h"
#include "ui_menu.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "nvs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIND_MAX_HITS 200
#define FIND_RECENT 8
#define FIND_ROWS 9
#define FIND_ROW_Y 284
#define FIND_ROW_H 92
#define FIND_TEXT_MAX (BOOK_FIND_QUERY_MAX * 4 + 1)
#define FIND_KEYBOARD_TOP 560
#define FIND_MIN_PSRAM (2u * 1024u * 1024u)
#define FIND_PAINT_MS 1500
#define FIND_SNIPPET_PX 26
#define FIND_SNIPPET_W 596

static const char *TAG = "book_find";
static const EpdRect k_back = {0, 0, 130, 100};
static const EpdRect k_field = {36, 116, 612, 80};
static const EpdRect k_exact = {36, 212, 236, 56};
static const EpdRect k_prev = {36, 1124, 180, 72};
static const EpdRect k_middle = {252, 1124, 180, 72};
static const EpdRect k_next = {468, 1124, 180, 72};

typedef struct {
    uint32_t chapter, offset;
    uint16_t length;                  // 匹配在正文中的字节数 / Match bytes in the chapter text
    uint16_t mark0, mark1;
    char title[64];
    char snippet[256];
} find_hit_t;

typedef struct {
    bool active, editing, scanning, exact, done, truncated, jump_pending;
    char query[FIND_TEXT_MAX], draft[FIND_TEXT_MAX];
    ui_text_edit_t edit;
    book_find_pattern_t pattern;
    size_t next_chapter, chapters, failed;
    find_hit_t *hits;
    size_t count;
    int page;
    uint32_t jump_chapter;
    size_t jump_offset, jump_length;
    char recent[FIND_RECENT][FIND_TEXT_MAX];
    bool recent_loaded;
    char message[96];
    int64_t painted_ms;
} find_state_t;

static find_state_t *s;

static bool hit(EpdRect r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height; }
static EpdRect recent_rect(int i) { return (EpdRect){36 + (i & 1) * 312, 330 + (i >> 1) * 54, 300, 48}; }
static EpdRect row_rect(int row) { return (EpdRect){36, FIND_ROW_Y + row * FIND_ROW_H, 612, FIND_ROW_H - 6}; }
static int pages(void) { return s && s->count ? (int)((s->count + FIND_ROWS - 1) / FIND_ROWS) : 1; }

/* ---- 最近查询 / Recent queries ---- */
static void recent_load(void) {
    if (s->recent_loaded) return;
    s->recent_loaded = true;
    nvs_handle_t h;
    if (nvs_open("lumen_find", NVS_READONLY, &h) != ESP_OK) return;
    size_t len = sizeof(s->recent);
    if (nvs_get_blob(h, "recent", s->recent, &len) != ESP_OK || len != sizeof(s->recent)) memset(s->recent, 0, sizeof(s->recent));
    nvs_close(h);
    for (int i = 0; i < FIND_RECENT; ++i) s->recent[i][FIND_TEXT_MAX - 1] = 0;
}

static void recent_push(const char *query) {
    char list[FIND_RECENT][FIND_TEXT_MAX];
    memset(list, 0, sizeof(list));
    snprintf(list[0], FIND_TEXT_MAX, "%s", query);
    int n = 1;
    for (int i = 0; i < FIND_RECENT && n < FIND_RECENT; ++i)
        if (s->recent[i][0] && strcmp(s->recent[i], query)) memcpy(list[n++], s->recent[i], FIND_TEXT_MAX);
    if (!memcmp(list, s->recent, sizeof(list))) return;
    memcpy(s->recent, list, sizeof(list));
    nvs_handle_t h;
    if (nvs_open("lumen_find", NVS_READWRITE, &h) != ESP_OK) return;
    if (nvs_set_blob(h, "recent", s->recent, sizeof(s->recent)) == ESP_OK) (void)nvs_commit(h);
    nvs_close(h);
}

/* ---- 状态 / State ---- */
static bool ensure(void) {
    if (s) return true;
    s = heap_caps_calloc(1, sizeof(*s), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return s != NULL;
}

static void edit_begin(void) {
    snprintf(s->draft, sizeof(s->draft), "%s", s->query);
    ui_text_edit_init(&s->edit, s->draft, sizeof(s->draft));
    ui_keyboard_begin(&s->edit, false);
    s->editing = true;
}

static void edit_end(void) {
    if (s->editing) ui_keyboard_end();
    s->editing = false;
}

static void start(const char *query) {
    edit_end();
    snprintf(s->query, sizeof(s->query), "%s", query);
    s->count = 0; s->page = 0; s->failed = 0;
    s->done = s->truncated = false;
    s->message[0] = 0;
    if (!book_find_prepare(s->query, s->exact, &s->pattern)) {
        s->scanning = false;
        snprintf(s->message, sizeof(s->message), "Nhập từ cần tìm");
        edit_begin();
        return;
    }
    if (!s->hits) s->hits = heap_caps_malloc(sizeof(find_hit_t) * FIND_MAX_HITS, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s->hits) {
        s->scanning = false;
        snprintf(s->message, sizeof(s->message), "Không đủ bộ nhớ để tìm");
        return;
    }
    recent_push(s->query);
    s->chapters = book_chapter_count();
    s->next_chapter = 0;
    s->scanning = s->chapters > 0;
    s->done = !s->scanning;
    s->painted_ms = 0;
}

void book_find_open(const char *prefill) {
    if (!ensure()) return;
    recent_load();
    s->active = true;
    s->jump_pending = false;
    s->message[0] = 0;
    bool has_query = false;
    for (const char *p = prefill; p && *p; ++p) if (*p != ' ') { has_query = true; break; }
    if (has_query) start(prefill);
    else if (!s->query[0] || (!s->count && !s->scanning)) edit_begin();
}

bool book_find_active(void) { return s && s->active; }
bool book_find_busy(void) { return s && s->active && s->scanning; }

void book_find_close(void) {
    if (!s) return;
    edit_end();
    s->scanning = false;
    if (!s->done && s->count) s->truncated = true;
    s->active = false;
}

void book_find_reset(void) {
    if (!s) return;
    edit_end();
    free(s->hits);
    bool loaded = s->recent_loaded;
    char recent[FIND_RECENT][FIND_TEXT_MAX];
    memcpy(recent, s->recent, sizeof(recent));
    memset(s, 0, sizeof(*s));
    memcpy(s->recent, recent, sizeof(recent));
    s->recent_loaded = loaded;
}

bool book_find_take_jump(uint32_t *chapter, size_t *offset, size_t *length) {
    if (!s || !s->jump_pending) return false;
    s->jump_pending = false;
    *chapter = s->jump_chapter; *offset = s->jump_offset;
    if (length) *length = s->jump_length;
    return true;
}

/* ---- 扫描 / Scanning ---- */
typedef struct { const char *text; size_t len; uint32_t chapter; const char *title; } scan_ctx_t;

static bool collect(size_t offset, size_t length, void *user) {
    scan_ctx_t *c = user;
    if (s->count >= FIND_MAX_HITS) { s->truncated = true; return false; }
    find_hit_t *h = &s->hits[s->count++];
    h->chapter = c->chapter; h->offset = (uint32_t)offset;
    h->length = (uint16_t)(length < UINT16_MAX ? length : UINT16_MAX);
    snprintf(h->title, sizeof(h->title), "%s", c->title);
    size_t m0, m1;
    book_find_snippet(c->text, c->len, offset, length, 30, h->snippet, sizeof(h->snippet), &m0, &m1);
    h->mark0 = (uint16_t)m0; h->mark1 = (uint16_t)m1;
    return true;
}

static void scan_one(void) {
    size_t chapter = s->next_chapter++;
    if (heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) < FIND_MIN_PSRAM) {
        s->scanning = false;
        s->truncated = true;
        snprintf(s->message, sizeof(s->message), "Thiếu bộ nhớ, đã dừng ở chương %u", (unsigned)chapter + 1);
        return;
    }
    html_text_t text = {0};
    size_t anchor = 0;
    if (book_chapter_load_blocks_target(chapter, NULL, SIZE_MAX, &anchor, &text) != ESP_OK || !text.utf8) {
        html_text_free(&text);
        ++s->failed;
        ESP_LOGW(TAG, "chapter %u unreadable", (unsigned)chapter);
    } else {
        char title[64];
        if (book_chapter_title(chapter, title, sizeof(title)) != ESP_OK || !title[0])
            snprintf(title, sizeof(title), "Chương %u", (unsigned)chapter + 1);
        scan_ctx_t c = {text.utf8, text.len, (uint32_t)chapter, title};
        (void)book_find_scan(text.utf8, text.len, &s->pattern, collect, &c);
        html_text_free(&text);
    }
    if (s->truncated || s->next_chapter >= s->chapters) {
        s->scanning = false;
        s->done = !s->truncated;
    }
}

app_redraw_t book_find_tick(app_ctx_t *ctx, EpdRect *area, bool *fast) {
    if (!s || !s->active || !s->scanning) return APP_REDRAW_NONE;
    size_t before = s->count;
    scan_one();
    if (!s->scanning) return APP_REDRAW_PAGE;
    // 扫描中限速局部快刷：状态行与当前页结果。/ Throttle fast partial updates of the status line and current page.
    bool page_changed = before != s->count && before < (size_t)(s->page + 1) * FIND_ROWS;
    if (ctx->now_ms - s->painted_ms < FIND_PAINT_MS && !(page_changed && !s->painted_ms)) return APP_REDRAW_NONE;
    s->painted_ms = ctx->now_ms;
    *area = (EpdRect){0, 200, 684, 1216 - 200};
    *fast = true;
    return APP_REDRAW_AREA;
}

/* ---- 绘制 / Drawing ---- */
static void button(uint8_t *fb, EpdRect r, const char *label, bool dark) {
    ui_fill_round_rect(fb, r, 14, dark ? UI_GRAY_BLACK : 0xe0);
    ui_text_box(fb, (EpdRect){r.x + 6, r.y, r.width - 12, r.height}, 26, label, EPD_DRAW_ALIGN_CENTER, dark);
}

// 摘录太宽时逐步缩短两侧，让匹配留在可见范围。/ Shorten both sides until it fits, keeping the match visible.
static void fit_snippet(const find_hit_t *h, char *out, size_t cap, size_t *m0, size_t *m1) {
    const char *src = h->snippet;
    size_t len = strlen(src), a = h->mark0 <= len ? h->mark0 : len, b = h->mark1 <= len ? h->mark1 : len;
    for (int keep = 30; keep >= 0; keep -= 3) {
        size_t from = a, to = b;
        for (int k = 0; k < keep && from; ++k) { --from; while (from && ((unsigned char)src[from] & 0xc0) == 0x80) --from; }
        for (int k = 0; k < keep && to < len; ++k) { ++to; while (to < len && ((unsigned char)src[to] & 0xc0) == 0x80) ++to; }
        size_t used = 0;
        bool tail = to < len;
        if (from > 0) { memcpy(out, "…", 3); used = 3; }
        if (used + (to - from) + 4 > cap) continue;
        memcpy(out + used, src + from, to - from);
        *m0 = used + (a - from); *m1 = used + (b - from);
        used += to - from;
        if (tail) { memcpy(out + used, "…", 3); used += 3; }
        out[used] = 0;
        if (ui_text_fixed_width_px(FIND_SNIPPET_PX, out) <= FIND_SNIPPET_W) return;
    }
}

static void draw_header(uint8_t *fb) {
    ui_draw_icon(fb, 52, 50, 40, UI_ICON_CHEVRON_LEFT, UI_GRAY_BLACK);
    ui_text_box(fb, (EpdRect){130, 20, 424, 60}, 34, "Tìm trong sách", EPD_DRAW_ALIGN_CENTER, false);
    ui_hairline(fb, 100, 0, 684, 0xb0);
}

static void draw_status(uint8_t *fb) {
    char line[96];
    if (s->message[0]) snprintf(line, sizeof(line), "%s", s->message);
    else if (s->scanning) snprintf(line, sizeof(line), "Đang tìm… chương %u/%u · %u kết quả",
                                   (unsigned)s->next_chapter, (unsigned)s->chapters, (unsigned)s->count);
    else if (!s->count) snprintf(line, sizeof(line), s->done ? "Không tìm thấy" : "Đã dừng, chưa có kết quả");
    else if (s->truncated) snprintf(line, sizeof(line), s->count >= FIND_MAX_HITS ? "Hiện %u kết quả đầu tiên" : "Đã dừng · %u kết quả",
                                    (unsigned)s->count);
    else snprintf(line, sizeof(line), "%u kết quả", (unsigned)s->count);
    ui_text_box(fb, (EpdRect){288, 212, 360, 56}, 24, line, EPD_DRAW_ALIGN_LEFT, false);
}

void book_find_draw(uint8_t *fb) {
    if (!s) return;
    ui_clear_page(fb);
    draw_header(fb);
    if (s->editing) {
        ui_text_input_draw(fb, &s->edit, k_field, 30, false, NULL);
    } else {
        ui_draw_control_frame(fb, k_field, 14, 0x60);
        ui_text_box(fb, (EpdRect){k_field.x + 20, k_field.y, k_field.width - 40, k_field.height}, 30,
                    s->query, EPD_DRAW_ALIGN_LEFT, false);
    }
    button(fb, k_exact, s->exact ? "Đúng dấu" : "Bỏ qua dấu", s->exact);
    if (s->editing) {
        if (s->message[0]) ui_text_box(fb, (EpdRect){288, 212, 360, 56}, 24, s->message, EPD_DRAW_ALIGN_LEFT, false);
        int shown = 0;
        for (int i = 0; i < FIND_RECENT; ++i) {
            if (!s->recent[i][0]) continue;
            if (!shown) ui_text_box(fb, (EpdRect){36, 280, 400, 44}, 22, "Tìm gần đây", EPD_DRAW_ALIGN_LEFT, false);
            EpdRect r = recent_rect(shown++);
            ui_draw_control_frame(fb, r, 12, 0x90);
            ui_text_box(fb, (EpdRect){r.x + 12, r.y, r.width - 24, r.height}, 24, s->recent[i], EPD_DRAW_ALIGN_LEFT, false);
        }
        ui_keyboard_draw(fb, FIND_KEYBOARD_TOP);
        return;
    }
    draw_status(fb);
    int first = s->page * FIND_ROWS;
    for (int row = 0; row < FIND_ROWS; ++row) {
        size_t i = (size_t)first + (size_t)row;
        if (i >= s->count) break;
        const find_hit_t *h = &s->hits[i];
        EpdRect r = row_rect(row);
        ui_text_box(fb, (EpdRect){r.x, r.y + 2, r.width, 34}, 21, h->title, EPD_DRAW_ALIGN_LEFT, false);
        char text[320];
        size_t m0 = 0, m1 = 0;
        fit_snippet(h, text, sizeof(text), &m0, &m1);
        const int y = r.y + 40;
        ui_text_fixed(fb, r.x, y, FIND_SNIPPET_PX, text, EPD_DRAW_ALIGN_LEFT, false);
        if (m1 > m0) {
            char part[320];
            memcpy(part, text, m0); part[m0] = 0;
            int x0 = r.x + ui_text_fixed_width_px(FIND_SNIPPET_PX, part);
            memcpy(part, text + m0, m1 - m0); part[m1 - m0] = 0;
            int w = ui_text_fixed_width_px(FIND_SNIPPET_PX, part);
            ui_fill_rect_fast((EpdRect){x0, y + FIND_SNIPPET_PX + 8, w > 2 ? w : 2, 3}, UI_GRAY_BLACK, fb);
        }
        ui_hairline(fb, r.y + r.height + 2, r.x, r.width, 0xd0);
    }
    if (s->page > 0) button(fb, k_prev, "Trước", false);
    if (s->scanning) button(fb, k_middle, "Dừng", true);
    else if (s->count) {
        char label[24];
        snprintf(label, sizeof(label), "%d / %d", s->page + 1, pages());
        ui_text_box(fb, k_middle, 26, label, EPD_DRAW_ALIGN_CENTER, false);
    }
    if (s->page + 1 < pages()) button(fb, k_next, "Sau", false);
}

/* ---- 输入 / Input ---- */
static app_redraw_t paint_keyboard(uint8_t *fb, EpdRect *area, bool *fast, bool field) {
    ui_keyboard_update_t u = ui_keyboard_update(fb, FIND_KEYBOARD_TOP, k_field, 30, false, NULL, field);
    if (!u.area.width) return APP_REDRAW_NONE;
    *area = u.area;
    *fast = !u.layout;
    return APP_REDRAW_AREA;
}

static app_redraw_t page_by(int direction) {
    int next = s->page + direction;
    if (next < 0 || next >= pages()) return APP_REDRAW_NONE;
    s->page = next;
    return APP_REDRAW_PAGE;
}

static app_redraw_t tap(uint8_t *fb, int x, int y, EpdRect *area, bool *fast) {
    if (hit(k_back, x, y)) {
        if (s->editing && (s->count || s->scanning || s->done)) { edit_end(); s->message[0] = 0; return APP_REDRAW_PAGE; }
        book_find_close();
        return APP_REDRAW_PAGE;
    }
    if (hit(k_exact, x, y)) {
        s->exact = !s->exact;
        if (!s->editing && s->query[0]) start(s->query);
        return APP_REDRAW_PAGE;
    }
    if (s->editing) {
        if (ui_text_input_tap(&s->edit, k_field, 30, false, NULL, x, y)) return paint_keyboard(fb, area, fast, true);
        if (y < FIND_KEYBOARD_TOP - 12) {
            int shown = 0;
            for (int i = 0; i < FIND_RECENT; ++i) {
                if (!s->recent[i][0]) continue;
                if (hit(recent_rect(shown++), x, y)) { char q[FIND_TEXT_MAX]; memcpy(q, s->recent[i], sizeof(q)); start(q); return APP_REDRAW_PAGE; }
            }
            return APP_REDRAW_NONE;
        }
        ui_keyboard_result_t result = ui_keyboard_tap(x, y, FIND_KEYBOARD_TOP, 0);
        if (result == UI_KEYBOARD_DONE) { char q[FIND_TEXT_MAX]; memcpy(q, s->draft, sizeof(q)); start(q); return APP_REDRAW_PAGE; }
        if (result == UI_KEYBOARD_CHANGED) return paint_keyboard(fb, area, fast, false);
        return APP_REDRAW_NONE;
    }
    if (hit(k_field, x, y)) { if (s->scanning) { s->scanning = false; s->truncated = true; } edit_begin(); return APP_REDRAW_PAGE; }
    if (hit(k_prev, x, y)) return page_by(-1);
    if (hit(k_next, x, y)) return page_by(1);
    if (hit(k_middle, x, y) && s->scanning) { s->scanning = false; s->truncated = true; return APP_REDRAW_PAGE; }
    for (int row = 0; row < FIND_ROWS; ++row) {
        size_t i = (size_t)s->page * FIND_ROWS + (size_t)row;
        if (i >= s->count) break;
        if (!hit(row_rect(row), x, y)) continue;
        s->jump_chapter = s->hits[i].chapter;
        s->jump_offset = s->hits[i].offset;
        s->jump_length = s->hits[i].length;
        s->jump_pending = true;
        book_find_close();
        return APP_REDRAW_PAGE;
    }
    return APP_REDRAW_NONE;
}

app_redraw_t book_find_gesture(app_ctx_t *ctx, const ui_gesture_event_t *ev, EpdRect *area, bool *fast) {
    if (!s || !s->active) return APP_REDRAW_NONE;
    uint8_t *fb = ctx->fb;
    if (s->editing) {
        if (ev->type == UI_GESTURE_PRESS)
            return ui_keyboard_press(ev->x0, ev->y0, FIND_KEYBOARD_TOP, 0) ? paint_keyboard(fb, area, fast, false) : APP_REDRAW_NONE;
        bool feedback = ev->type != UI_GESTURE_LONG_PRESS && ui_keyboard_release();
        if (ev->type == UI_GESTURE_TAP) {
            app_redraw_t r = tap(ctx->fb, ev->x0, ev->y0, area, fast);
            return r == APP_REDRAW_NONE && feedback ? paint_keyboard(fb, area, fast, false) : r;
        }
        return feedback ? paint_keyboard(fb, area, fast, false) : APP_REDRAW_NONE;
    }
    if (ev->type == UI_GESTURE_TAP) return tap(ctx->fb, ev->x0, ev->y0, area, fast);
    if (ev->type == UI_GESTURE_SWIPE_U) return page_by(1);
    if (ev->type == UI_GESTURE_SWIPE_D) return page_by(-1);
    if (ev->type == UI_GESTURE_SWIPE_R && ev->x0 < 80) { book_find_close(); return APP_REDRAW_PAGE; }
    return APP_REDRAW_NONE;
}

app_redraw_t book_find_key(int key) {
    if (!s || !s->active) return APP_REDRAW_NONE;
    if (key == UI_KEY_2 || s->editing) {
        if (s->editing && (s->count || s->done)) { edit_end(); return APP_REDRAW_PAGE; }
        book_find_close();
        return APP_REDRAW_PAGE;
    }
    if (key == UI_KEY_1) return s->page ? page_by(-1) : (book_find_close(), APP_REDRAW_PAGE);
    return page_by(1);
}

app_redraw_t book_find_volume(int direction) {
    if (!s || !s->active || s->editing) return APP_REDRAW_NONE;
    return page_by(direction > 0 ? 1 : -1);
}
