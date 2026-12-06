/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：Dò mìn 页：选难度（Dễ 9×10/Trung bình 12×14/Khó 14×16）或继续上局；点格翻开，长按插旗，
 * “Cắm cờ”模式下二者对调；点已翻开的数字快开。首格及周围必无雷。盘面纯黑白，操作只快刷内容区，每 16 次整页刷新。
 * 进度存 NVS：离页、锁屏前、每 10 步与结束时；战绩经 game_shell 存入 lumen_games。
 * English: Minesweeper page: pick Easy 9×10 / Medium 12×14 / Hard 14×16 or resume; tap opens, long press flags,
 * and "Cắm cờ" mode swaps them; tapping an opened number chords. The first cell and its neighbours never hold a
 * mine. The board is pure black/white so moves fast-refresh the content area, with a page refresh every 16.
 * Progress is saved to NVS on exit, before lock, every 10 moves and at the end; records go to lumen_games.
 *
 * 冻结：绘制不分配、不读写存储；Love Book 不注册本页；无撤销。
 * Frozen: drawing never allocates or touches storage; Love Book does not register this page; there is no undo.
 */
#include "app.h"
#include "app_registry.h"
#include "game_kit.h"
#include "game_shell.h"
#include "minesweeper.h"
#include "ui_gesture.h"
#include "ui_kit.h"
#include "ui_menu.h"
#include "ui_nav.h"
#include <stdio.h>
#include <string.h>
#include "esp_random.h"

extern const app_desc_t app_apps;

#define MINES_NAMESPACE "lumen_mines"
#define MINES_KEY "game"
// 战绩键，位于 GAME_SHELL_STATS_NAMESPACE。/ Records key inside GAME_SHELL_STATS_NAMESPACE.
#define MINES_STATS_KEY "mines"

enum { VIEW_MENU, VIEW_GAME };
static int s_view;
static mines_game_t s_game;
static game_stats_t s_stats;
static game_clock_t s_clock;
static game_refresh_t s_refresh;
static bool s_has_game, s_flag_mode, s_new_record;
static int s_unsaved_moves;

static const char *const k_level_names[MINES_LEVELS] = {"Dễ", "Trung bình", "Khó"};

/* ---- 布局 / Layout ---- */
#define BOARD_Y 168
#define TOOL_Y 916
#define TOOL_H 88
static const int k_cell_px[MINES_LEVELS] = {68, 51, 43};
// 快刷区域：状态栏以下到底栏保护带以上。/ Fast area: below the status bar, above the navigation guard.
static const EpdRect k_content = {0, 64, UI_LOCK_WIDTH, 1016};
static const EpdRect k_result = {36, 892, 612, 196};

enum { TOOL_OPEN, TOOL_FLAG, TOOL_MENU, TOOL_COUNT };
static const char *const k_tool_labels[TOOL_COUNT] = {"Mở ô", "Cắm cờ", "Chọn ván"};

static int cell_px(void) { return k_cell_px[s_game.level]; }
static int board_x(void) { return (UI_LOCK_WIDTH - s_game.cols * cell_px()) / 2; }
static EpdRect board_rect(void) { return (EpdRect){board_x(), BOARD_Y, s_game.cols * cell_px(), s_game.rows * cell_px()}; }
static EpdRect cell_rect(int cell) {
    const int px = cell_px();
    return (EpdRect){board_x() + (cell % s_game.cols) * px, BOARD_Y + (cell / s_game.cols) * px, px, px};
}
static EpdRect tool_rect(int tool) { return (EpdRect){36 + tool * 208, TOOL_Y, 196, TOOL_H}; }

static int cell_at(int x, int y) {
    const EpdRect b = board_rect();
    if (!ui_rect_hit(b, (uint16_t)x, (uint16_t)y)) return -1;
    return (y - b.y) / cell_px() * s_game.cols + (x - b.x) / cell_px();
}

