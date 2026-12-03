/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：Sudoku 页：选难度（Dễ/Trung bình/Khó）或继续上局；点格选中，点数字填入，支持笔记、清除、撤销与冲突标记。
 * 盘面纯黑白，落子只差分快刷内容区，每 16 次后整页刷一次去残影。进度存 NVS：离页、锁屏前、每 10 步与完成时。
 * English: Sudoku page: pick Easy/Medium/Hard or resume; tap a cell, then a digit, with notes, erase, undo and conflict
 * marks. The board is pure black/white so moves only DU-diff the content area, with a page refresh every 16 moves.
 * Progress lives in NVS: saved on exit, before lock, every 10 moves and on completion.
 *
 * 冻结：绘制不分配、不读写存储；Love Book 不注册本页。
 * Frozen: drawing never allocates or touches storage; Love Book does not register this page.
 */
#include "app.h"
#include "app_registry.h"
#include "sudoku.h"
#include "ui_gesture.h"
#include "ui_kit.h"
#include "ui_menu.h"
#include "ui_nav.h"
#include <stdio.h>
#include <string.h>
#include "esp_random.h"
#include "nvs.h"

extern const app_desc_t app_apps;

#define SUDOKU_NAMESPACE "lumen_sudoku"
#define SUDOKU_KEY "game"
// 快刷累计次数到此整页刷新一次。/ Page-refresh after this many fast updates.
#define FAST_UPDATES_BEFORE_PAGE 16
#define SAVE_EVERY_MOVES 10
// 两次操作间最多计入 5 分钟，离开或熄屏不累计。/ Count at most 5 minutes between inputs, so idle time is not timed.
#define MAX_IDLE_MS 300000

enum { VIEW_MENU, VIEW_GAME };
static int s_view;
static sudoku_game_t s_game;
static bool s_has_game, s_notes_mode;
static int s_selected = -1, s_fast_updates, s_unsaved_moves;
static int64_t s_last_input_ms, s_carry_ms;
static char s_message[96];

static const char *const k_level_names[SUDOKU_LEVELS] = {"Dễ", "Trung bình", "Khó"};

/* ---- 布局 / Layout ---- */
#define BOARD_X 36
#define BOARD_Y 168
#define CELL 68
#define BOARD (CELL * 9)
#define KEY_Y 800
#define KEY_H 96
#define TOOL_Y 916
#define TOOL_H 88
static const EpdRect k_back = {26, 82, 64, 64};
// 快刷区域：状态栏以下到底栏保护带以上。/ Fast area: below the status bar, above the navigation guard.
static const EpdRect k_content = {0, 64, UI_LOCK_WIDTH, 1016};
static const EpdRect k_resume = {36, 196, 612, 110};

enum { TOOL_UNDO, TOOL_ERASE, TOOL_NOTES, TOOL_MENU, TOOL_COUNT };
static const char *const k_tool_labels[TOOL_COUNT] = {"Hoàn tác", "Xoá", "Ghi chú", "Chọn ván"};

static EpdRect cell_rect(int cell) {
    return (EpdRect){BOARD_X + (cell % 9) * CELL, BOARD_Y + (cell / 9) * CELL, CELL, CELL};
}
static EpdRect key_rect(int digit) { return (EpdRect){BOARD_X + (digit - 1) * CELL + 2, KEY_Y, CELL - 4, KEY_H}; }
static EpdRect tool_rect(int tool) { return (EpdRect){BOARD_X + tool * 157, TOOL_Y, 141, TOOL_H}; }
static EpdRect level_rect(int level) { return (EpdRect){36, 400 + level * 116, 612, 100}; }

/* ---- 存档 / Storage ---- */
static void save_game(void) {
    nvs_handle_t h;
    if (nvs_open(SUDOKU_NAMESPACE, NVS_READWRITE, &h) != ESP_OK) return;
    esp_err_t err = nvs_set_blob(h, SUDOKU_KEY, &s_game, sizeof(s_game));
    if (err == ESP_OK) nvs_commit(h);
    nvs_close(h);
    s_unsaved_moves = 0;
}

static void load_game(void) {
    s_has_game = false;
    nvs_handle_t h;
    if (nvs_open(SUDOKU_NAMESPACE, NVS_READONLY, &h) != ESP_OK) return;
    size_t size = sizeof(s_game);
    const bool ok = nvs_get_blob(h, SUDOKU_KEY, &s_game, &size) == ESP_OK && size == sizeof(s_game);
    nvs_close(h);
    s_has_game = ok && sudoku_game_valid(&s_game) && !s_game.won;
}

