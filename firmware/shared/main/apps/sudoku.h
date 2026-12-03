/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：Sudoku 纯逻辑：生成唯一解题目、计数解、落子/笔记/撤销与冲突判断。不画屏、不读写存储。
 * English: Pure Sudoku logic: unique-solution generation, solution counting, moves/notes/undo and
 * conflict checks. No drawing or storage.
 *
 * 冻结：求解器迭代实现并有节点上限，不得改成无界递归（应用任务栈有限）。
 * Frozen: the solver stays iterative with a node budget; never make it unbounded recursion (limited task stack).
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SUDOKU_CELLS 81
#define SUDOKU_UNDO 64
/// 存档格式版本；结构变化时递增，旧档按无存档处理。/ Save format; bump on layout change, older saves are ignored.
#define SUDOKU_SAVE_VERSION 1

typedef enum {
    SUDOKU_EASY,    ///< 易 / Easy
    SUDOKU_MEDIUM,  ///< 中 / Medium
    SUDOKU_HARD,    ///< 难 / Hard
    SUDOKU_LEVELS,
} sudoku_level_t;

typedef struct {
    uint8_t cell;   ///< 格子 / Cell
    uint8_t value;  ///< 之前的数字 / Previous digit
    uint16_t notes; ///< 之前的笔记位 / Previous note bits
} sudoku_undo_t;

typedef struct {
    uint8_t version;
    uint8_t level;
    uint8_t won;
    uint8_t undo_count;
    uint32_t elapsed_s;
    uint32_t moves;
    uint8_t given[SUDOKU_CELLS];     ///< 题面，0 为空 / Puzzle, 0 = empty
    uint8_t solution[SUDOKU_CELLS];
    uint8_t value[SUDOKU_CELLS];     ///< 当前盘面（含题面）/ Current board including givens
    uint16_t notes[SUDOKU_CELLS];    ///< 第 d 位表示笔记 d / Bit d marks note d
    sudoku_undo_t undo[SUDOKU_UNDO];
} sudoku_game_t;

/// 各难度目标题面数字个数。/ Target clue count per level.
int sudoku_level_clues(sudoku_level_t level);
/// 计数解，最多数到 limit；超出节点预算返回 -1。/ Count solutions up to limit; -1 when the node budget runs out.
int sudoku_count_solutions(const uint8_t grid[SUDOKU_CELLS], int limit);
/// 生成唯一解题目与答案；seed 决定结果。/ Generate a unique-solution puzzle and its answer, determined by seed.
bool sudoku_generate(sudoku_level_t level, uint32_t seed, uint8_t puzzle[SUDOKU_CELLS], uint8_t solution[SUDOKU_CELLS]);

bool sudoku_game_new(sudoku_game_t *game, sudoku_level_t level, uint32_t seed);
/// 题面格不可改；digit 为 0 清空。返回是否改变。/ Givens are fixed; digit 0 clears. Returns whether anything changed.
bool sudoku_game_set(sudoku_game_t *game, int cell, int digit);
/// 空格切换笔记。/ Toggle a note on an empty cell.
bool sudoku_game_toggle_note(sudoku_game_t *game, int cell, int digit);
bool sudoku_game_undo(sudoku_game_t *game);
/// 该格数字与同行/列/宫重复。/ The cell's digit repeats in its row, column or box.
bool sudoku_conflict(const sudoku_game_t *game, int cell);
/// 盘面已填满且无冲突。/ Board is full with no conflicts.
bool sudoku_complete(const sudoku_game_t *game);
/// 某数字已在盘面出现的次数。/ How many times a digit is on the board.
int sudoku_digit_count(const sudoku_game_t *game, int digit);
/// 校验存档结构与内容；不合法返回 false。/ Validate a loaded save; false when malformed.
bool sudoku_game_valid(const sudoku_game_t *game);