/* ---- 存档 / Storage ---- */
static void save_game(void) {
    game_shell_save(MINES_NAMESPACE, MINES_KEY, &s_game, sizeof(s_game));
    s_unsaved_moves = 0;
}

static void load_game(void) {
    const bool ok = game_shell_load(MINES_NAMESPACE, MINES_KEY, &s_game, sizeof(s_game));
    s_has_game = ok && mines_game_valid(&s_game) && !mines_finished(&s_game);
}

// 计时：布雷后才开始，只累计两次操作之间的时间。/ Timing starts once mines are placed and counts input gaps only.
static void tick_elapsed(int64_t now_ms) {
    game_clock_tick(&s_clock, now_ms, s_view == VIEW_GAME && s_has_game && s_game.state == MINES_PLAYING,
                    &s_game.elapsed_s);
}

/* ---- 绘制 / Drawing ---- */
static void render_menu(uint8_t *fb) {
    char resume[96], time[32], details[MINES_LEVELS][32];
    const char *detail_ptrs[MINES_LEVELS];
    if (s_has_game) {
        game_clock_text(time, sizeof(time), s_game.elapsed_s);
        snprintf(resume, sizeof(resume), "%s · %s", k_level_names[s_game.level], time);
    }
    for (int level = 0; level < MINES_LEVELS; level++) {
        mines_level_info_t info;
        mines_level_info((mines_level_t)level, &info);
        snprintf(details[level], sizeof(details[level]), "%u×%u · %u mìn", info.cols, info.rows, info.mines);
        detail_ptrs[level] = details[level];
    }
    const game_shell_menu_t menu = {
        .title = "Dò mìn", .resume_detail = s_has_game ? resume : NULL, .level_names = k_level_names,
        .level_details = detail_ptrs, .levels = MINES_LEVELS, .stats = &s_stats,
    };
    game_shell_render_menu(fb, &menu);
}

static uint8_t ink(bool inverted) { return inverted ? UI_GRAY_WHITE : UI_GRAY_BLACK; }

// 雷：实心圆加四根刺。/ Mine: a solid disc with four spikes.
static void mine_glyph(uint8_t *fb, EpdRect r, bool inverted) {
    const int d = r.width / 2, cx = r.x + r.width / 2, cy = r.y + r.height / 2, spike = r.width * 3 / 10, t = r.width >= 60 ? 4 : 3;
    ui_fill_round_rect(fb, (EpdRect){cx - d / 2, cy - d / 2, d, d}, d / 2, ink(inverted));
    ui_fill_rect_fast((EpdRect){cx - spike, cy - t / 2, spike * 2, t}, ink(inverted), fb);
    ui_fill_rect_fast((EpdRect){cx - t / 2, cy - spike, t, spike * 2}, ink(inverted), fb);
}

// 旗：旗杆、左向三角旗面与底座。/ Flag: pole, a left-pointing pennant and a base.
static void flag_glyph(uint8_t *fb, EpdRect r, bool inverted) {
    const int s = r.width, pole_x = r.x + s * 58 / 100, top = r.y + s * 22 / 100, bottom = r.y + s * 76 / 100;
    const int t = s >= 60 ? 4 : 3, half = s * 15 / 100, max_w = s * 28 / 100;
    ui_fill_rect_fast((EpdRect){pole_x, top, t, bottom - top}, ink(inverted), fb);
    for (int k = 0; k <= half * 2; k++) {
        const int dist = k < half ? half - k : k - half, w = max_w * (half - dist) / half;
        const int width = w < 1 ? 1 : w;
        ui_fill_rect_fast((EpdRect){pole_x - width, top + k, width, 1}, ink(inverted), fb);
    }
    ui_fill_rect_fast((EpdRect){pole_x - s * 16 / 100, bottom, s * 32 / 100 + t, t}, ink(inverted), fb);
}