// 计时：只累计两次操作之间的活跃时间。/ Timing: accumulate active time between inputs only.
static void tick_elapsed(int64_t now_ms) {
    if (s_view == VIEW_GAME && s_has_game && !s_game.won && s_last_input_ms) {
        int64_t delta = now_ms - s_last_input_ms;
        if (delta > MAX_IDLE_MS) delta = MAX_IDLE_MS;
        if (delta > 0) s_carry_ms += delta;
        s_game.elapsed_s += (uint32_t)(s_carry_ms / 1000);
        s_carry_ms %= 1000;
    }
    s_last_input_ms = now_ms;
}

static void elapsed_text(char *out, size_t cap, uint32_t seconds) {
    if (seconds >= 3600) snprintf(out, cap, "%u giờ %u phút", (unsigned)(seconds / 3600), (unsigned)(seconds / 60 % 60));
    else snprintf(out, cap, "%u phút", (unsigned)(seconds / 60));
}

/* ---- 绘制 / Drawing ---- */
static void header(uint8_t *fb, const char *title, const char *right) {
    ui_clear_page(fb);
    ui_nav_status(fb);
    ui_nav_back(fb, 36, 79);
    ui_text_vc(fb, 342, 117, 36, title, EPD_DRAW_ALIGN_CENTER, false);
    if (right && right[0]) ui_text_box(fb, (EpdRect){424, 93, 224, 48}, 22, right, EPD_DRAW_ALIGN_RIGHT, false);
}

static void outline(uint8_t *fb, EpdRect r, int radius, int width, bool dark) {
    ui_fill_round_rect(fb, r, radius, UI_GRAY_BLACK);
    if (!dark) ui_fill_round_rect(fb, ui_inset_rect(r, width), radius - width, UI_GRAY_WHITE);
}

static void button(uint8_t *fb, EpdRect r, const char *label, const char *detail, bool dark) {
    outline(fb, r, 20, 3, dark);
    if (detail && detail[0]) {
        ui_text_box(fb, (EpdRect){r.x + 28, r.y, r.width - 220, r.height}, 30, label, EPD_DRAW_ALIGN_LEFT, dark);
        ui_text_box(fb, (EpdRect){r.x + r.width - 220, r.y, 192, r.height}, 24, detail, EPD_DRAW_ALIGN_RIGHT, dark);
    } else {
        ui_text_box(fb, (EpdRect){r.x + 12, r.y, r.width - 24, r.height}, 28, label, EPD_DRAW_ALIGN_CENTER, dark);
    }
}

static void render_menu(uint8_t *fb) {
    header(fb, "Sudoku", NULL);
    char line[96], time[32];
    if (s_has_game) {
        elapsed_text(time, sizeof(time), s_game.elapsed_s);
        snprintf(line, sizeof(line), "%s · %s", k_level_names[s_game.level], time);
        button(fb, k_resume, "Tiếp tục ván đang chơi", line, true);
    } else {
        ui_text_box(fb, (EpdRect){48, 196, 588, 110}, 26, "Chọn mức độ để bắt đầu ván mới.", EPD_DRAW_ALIGN_LEFT, false);
    }
    ui_text_box(fb, (EpdRect){48, 340, 588, 48}, 28, "Ván mới", EPD_DRAW_ALIGN_LEFT, false);
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        snprintf(line, sizeof(line), "%d số cho sẵn", sudoku_level_clues((sudoku_level_t)level));
        button(fb, level_rect(level), k_level_names[level], line, false);
    }
    if (s_message[0]) ui_text_box(fb, (EpdRect){48, 760, 588, 48}, 24, s_message, EPD_DRAW_ALIGN_CENTER, false);
    ui_nav_draw(fb, UI_NAV_TAB_APPS);
}

