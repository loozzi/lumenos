/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：Dò mìn（扫雷）纯逻辑：首次点开时布雷并保证首格及其周围无雷、空白区展开、插旗、按数字快开与胜负判定。
 * 不画屏、不读写存储。
 * English: Pure Minesweeper logic: mines are placed on the first open, keeping that cell and its neighbours clear;
 * flood opening, flags, chording on numbers and win/loss. No drawing or storage.
 *
 * 冻结：展开用固定大小的显式栈，不得改成递归（应用任务栈有限）。
 * Frozen: flood opening uses a fixed explicit stack; never make it recursive (limited task stack).
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define MINES_MAX_COLS 14
#define MINES_MAX_ROWS 16
#define MINES_MAX_CELLS (MINES_MAX_COLS * MINES_MAX_ROWS)
/// 存档格式版本；结构变化时递增，旧档按无存档处理。/ Save format; bump on layout change, older saves are ignored.
#define MINES_SAVE_VERSION 1

#define MINES_CELL_MINE 0x80  ///< 有雷 / Mine
#define MINES_CELL_OPEN 0x40  ///< 已翻开 / Opened
#define MINES_CELL_FLAG 0x20  ///< 插旗 / Flagged
#define MINES_CELL_COUNT 0x0f ///< 周围雷数 / Adjacent mines

typedef enum {
    MINES_EASY,   ///< 易 / Easy
    MINES_MEDIUM, ///< 中 / Medium
    MINES_HARD,   ///< 难 / Hard
    MINES_LEVELS,
} mines_level_t;

typedef enum {
    MINES_READY,   ///< 未布雷 / Mines not placed yet
    MINES_PLAYING, ///< 进行中 / In progress
    MINES_WON,     ///< 胜 / Won
    MINES_LOST,    ///< 踩雷 / Hit a mine
} mines_state_t;

typedef struct {
    uint8_t cols, rows, mines;
} mines_level_info_t;

typedef struct {
    uint8_t version;
    uint8_t level;
    uint8_t cols;
    uint8_t rows;
    uint8_t mines;
    uint8_t state;     ///< mines_state_t
    int16_t exploded;  ///< 踩中的格，-1 为无 / Cell that exploded, -1 = none
    uint16_t opened;   ///< 已翻开的非雷格数 / Opened safe cells
    uint16_t flags;    ///< 旗数 / Flags placed
    uint32_t elapsed_s;
    uint32_t moves;
    uint8_t cell[MINES_MAX_CELLS];
} mines_game_t;

bool mines_level_info(mines_level_t level, mines_level_info_t *info);
bool mines_game_new(mines_game_t *game, mines_level_t level);
/// 翻开一格；首次翻开用 seed 布雷。点已翻开的数字且周围旗数相等时翻开其余邻格。返回是否改变。
/// Open a cell; the first open places mines from seed. Tapping an opened number whose flag count matches opens the
/// remaining neighbours. Returns whether anything changed.
bool mines_open(mines_game_t *game, int cell, uint32_t seed);
/// 未翻开的格切换旗子。/ Toggle a flag on an unopened cell.
bool mines_toggle_flag(mines_game_t *game, int cell);
/// 雷数减旗数，可能为负。/ Mines minus flags; may be negative.
int mines_flags_left(const mines_game_t *game);
bool mines_finished(const mines_game_t *game);
/// 校验存档结构与内容；不合法返回 false。/ Validate a loaded save; false when malformed.
bool mines_game_valid(const mines_game_t *game);