// 错旗上的叉。/ Cross over a wrong flag.
static void cross_glyph(uint8_t *fb, EpdRect r) {
    const int pad = r.width / 6, len = r.width - pad * 2, t = r.width >= 60 ? 4 : 3;
    for (int k = 0; k < len; k++) {
        ui_fill_rect_fast((EpdRect){r.x + pad + k, r.y + pad + k, t, t}, UI_GRAY_BLACK, fb);
        ui_fill_rect_fast((EpdRect){r.x + r.width - pad - k - t, r.y + pad + k, t, t}, UI_GRAY_BLACK, fb);
    }
}

static void number_glyph(uint8_t *fb, EpdRect r, int number) {
    char text[2] = {(char)('0' + number), 0};
    const int cx = r.x + r.width / 2, cy = r.y + r.height / 2, px = r.width * 62 / 100;
    ui_text_fixed_vc(fb, cx, cy, px, text, EPD_DRAW_ALIGN_CENTER, false);
    ui_text_fixed_vc(fb, cx + 1, cy, px, text, EPD_DRAW_ALIGN_CENTER, false);
}

static void draw_cell(uint8_t *fb, int i) {
    const uint8_t c = s_game.cell[i];
    const EpdRect r = cell_rect(i), inner = ui_inset_rect(r, 2);
    const bool lost = s_game.state == MINES_LOST;
    if (c & MINES_CELL_OPEN) {
        if (c & MINES_CELL_MINE) {
            ui_fill_rect_fast(inner, UI_GRAY_BLACK, fb);
            mine_glyph(fb, r, true);
        } else if (c & MINES_CELL_COUNT) {
            number_glyph(fb, r, c & MINES_CELL_COUNT);
        }
    } else if (lost && (c & MINES_CELL_MINE) && !(c & MINES_CELL_FLAG)) {
        mine_glyph(fb, r, false);
    } else if (lost && (c & MINES_CELL_FLAG) && !(c & MINES_CELL_MINE)) {
        flag_glyph(fb, r, false);
        cross_glyph(fb, r);
    } else {
        ui_fill_round_rect(fb, inner, r.width / 8, UI_GRAY_BLACK);
        if (c & MINES_CELL_FLAG) flag_glyph(fb, r, true);
    }
}

static void draw_board(uint8_t *fb) {
    const EpdRect b = board_rect();
    const int px = cell_px();
    ui_fill_rect_fast(b, UI_GRAY_WHITE, fb);
    for (int i = 0; i < s_game.cols * s_game.rows; i++) draw_cell(fb, i);
    for (int k = 1; k < s_game.cols; k++) ui_fill_rect_fast((EpdRect){b.x + k * px, b.y, 1, b.height}, UI_GRAY_BLACK, fb);
    for (int k = 1; k < s_game.rows; k++) ui_fill_rect_fast((EpdRect){b.x, b.y + k * px, b.width, 1}, UI_GRAY_BLACK, fb);
    ui_fill_rect_fast((EpdRect){b.x - 3, b.y - 3, b.width + 6, 3}, UI_GRAY_BLACK, fb);
    ui_fill_rect_fast((EpdRect){b.x - 3, b.y + b.height, b.width + 6, 3}, UI_GRAY_BLACK, fb);
    ui_fill_rect_fast((EpdRect){b.x - 3, b.y, 3, b.height}, UI_GRAY_BLACK, fb);
    ui_fill_rect_fast((EpdRect){b.x + b.width, b.y, 3, b.height}, UI_GRAY_BLACK, fb);
}

static void draw_tools(uint8_t *fb) {
    for (int t = 0; t < TOOL_COUNT; t++) {
        const bool dark = (t == TOOL_OPEN && !s_flag_mode) || (t == TOOL_FLAG && s_flag_mode);
        const EpdRect r = tool_rect(t);
        game_shell_outline(fb, r, 18, 2, dark);
        ui_text_box(fb, (EpdRect){r.x + 6, r.y, r.width - 12, r.height}, 26, k_tool_labels[t], EPD_DRAW_ALIGN_CENTER, dark);
    }
}