// 题面数字大而粗（错位重画加粗），玩家数字较小、常规粗细；纯黑白便于快刷。
// Givens are large and bolded by offset redraws; player digits are smaller and regular, all pure black/white.
static void cell_digit(uint8_t *fb, EpdRect r, int digit, bool given, bool inverted) {
    char text[2] = {(char)('0' + digit), 0};
    const int cx = r.x + r.width / 2, cy = r.y + r.height / 2;
    if (!given) { ui_text_fixed_vc(fb, cx, cy + 2, 34, text, EPD_DRAW_ALIGN_CENTER, inverted); return; }
    ui_text_fixed_vc(fb, cx, cy, 44, text, EPD_DRAW_ALIGN_CENTER, inverted);
    ui_text_fixed_vc(fb, cx + 1, cy, 44, text, EPD_DRAW_ALIGN_CENTER, inverted);
    ui_text_fixed_vc(fb, cx, cy + 1, 44, text, EPD_DRAW_ALIGN_CENTER, inverted);
}

static void cell_notes(uint8_t *fb, EpdRect r, uint16_t notes, bool inverted) {
    const int step = r.width / 3;
    for (int d = 1; d <= 9; d++) {
        if (!(notes & (1u << d))) continue;
        char text[2] = {(char)('0' + d), 0};
        ui_text_fixed_vc(fb, r.x + ((d - 1) % 3) * step + step / 2, r.y + ((d - 1) / 3) * step + step / 2 + 1, 18, text,
                         EPD_DRAW_ALIGN_CENTER, inverted);
    }
}

// 冲突标记：格子左上角的小三角。/ Conflict mark: a small triangle in the cell's top-left corner.
static void conflict_mark(uint8_t *fb, EpdRect r, bool inverted) {
    for (int k = 0; k < 14; k++)
        ui_fill_rect_fast((EpdRect){r.x + 3, r.y + 3 + k, 14 - k, 1}, inverted ? UI_GRAY_WHITE : UI_GRAY_BLACK, fb);
}

static void draw_board(uint8_t *fb) {
    const int focus = s_selected >= 0 ? s_game.value[s_selected] : 0;
    ui_fill_rect_fast((EpdRect){BOARD_X, BOARD_Y, BOARD, BOARD}, UI_GRAY_WHITE, fb);
    for (int i = 0; i < SUDOKU_CELLS; i++) {
        const EpdRect r = cell_rect(i), inner = ui_inset_rect(r, 3);
        const bool selected = i == s_selected;
        if (selected) {
            ui_fill_rect_fast(inner, UI_GRAY_BLACK, fb);
        } else if (focus && s_game.value[i] == focus) {
            // 同数字的格子加粗框。/ Cells sharing the selected digit get a heavy frame.
            ui_fill_rect_fast(inner, UI_GRAY_BLACK, fb);
            ui_fill_rect_fast(ui_inset_rect(inner, 4), UI_GRAY_WHITE, fb);
        }
        if (s_game.value[i]) {
            cell_digit(fb, r, s_game.value[i], s_game.given[i] != 0, selected);
            if (!s_game.given[i] && sudoku_conflict(&s_game, i)) conflict_mark(fb, inner, selected);
        } else if (s_game.notes[i]) {
            cell_notes(fb, r, s_game.notes[i], selected);
        }
    }
    for (int k = 0; k <= 9; k++) {
        const int thick = k % 3 ? 1 : 4, pos = k * CELL - thick / 2;
        const int x = BOARD_X + (k == 9 ? BOARD - thick : k ? pos : 0);
        const int y = BOARD_Y + (k == 9 ? BOARD - thick : k ? pos : 0);
        ui_fill_rect_fast((EpdRect){x, BOARD_Y, thick, BOARD}, UI_GRAY_BLACK, fb);
        ui_fill_rect_fast((EpdRect){BOARD_X, y, BOARD, thick}, UI_GRAY_BLACK, fb);
    }
}

static void draw_controls(uint8_t *fb) {
    for (int d = 1; d <= 9; d++) {
        const EpdRect r = key_rect(d);
        const int left = 9 - sudoku_digit_count(&s_game, d);
        char text[12] = {(char)('0' + d), 0};
        if (left > 0) outline(fb, r, 14, 2, false);
        ui_text_fixed_vc(fb, r.x + r.width / 2, r.y + 40, 40, text, EPD_DRAW_ALIGN_CENTER, false);
        if (left > 0) {
            snprintf(text, sizeof(text), "%d", left);
            ui_text_fixed_vc(fb, r.x + r.width / 2, r.y + 78, 18, text, EPD_DRAW_ALIGN_CENTER, false);
        }
    }
    for (int t = 0; t < TOOL_COUNT; t++) {
        const bool dark = t == TOOL_NOTES && s_notes_mode;
        const EpdRect r = tool_rect(t);
        outline(fb, r, 18, 2, dark);
        ui_text_box(fb, (EpdRect){r.x + 6, r.y, r.width - 12, r.height}, 26, k_tool_labels[t], EPD_DRAW_ALIGN_CENTER, dark);
    }
}

