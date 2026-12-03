/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：Sudoku 纯逻辑实现。迭代回溯 + 最少候选优先；生成时先随机填满，再按随机顺序挖空并保证唯一解。
 * English: Pure Sudoku logic. Iterative backtracking with fewest-candidates-first; generation fills a random
 * grid, then removes cells in random order while keeping a unique solution.
 */
#include "sudoku.h"
#include <string.h>

#define ALL_DIGITS 0x3feu
// 计数一次的节点上限，防止极端题面卡住主循环。/ Node budget per count so a pathological board cannot stall the loop.
#define SOLVE_BUDGET 200000u

typedef struct { uint8_t cell; uint16_t left; } frame_t;
typedef struct {
    uint8_t g[SUDOKU_CELLS];
    uint16_t row[9], col[9], box[9];
    frame_t stack[SUDOKU_CELLS];
    int depth;
    uint32_t rng;
} solver_t;

static inline int box_of(int cell) { return (cell / 27) * 3 + (cell % 9) / 3; }

static uint32_t next_random(uint32_t *state) {
    uint32_t x = *state ? *state : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *state = x;
}

static int popcount16(uint16_t v) {
    int n = 0;
    for (; v; v &= v - 1) n++;
    return n;
}

static void place(solver_t *s, int cell, int digit) {
    const uint16_t bit = (uint16_t)(1u << digit);
    s->g[cell] = (uint8_t)digit;
    s->row[cell / 9] |= bit; s->col[cell % 9] |= bit; s->box[box_of(cell)] |= bit;
}

static void unplace(solver_t *s, int cell) {
    const uint16_t bit = (uint16_t)~(1u << s->g[cell]);
    s->row[cell / 9] &= bit; s->col[cell % 9] &= bit; s->box[box_of(cell)] &= bit;
    s->g[cell] = 0;
}

static bool load(solver_t *s, const uint8_t grid[SUDOKU_CELLS]) {
    memset(s, 0, sizeof(*s));
    for (int i = 0; i < SUDOKU_CELLS; i++) {
        const int d = grid[i];
        if (!d) continue;
        if (d > 9) return false;
        const uint16_t bit = (uint16_t)(1u << d);
        if ((s->row[i / 9] | s->col[i % 9] | s->box[box_of(i)]) & bit) return false;
        place(s, i, d);
    }
    return true;
}

// 返回候选最少的空格；-1 已填满，-2 有空格无候选。/ Fewest-candidates empty cell; -1 full, -2 dead end.
static int pick(const solver_t *s, uint16_t *candidates) {
    int best = -1, best_n = 10;
    for (int i = 0; i < SUDOKU_CELLS; i++) {
        if (s->g[i]) continue;
        const uint16_t c = (uint16_t)(ALL_DIGITS & ~(s->row[i / 9] | s->col[i % 9] | s->box[box_of(i)]));
        const int n = popcount16(c);
        if (n < best_n) { best = i; best_n = n; *candidates = c; if (!n) return -2; if (n == 1) break; }
    }
    return best;
}

static int take_digit(uint16_t *left, uint32_t *rng) {
    int skip = rng ? (int)(next_random(rng) % (uint32_t)popcount16(*left)) : 0;
    for (int d = 1; d <= 9; d++) {
        if (!(*left & (1u << d))) continue;
        if (skip--) continue;
        *left &= (uint16_t)~(1u << d);
        return d;
    }
    return 0;
}

// 迭代回溯，数到 limit 个解即停，盘面保留最后一个解；超预算返回 -1。
// Iterative backtracking that stops at limit solutions, leaving the last one on the board; -1 past the budget.
static int run(solver_t *s, int limit, bool randomize) {
    int count = 0;
    uint32_t nodes = 0;
    s->depth = 0;
    for (;;) {
        uint16_t candidates = 0;
        const int cell = pick(s, &candidates);
        if (cell == -1) {
            if (++count >= limit) return count;
        } else if (cell >= 0) {
            s->stack[s->depth++] = (frame_t){(uint8_t)cell, candidates};
        }
        for (;;) {
            if (!s->depth) return count;
            frame_t *f = &s->stack[s->depth - 1];
            if (s->g[f->cell]) unplace(s, f->cell);
            if (!f->left) { s->depth--; continue; }
            if (++nodes > SOLVE_BUDGET) return -1;
            place(s, f->cell, take_digit(&f->left, randomize ? &s->rng : NULL));
            break;
        }
    }
}

int sudoku_level_clues(sudoku_level_t level) {
    return level == SUDOKU_EASY ? 40 : level == SUDOKU_MEDIUM ? 32 : 25;
}

int sudoku_count_solutions(const uint8_t grid[SUDOKU_CELLS], int limit) {
    static solver_t s;
    if (!load(&s, grid)) return 0;
    return run(&s, limit < 1 ? 1 : limit, false);
}