static void draw_result(uint8_t *fb) {
    char time[32], line[96];
    game_clock_text(time, sizeof(time), s_game.elapsed_s);
    snprintf(line, sizeof(line), "Mức %s · %s%s", k_level_names[s_game.level], time,
             s_game.state == MINES_WON && s_new_record ? " · Kỷ lục mới" : "");
    game_shell_result_panel(fb, k_result, s_game.state == MINES_WON ? "Thắng rồi!" : "Trúng mìn!", line);
}

static void render_game(uint8_t *fb) {
    char time[32], right[64];
    game_clock_text(time, sizeof(time), s_game.elapsed_s);
    snprintf(right, sizeof(right), "Mìn %d · %s", mines_flags_left(&s_game), time);
    game_shell_header(fb, "Dò mìn", right);
    draw_board(fb);
    if (mines_finished(&s_game)) draw_result(fb);
    else draw_tools(fb);
    ui_nav_draw(fb, UI_NAV_TAB_APPS);
}

static void render(app_ctx_t *ctx, uint8_t *fb) {
    (void)ctx;
    if (s_view == VIEW_GAME && s_has_game) render_game(fb);
    else render_menu(fb);
}

/* ---- 操作 / Actions ---- */
static app_redraw_t board_changed(app_ctx_t *ctx) {
    render(ctx, ctx->fb);
    return game_refresh_next_is_page(&s_refresh) ? APP_REDRAW_PAGE : APP_REDRAW_AREA;
}

static void after_move(void) {
    if (mines_finished(&s_game)) {
        save_game();
        if (s_game.state == MINES_WON) {
            s_new_record = game_stats_on_win(&s_stats, s_game.level, s_game.elapsed_s);
            game_shell_stats_save(MINES_STATS_KEY, &s_stats);
        }
        return;
    }
    if (++s_unsaved_moves >= GAME_SAVE_EVERY_MOVES) save_game();
}

static app_redraw_t act(app_ctx_t *ctx, int cell, bool flag) {
    tick_elapsed(ctx->now_ms);
    const bool was_ready = s_game.state == MINES_READY;
    const bool changed = flag && !(s_game.cell[cell] & MINES_CELL_OPEN) ? mines_toggle_flag(&s_game, cell)
                                                                         : mines_open(&s_game, cell, esp_random());
    if (!changed) return APP_REDRAW_NONE;
    if (was_ready && s_game.state != MINES_READY) {
        // 布雷即开局：计入战绩，从此刻计时。/ Placing mines starts the game for records and timing.
        game_stats_on_start(&s_stats, s_game.level);
        game_shell_stats_save(MINES_STATS_KEY, &s_stats);
        s_clock.last_input_ms = ctx->now_ms;
    }
    after_move();
    return mines_finished(&s_game) ? APP_REDRAW_PAGE : board_changed(ctx);
}

static app_redraw_t start_game(app_ctx_t *ctx, mines_level_t level) {
    if (!mines_game_new(&s_game, level)) return APP_REDRAW_NONE;
    s_has_game = true;
    s_flag_mode = false;
    s_new_record = false;
    game_refresh_reset(&s_refresh);
    game_clock_start(&s_clock, ctx->now_ms);
    s_view = VIEW_GAME;
    save_game();
    return APP_REDRAW_PAGE;
}

static app_redraw_t open_menu(app_ctx_t *ctx) {
    tick_elapsed(ctx->now_ms);
    if (s_has_game) save_game();
    if (mines_finished(&s_game)) s_has_game = false;
    s_view = VIEW_MENU;
    return APP_REDRAW_PAGE;
}