static void draw_won(uint8_t *fb) {
    char time[32], line[96];
    elapsed_text(time, sizeof(time), s_game.elapsed_s);
    const EpdRect panel = {36, KEY_Y, 612, 204};
    outline(fb, panel, 24, 3, true);
    ui_text_box(fb, (EpdRect){60, KEY_Y + 18, 564, 64}, 40, "Hoàn thành!", EPD_DRAW_ALIGN_CENTER, true);
    snprintf(line, sizeof(line), "Mức %s · %s", k_level_names[s_game.level], time);
    ui_text_box(fb, (EpdRect){60, KEY_Y + 86, 564, 44}, 26, line, EPD_DRAW_ALIGN_CENTER, true);
    ui_text_box(fb, (EpdRect){60, KEY_Y + 140, 564, 44}, 24, "Chạm để chọn ván mới", EPD_DRAW_ALIGN_CENTER, true);
}

static void render_game(uint8_t *fb) {
    char time[32], right[64];
    elapsed_text(time, sizeof(time), s_game.elapsed_s);
    snprintf(right, sizeof(right), "%s · %s", k_level_names[s_game.level], time);
    header(fb, "Sudoku", right);
    draw_board(fb);
    if (s_game.won) draw_won(fb);
    else draw_controls(fb);
    ui_nav_draw(fb, UI_NAV_TAB_APPS);
}

static void render(app_ctx_t *ctx, uint8_t *fb) {
    (void)ctx;
    if (s_view == VIEW_GAME && (s_has_game || s_game.won)) render_game(fb);
    else render_menu(fb);
}

/* ---- 操作 / Actions ---- */
// 落子后快刷内容区，累计若干次改为整页刷新。/ Fast-refresh the content after a move; every few, refresh the page.
static app_redraw_t board_changed(app_ctx_t *ctx) {
    render(ctx, ctx->fb);
    if (++s_fast_updates >= FAST_UPDATES_BEFORE_PAGE) { s_fast_updates = 0; return APP_REDRAW_PAGE; }
    return APP_REDRAW_AREA;
}

static void after_move(void) {
    if (s_game.won) { s_selected = -1; save_game(); return; }
    if (++s_unsaved_moves >= SAVE_EVERY_MOVES) save_game();
}

static app_redraw_t start_game(app_ctx_t *ctx, sudoku_level_t level) {
    if (!sudoku_game_new(&s_game, level, esp_random())) {
        snprintf(s_message, sizeof(s_message), "Không tạo được đề, hãy thử lại");
        return APP_REDRAW_PAGE;
    }
    s_message[0] = 0;
    s_has_game = true;
    s_selected = -1;
    s_notes_mode = false;
    s_fast_updates = 0;
    s_carry_ms = 0;
    s_last_input_ms = ctx->now_ms;
    s_view = VIEW_GAME;
    save_game();
    return APP_REDRAW_PAGE;
}

static app_redraw_t open_menu(app_ctx_t *ctx) {
    tick_elapsed(ctx->now_ms);
    if (s_has_game) save_game();
    if (s_game.won) s_has_game = false;
    s_view = VIEW_MENU;
    return APP_REDRAW_PAGE;
}

static app_redraw_t enter_digit(app_ctx_t *ctx, int digit) {
    if (s_selected < 0 || s_game.given[s_selected]) {
        // 未选空格时点数字：高亮该数字所在格。/ With no editable cell, a digit tap highlights that digit.
        for (int i = 0; i < SUDOKU_CELLS; i++)
            if (s_game.value[i] == digit) { s_selected = i; return board_changed(ctx); }
        return APP_REDRAW_NONE;
    }
    bool changed;
    if (s_notes_mode && !s_game.value[s_selected]) changed = sudoku_game_toggle_note(&s_game, s_selected, digit);
    else changed = sudoku_game_set(&s_game, s_selected, s_game.value[s_selected] == digit ? 0 : digit);
    if (!changed) return APP_REDRAW_NONE;
    after_move();
    return s_game.won ? APP_REDRAW_PAGE : board_changed(ctx);
}

