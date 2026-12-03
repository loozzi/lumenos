/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：Full 底栏“Ứng dụng”页：三列网格列出内置小应用（Sudoku、Flashcard），点按打开。
 * English: Full's "Ứng dụng" tab: a three-column grid of built-in mini apps (Sudoku, Flashcard), opened by tap.
 *
 * 冻结：绘制不读卡、不分配；Love Book 不注册本页。
 * Frozen: drawing never touches the card or allocates; Love Book does not register this page.
 */
#include "app.h"
#include "app_registry.h"
#include "app_content_open.h"
#include "ui_gesture.h"
#include "ui_kit.h"
#include "ui_menu.h"
#include "ui_nav.h"

extern const app_desc_t app_sudoku;
extern const app_desc_t app_vocab;

typedef struct {
    const char *label;
    const app_desc_t *app;
    void (*mark)(uint8_t *fb, int cx, int cy);
    void (*before_open)(void);
} apps_entry_t;

static void sudoku_mark(uint8_t *fb, int cx, int cy);
static void flashcard_mark(uint8_t *fb, int cx, int cy);

static const apps_entry_t k_entries[] = {
    {"Sudoku", &app_sudoku, sudoku_mark, NULL},
    {"Flashcard", &app_vocab, flashcard_mark, app_vocab_request_from_apps},
};
#define APPS_COUNT ((int)(sizeof(k_entries) / sizeof(k_entries[0])))

/* ---- 布局 / Layout ---- */
#define GRID_X 36
#define GRID_Y 180
#define TILE_W 188
#define TILE_H 214
#define TILE_GAP 24
#define TILE_COLUMNS 3

static EpdRect tile_rect(int index) {
    return (EpdRect){GRID_X + (index % TILE_COLUMNS) * (TILE_W + TILE_GAP),
                     GRID_Y + (index / TILE_COLUMNS) * (TILE_H + TILE_GAP), TILE_W, TILE_H};
}

// Sudoku 图标：3×3 小格加几个数字，纯黑白以便快刷。/ Sudoku mark: a 3×3 mini grid with a few digits, pure black/white for fast refresh.
static void sudoku_mark(uint8_t *fb, int cx, int cy) {
    const int size = 96, x = cx - size / 2, y = cy - size / 2, step = size / 3;
    ui_fill_round_rect(fb, (EpdRect){x, y, size, size}, 10, UI_GRAY_BLACK);
    ui_fill_round_rect(fb, (EpdRect){x + 4, y + 4, size - 8, size - 8}, 7, UI_GRAY_WHITE);
    for (int k = 1; k < 3; k++) {
        ui_fill_rect_fast((EpdRect){x + k * step - 1, y + 4, 2, size - 8}, UI_GRAY_BLACK, fb);
        ui_fill_rect_fast((EpdRect){x + 4, y + k * step - 1, size - 8, 2}, UI_GRAY_BLACK, fb);
    }
    static const struct { int col, row; const char *digit; } k_digits[] = {
        {0, 0, "5"}, {2, 0, "3"}, {1, 1, "7"}, {0, 2, "1"}, {2, 2, "9"},
    };
    for (unsigned i = 0; i < sizeof(k_digits) / sizeof(k_digits[0]); i++)
        ui_text_fixed_vc(fb, x + k_digits[i].col * step + step / 2, y + k_digits[i].row * step + step / 2, 24,
                         k_digits[i].digit, EPD_DRAW_ALIGN_CENTER, false);
}

// Flashcard 图标：错开叠放的两张卡，前卡写 Aa。/ Flashcard mark: two offset stacked cards, "Aa" on the front one.
static void flashcard_mark(uint8_t *fb, int cx, int cy) {
    const EpdRect back = {cx - 36, cy - 46, 84, 64}, front = {cx - 48, cy - 22, 84, 64};
    ui_fill_round_rect(fb, back, 10, UI_GRAY_BLACK);
    ui_fill_round_rect(fb, ui_inset_rect(back, 4), 7, UI_GRAY_WHITE);
    ui_fill_round_rect(fb, ui_inset_rect(front, -4), 13, UI_GRAY_WHITE);
    ui_fill_round_rect(fb, front, 10, UI_GRAY_BLACK);
    ui_fill_round_rect(fb, ui_inset_rect(front, 4), 7, UI_GRAY_WHITE);
    ui_text_fixed_vc(fb, front.x + front.width / 2, front.y + front.height / 2, 30, "Aa", EPD_DRAW_ALIGN_CENTER, false);
}

static void open_entry(app_ctx_t *ctx, int index) {
    if (k_entries[index].before_open) k_entries[index].before_open();
    ctx->request_app = k_entries[index].app;
}

static void render(app_ctx_t *ctx, uint8_t *fb) {
    (void)ctx;
    ui_clear_page(fb);
    ui_nav_status(fb);
    ui_text_vc(fb, GRID_X, 117, 40, "Ứng dụng", EPD_DRAW_ALIGN_LEFT, false);
    for (int i = 0; i < APPS_COUNT; i++) {
        const EpdRect r = tile_rect(i);
        ui_fill_round_rect(fb, r, 24, UI_GRAY_BLACK);
        ui_fill_round_rect(fb, ui_inset_rect(r, 3), 21, UI_GRAY_WHITE);
        k_entries[i].mark(fb, r.x + r.width / 2, r.y + 86);
        ui_text_box(fb, (EpdRect){r.x + 12, r.y + 150, r.width - 24, 48}, 28, k_entries[i].label,
                    EPD_DRAW_ALIGN_CENTER, false);
    }
    ui_nav_draw(fb, UI_NAV_TAB_APPS);
}

static app_redraw_t apps_gesture(app_ctx_t *ctx, const ui_gesture_event_t *ev) {
    if (ev->type != UI_GESTURE_TAP) return APP_REDRAW_NONE;
    const int tab = ui_nav_hit(ev->x0, ev->y0);
    if (tab >= 0) { ui_nav_request(ctx, tab); return APP_REDRAW_NONE; }
    for (int i = 0; i < APPS_COUNT; i++)
        if (ui_rect_hit(tile_rect(i), ev->x0, ev->y0)) { open_entry(ctx, i); return APP_REDRAW_NONE; }
    return APP_REDRAW_NONE;
}

static app_redraw_t apps_key(app_ctx_t *ctx, int key) {
    if (key == UI_KEY_2) return APP_REDRAW_FULL;
    if (key == UI_KEY_3) { open_entry(ctx, 0); return APP_REDRAW_NONE; }
    ctx->request_app = app_home_page();
    return APP_REDRAW_NONE;
}

const app_desc_t app_apps = {
    .title = "Ứng dụng", .detail = "Trò chơi và tiện ích", .owns_keys = true, .persistent_navigation = true,
    .render = render, .on_gesture = apps_gesture, .on_key = apps_key,
};