bool sudoku_generate(sudoku_level_t level, uint32_t seed, uint8_t puzzle[SUDOKU_CELLS], uint8_t solution[SUDOKU_CELLS]) {
    static solver_t s;
    if (level >= SUDOKU_LEVELS) return false;
    memset(&s, 0, sizeof(s));
    s.rng = seed ? seed : 1;
    if (run(&s, 1, true) != 1) return false;
    memcpy(solution, s.g, SUDOKU_CELLS);
    memcpy(puzzle, s.g, SUDOKU_CELLS);
    uint32_t rng = s.rng;
    uint8_t order[SUDOKU_CELLS];
    for (int i = 0; i < SUDOKU_CELLS; i++) order[i] = (uint8_t)i;
    for (int i = SUDOKU_CELLS - 1; i > 0; i--) {
        const int j = (int)(next_random(&rng) % (uint32_t)(i + 1));
        const uint8_t t = order[i]; order[i] = order[j]; order[j] = t;
    }
    int clues = SUDOKU_CELLS;
    const int target = sudoku_level_clues(level);
    for (int i = 0; i < SUDOKU_CELLS && clues > target; i++) {
        const int cell = order[i];
        const uint8_t keep = puzzle[cell];
        puzzle[cell] = 0;
        if (sudoku_count_solutions(puzzle, 2) == 1) clues--;
        else puzzle[cell] = keep;
    }
    return true;
}

bool sudoku_game_new(sudoku_game_t *game, sudoku_level_t level, uint32_t seed) {
    sudoku_game_t fresh = {.version = SUDOKU_SAVE_VERSION, .level = (uint8_t)level};
    if (!sudoku_generate(level, seed, fresh.given, fresh.solution)) return false;
    memcpy(fresh.value, fresh.given, SUDOKU_CELLS);
    *game = fresh;
    return true;
}

static void push_undo(sudoku_game_t *game, int cell) {
    if (game->undo_count == SUDOKU_UNDO) {
        memmove(game->undo, game->undo + 1, sizeof(game->undo[0]) * (SUDOKU_UNDO - 1));
        game->undo_count--;
    }
    game->undo[game->undo_count++] = (sudoku_undo_t){(uint8_t)cell, game->value[cell], game->notes[cell]};
}

static bool editable(const sudoku_game_t *game, int cell) {
    return game && !game->won && cell >= 0 && cell < SUDOKU_CELLS && !game->given[cell];
}

bool sudoku_game_set(sudoku_game_t *game, int cell, int digit) {
    if (!editable(game, cell) || digit < 0 || digit > 9) return false;
    if (game->value[cell] == digit && (digit || !game->notes[cell])) return false;
    push_undo(game, cell);
    game->value[cell] = (uint8_t)digit;
    game->notes[cell] = 0;
    game->moves++;
    if (sudoku_complete(game)) game->won = 1;
    return true;
}

bool sudoku_game_toggle_note(sudoku_game_t *game, int cell, int digit) {
    if (!editable(game, cell) || digit < 1 || digit > 9 || game->value[cell]) return false;
    push_undo(game, cell);
    game->notes[cell] ^= (uint16_t)(1u << digit);
    game->moves++;
    return true;
}

bool sudoku_game_undo(sudoku_game_t *game) {
    if (!game || game->won || !game->undo_count) return false;
    const sudoku_undo_t u = game->undo[--game->undo_count];
    if (u.cell >= SUDOKU_CELLS || game->given[u.cell]) return false;
    game->value[u.cell] = u.value;
    game->notes[u.cell] = u.notes;
    return true;
}

bool sudoku_conflict(const sudoku_game_t *game, int cell) {
    const int d = game->value[cell];
    if (!d) return false;
    const int r = cell / 9, c = cell % 9, b = box_of(cell);
    for (int i = 0; i < SUDOKU_CELLS; i++) {
        if (i == cell || game->value[i] != d) continue;
        if (i / 9 == r || i % 9 == c || box_of(i) == b) return true;
    }
    return false;
}

bool sudoku_complete(const sudoku_game_t *game) {
    for (int i = 0; i < SUDOKU_CELLS; i++)
        if (!game->value[i] || sudoku_conflict(game, i)) return false;
    return true;
}

int sudoku_digit_count(const sudoku_game_t *game, int digit) {
    int n = 0;
    for (int i = 0; i < SUDOKU_CELLS; i++) n += game->value[i] == digit;
    return n;
}

bool sudoku_game_valid(const sudoku_game_t *game) {
    if (!game || game->version != SUDOKU_SAVE_VERSION || game->level >= SUDOKU_LEVELS ||
        game->undo_count > SUDOKU_UNDO || game->won > 1) return false;
    for (int i = 0; i < SUDOKU_CELLS; i++) {
        if (game->given[i] > 9 || game->value[i] > 9 || game->solution[i] < 1 || game->solution[i] > 9) return false;
        if (game->given[i] && (game->given[i] != game->value[i] || game->given[i] != game->solution[i])) return false;
        if (game->notes[i] & ~ALL_DIGITS) return false;
    }
    for (int i = 0; i < game->undo_count; i++)
        if (game->undo[i].cell >= SUDOKU_CELLS || game->undo[i].value > 9) return false;
    return true;
}