static app_redraw_t game_tap(app_ctx_t *ctx, int x, int y, bool long_press) {
    if (mines_finished(&s_game)) {
        if (long_press) return APP_REDRAW_NONE;
        return ui_rect_hit(k_result, (uint16_t)x, (uint16_t)y) ? open_menu(ctx) : APP_REDRAW_NONE;
    }
    const int cell = cell_at(x, y);
    if (cell >= 0) return act(ctx, cell, s_flag_mode != long_press);
    if (long_press) return APP_REDRAW_NONE;
    for (int t = 0; t < TOOL_COUNT; t++) {
        if (!ui_rect_hit(tool_rect(t), (uint16_t)x, (uint16_t)y)) continue;
        tick_elapsed(ctx->now_ms);
        if (t == TOOL_MENU) return open_menu(ctx);
        const bool flag = t == TOOL_FLAG;
        if (s_flag_mode == flag) return APP_REDRAW_NONE;
        s_flag_mode = flag;
        return board_changed(ctx);
    }
    return APP_REDRAW_NONE;
}

static app_redraw_t back(app_ctx_t *ctx) {
    if (s_view == VIEW_GAME) return open_menu(ctx);
    ctx->request_app = &app_apps;
    return APP_REDRAW_NONE;
}

static app_redraw_t mines_gesture(app_ctx_t *ctx, const ui_gesture_event_t *ev) {
    const bool long_press = ev->type == UI_GESTURE_LONG_PRESS;
    if (ev->type != UI_GESTURE_TAP && !long_press) return APP_REDRAW_NONE;
    const int x = ev->x0, y = ev->y0;
    if (s_view == VIEW_GAME) {
        const int cell = cell_at(x, y);
        if (cell >= 0 || long_press) return game_tap(ctx, x, y, long_press);
    } else if (long_press) {
        return APP_REDRAW_NONE;
    }
    const int tab = ui_nav_hit(ev->x0, ev->y0);
    if (tab >= 0) { ui_nav_request(ctx, tab); return APP_REDRAW_NONE; }
    if (ui_rect_hit(game_shell_back, ev->x0, ev->y0)) return back(ctx);
    if (s_view == VIEW_GAME) return game_tap(ctx, x, y, false);
    if (s_has_game && ui_rect_hit(game_shell_resume_rect(), ev->x0, ev->y0)) {
        s_view = VIEW_GAME;
        game_refresh_reset(&s_refresh);
        s_clock.last_input_ms = ctx->now_ms;
        return APP_REDRAW_PAGE;
    }
    for (int level = 0; level < MINES_LEVELS; level++)
        if (ui_rect_hit(game_shell_level_rect(level), ev->x0, ev->y0)) return start_game(ctx, (mines_level_t)level);
    return APP_REDRAW_NONE;
}

static app_redraw_t mines_key(app_ctx_t *ctx, int key) {
    if (key == UI_KEY_2) { game_refresh_reset(&s_refresh); return APP_REDRAW_FULL; }
    if (key == UI_KEY_3) {
        // 右键切换翻开/插旗模式。/ The right key toggles open/flag mode.
        if (s_view != VIEW_GAME || mines_finished(&s_game)) return APP_REDRAW_NONE;
        tick_elapsed(ctx->now_ms);
        s_flag_mode = !s_flag_mode;
        return board_changed(ctx);
    }
    return back(ctx);
}

static EpdRect area_hint(app_ctx_t *ctx) { (void)ctx; return k_content; }

static void mines_enter(app_ctx_t *ctx) {
    load_game();
    game_shell_stats_load(MINES_STATS_KEY, &s_stats);
    s_view = VIEW_MENU;
    s_flag_mode = false;
    s_new_record = false;
    game_refresh_reset(&s_refresh);
    s_unsaved_moves = 0;
    s_clock.last_input_ms = ctx->now_ms;
}

static void mines_exit(app_ctx_t *ctx) {
    tick_elapsed(ctx->now_ms);
    if (s_has_game && s_view == VIEW_GAME) save_game();
}

const app_desc_t app_minesweeper = {
    .title = "Dò mìn", .detail = "Trò chơi tìm mìn", .owns_keys = true, .persistent_navigation = true,
    .on_enter = mines_enter, .on_exit = mines_exit, .on_before_lock = mines_exit,
    .render = render, .on_gesture = mines_gesture, .on_key = mines_key, .area_hint = area_hint,
};
