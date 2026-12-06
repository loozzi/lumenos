/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：小游戏页共用外壳：页头、按钮、难度菜单（继续/新局/战绩）、结果面板，以及 NVS 存档与战绩读写。
 * English: Shared mini-game page shell: header, buttons, level menu (resume/new/records), result panel, plus NVS
 * save and records storage.
 *
 * 冻结：绘制函数不分配、不读写存储；存储只在页面的操作/进出/锁屏回调里调用。
 * Frozen: drawing never allocates or touches storage; storage is only called from action, enter/exit or lock callbacks.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "game_kit.h"
#include "ui_kit.h"

/// 所有游戏战绩共用的 NVS 命名空间，键为游戏标识。/ NVS namespace for all game records, keyed by game id.
#define GAME_SHELL_STATS_NAMESPACE "lumen_games"

/// 页头返回键热区。/ Header back-button hit area.
extern const EpdRect game_shell_back;

typedef struct {
    const char *title;               ///< 页标题 / Page title
    const char *resume_detail;       ///< 有存档时的说明，NULL 表示无存档 / Resume detail, NULL when no save
    const char *const *level_names;  ///< 难度名 / Level names
    const char *const *level_details;///< 难度按钮右侧说明 / Right-hand detail per level
    int levels;                      ///< 难度数，至多 GAME_LEVELS / Level count, at most GAME_LEVELS
    const game_stats_t *stats;       ///< 战绩，NULL 不画 / Records, NULL to omit
    const char *message;             ///< 提示，可空 / Optional message
} game_shell_menu_t;

void game_shell_header(uint8_t *fb, const char *title, const char *right);
void game_shell_outline(uint8_t *fb, EpdRect r, int radius, int width, bool dark);
void game_shell_button(uint8_t *fb, EpdRect r, const char *label, const char *detail, bool dark);
EpdRect game_shell_resume_rect(void);
EpdRect game_shell_level_rect(int level);
/// 画难度菜单（含底栏）。/ Draw the level menu, including navigation.
void game_shell_render_menu(uint8_t *fb, const game_shell_menu_t *menu);
/// 结果面板：标题、一行说明与“Chạm để chọn ván mới”。/ Result panel: title, one line and the new-game hint.
void game_shell_result_panel(uint8_t *fb, EpdRect r, const char *title, const char *line);

/// 存整块；成功返回 true。/ Save a blob; true on success.
bool game_shell_save(const char *ns, const char *key, const void *data, size_t size);
/// 读整块，大小必须一致。/ Load a blob whose size must match exactly.
bool game_shell_load(const char *ns, const char *key, void *data, size_t size);
/// 读战绩，无效时给出空战绩。/ Load records, or empty records when missing or invalid.
void game_shell_stats_load(const char *game_id, game_stats_t *stats);
void game_shell_stats_save(const char *game_id, const game_stats_t *stats);