static app_redraw_t game_tap(app_ctx_t *ctx, int x, int y) {
    tick_elapsed(ctx->now_ms);
    if (s_game.won) return y >= KEY_Y && y < KEY_Y + 204 ? open_menu(ctx) : APP_REDRAW_NONE;
    if (x >= BOARD_X && x < BOARD_X + BOARD && y >= BOARD_Y && y < BOARD_Y + BOARD) {
        const int cell = (y - BOARD_Y) / CELL * 9 + (x - BOARD_X) / CELL;
        s_selected = cell == s_selected ? -1 : cell;
        return board_changed(ctx);
    }
    for (int d = 1; d <= 9; d++)
        if (ui_rect_hit(key_rect(d), x, y)) return enter_digit(ctx, d);
    for (int t = 0; t < TOOL_COUNT; t++) {
        if (!ui_rect_hit(tool_rect(t), x, y)) continue;
        if (t == TOOL_MENU) return open_menu(ctx);
        if (t == TOOL_NOTES) { s_notes_mode = !s_notes_mode; return board_changed(ctx); }
        if (t == TOOL_UNDO) {
            if (!sudoku_game_undo(&s_game)) return APP_REDRAW_NONE;
            s_selected = s_game.undo[s_game.undo_count].cell;
        } else if (s_selected < 0 || !sudoku_game_set(&s_game, s_selected, 0)) {
            return APP_REDRAW_NONE;
        }
        after_move();
        return board_changed(ctx);
    }
    return APP_REDRAW_NONE;
}

static app_redraw_t back(app_ctx_t *ctx) {
    if (s_view == VIEW_GAME) return open_menu(ctx);
    ctx->request_app = &app_apps;
    return APP_REDRAW_NONE;
}

static app_redraw_t sudoku_gesture(app_ctx_t *ctx, const ui_gesture_event_t *ev) {
    if (ev->type != UI_GESTURE_TAP) return APP_REDRAW_NONE;
    const int x = ev->x0, y = ev->y0;
    const int tab = ui_nav_hit(x, y);
    if (tab >= 0) { ui_nav_request(ctx, tab); return APP_REDRAW_NONE; }
    if (ui_rect_hit(k_back, x, y)) return back(ctx);
    if (s_view == VIEW_GAME) return game_tap(ctx, x, y);
    if (s_has_game && ui_rect_hit(k_resume, x, y)) {
        s_view = VIEW_GAME;
        s_fast_updates = 0;
        s_last_input_ms = ctx->now_ms;
        return APP_REDRAW_PAGE;
    }
    for (int level = 0; level < SUDOKU_LEVELS; level++)
        if (ui_rect_hit(level_rect(level), x, y)) return start_game(ctx, (sudoku_level_t)level);
    return APP_REDRAW_NONE;
}

static app_redraw_t sudoku_key(app_ctx_t *ctx, int key) {
    if (key == UI_KEY_2) { s_fast_updates = 0; return APP_REDRAW_FULL; }
    if (key == UI_KEY_3) {
        if (s_view == VIEW_GAME && !s_game.won && sudoku_game_undo(&s_game)) {
            tick_elapsed(ctx->now_ms);
            s_selected = s_game.undo[s_game.undo_count].cell;
            after_move();
            return board_changed(ctx);
        }
        return APP_REDRAW_NONE;
    }
    return back(ctx);
}

static EpdRect area_hint(app_ctx_t *ctx) { (void)ctx; return k_content; }

static void sudoku_enter(app_ctx_t *ctx) {
    load_game();
    s_view = VIEW_MENU;
    s_selected = -1;
    s_notes_mode = false;
    s_fast_updates = 0;
    s_unsaved_moves = 0;
    s_message[0] = 0;
    s_last_input_ms = ctx->now_ms;
}

static void sudoku_exit(app_ctx_t *ctx) {
    tick_elapsed(ctx->now_ms);
    if (s_has_game && s_view == VIEW_GAME) save_game();
}

static void before_lock(app_ctx_t *ctx) {
    tick_elapsed(ctx->now_ms);
    if (s_has_game && s_view == VIEW_GAME) save_game();
}

const app_desc_t app_sudoku = {
    .title = "Sudoku", .detail = "Trò chơi điền số", .owns_keys = true, .persistent_navigation = true,
    .on_enter = sudoku_enter, .on_exit = sudoku_exit, .on_before_lock = before_lock,
    .render = render, .on_gesture = sudoku_gesture, .on_key = sudoku_key, .area_hint = area_hint,
};
