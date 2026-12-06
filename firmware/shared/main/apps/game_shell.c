/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：小游戏页共用外壳的实现，见 game_shell.h。布局沿用 Sudoku 1.6.8 的位置。
 * English: Shared mini-game shell implementation; see game_shell.h. Layout keeps Sudoku 1.6.8 positions.
 */
#include "game_shell.h"
#include "ui_nav.h"
#include <stdio.h>
#include "nvs.h"

const EpdRect game_shell_back = {26, 82, 64, 64};

/* ---- 绘制 / Drawing ---- */
void game_shell_header(uint8_t *fb, const char *title, const char *right) {
    ui_clear_page(fb);
    ui_nav_status(fb);
    ui_nav_back(fb, 36, 79);
    ui_text_vc(fb, 342, 117, 36, title, EPD_DRAW_ALIGN_CENTER, false);
    if (right && right[0]) ui_text_box(fb, (EpdRect){424, 93, 224, 48}, 22, right, EPD_DRAW_ALIGN_RIGHT, false);
}

void game_shell_outline(uint8_t *fb, EpdRect r, int radius, int width, bool dark) {
    ui_fill_round_rect(fb, r, radius, UI_GRAY_BLACK);
    if (!dark) ui_fill_round_rect(fb, ui_inset_rect(r, width), radius - width, UI_GRAY_WHITE);
}

void game_shell_button(uint8_t *fb, EpdRect r, const char *label, const char *detail, bool dark) {
    game_shell_outline(fb, r, 20, 3, dark);
    if (detail && detail[0]) {
        ui_text_box(fb, (EpdRect){r.x + 28, r.y, r.width - 220, r.height}, 30, label, EPD_DRAW_ALIGN_LEFT, dark);
        ui_text_box(fb, (EpdRect){r.x + r.width - 220, r.y, 192, r.height}, 24, detail, EPD_DRAW_ALIGN_RIGHT, dark);
    } else {
        ui_text_box(fb, (EpdRect){r.x + 12, r.y, r.width - 24, r.height}, 28, label, EPD_DRAW_ALIGN_CENTER, dark);
    }
}

EpdRect game_shell_resume_rect(void) { return (EpdRect){36, 196, 612, 110}; }
EpdRect game_shell_level_rect(int level) { return (EpdRect){36, 400 + level * 116, 612, 100}; }

void game_shell_render_menu(uint8_t *fb, const game_shell_menu_t *menu) {
    game_shell_header(fb, menu->title, NULL);
    if (menu->resume_detail) game_shell_button(fb, game_shell_resume_rect(), "Tiếp tục ván đang chơi", menu->resume_detail, true);
    else ui_text_box(fb, (EpdRect){48, 196, 588, 110}, 26, "Chọn mức độ để bắt đầu ván mới.", EPD_DRAW_ALIGN_LEFT, false);
    ui_text_box(fb, (EpdRect){48, 340, 588, 48}, 28, "Ván mới", EPD_DRAW_ALIGN_LEFT, false);
    const int levels = menu->levels < GAME_LEVELS ? menu->levels : GAME_LEVELS;
    for (int level = 0; level < levels; level++)
        game_shell_button(fb, game_shell_level_rect(level), menu->level_names[level], menu->level_details[level], false);
    if (menu->message && menu->message[0])
        ui_text_box(fb, (EpdRect){48, 760, 588, 48}, 24, menu->message, EPD_DRAW_ALIGN_CENTER, false);
    if (menu->stats) {
        char line[80];
        ui_text_box(fb, (EpdRect){48, 816, 588, 48}, 28, "Kỷ lục", EPD_DRAW_ALIGN_LEFT, false);
        for (int level = 0; level < levels; level++) {
            const EpdRect row = {48, 868 + level * 48, 588, 44};
            ui_text_box(fb, (EpdRect){row.x, row.y, 180, row.height}, 24, menu->level_names[level], EPD_DRAW_ALIGN_LEFT, false);
            game_stats_text(line, sizeof(line), &menu->stats->level[level]);
            ui_text_box(fb, (EpdRect){row.x + 180, row.y, row.width - 180, row.height}, 24, line, EPD_DRAW_ALIGN_RIGHT, false);
        }
    }
    ui_nav_draw(fb, UI_NAV_TAB_APPS);
}

void game_shell_result_panel(uint8_t *fb, EpdRect r, const char *title, const char *line) {
    game_shell_outline(fb, r, 24, 3, true);
    const int inner = r.width - 48;
    ui_text_box(fb, (EpdRect){r.x + 24, r.y + 14, inner, 64}, 40, title, EPD_DRAW_ALIGN_CENTER, true);
    ui_text_box(fb, (EpdRect){r.x + 24, r.y + 82, inner, 44}, 26, line, EPD_DRAW_ALIGN_CENTER, true);
    ui_text_box(fb, (EpdRect){r.x + 24, r.y + r.height - 60, inner, 44}, 24, "Chạm để chọn ván mới", EPD_DRAW_ALIGN_CENTER, true);
}

/* ---- 存储 / Storage ---- */
bool game_shell_save(const char *ns, const char *key, const void *data, size_t size) {
    nvs_handle_t h;
    if (nvs_open(ns, NVS_READWRITE, &h) != ESP_OK) return false;
    esp_err_t err = nvs_set_blob(h, key, data, size);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err == ESP_OK;
}

bool game_shell_load(const char *ns, const char *key, void *data, size_t size) {
    nvs_handle_t h;
    if (nvs_open(ns, NVS_READONLY, &h) != ESP_OK) return false;
    size_t got = size;
    const bool ok = nvs_get_blob(h, key, data, &got) == ESP_OK && got == size;
    nvs_close(h);
    return ok;
}

void game_shell_stats_load(const char *game_id, game_stats_t *stats) {
    if (!game_shell_load(GAME_SHELL_STATS_NAMESPACE, game_id, stats, sizeof(*stats)) || !game_stats_valid(stats))
        game_stats_init(stats);
}

void game_shell_stats_save(const char *game_id, const game_stats_t *stats) {
    game_shell_save(GAME_SHELL_STATS_NAMESPACE, game_id, stats, sizeof(*stats));
}
