/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：Dò mìn 纯逻辑实现，见 minesweeper.h。
 * English: Pure Minesweeper implementation; see minesweeper.h.
 */
#include "minesweeper.h"
#include <string.h>

static const mines_level_info_t k_levels[MINES_LEVELS] = {
    {9, 10, 12},
    {12, 14, 28},
    {14, 16, 44},
};

bool mines_level_info(mines_level_t level, mines_level_info_t *info) {
    if ((unsigned)level >= MINES_LEVELS) return false;
    *info = k_levels[level];
    return true;
}

static int cell_count(const mines_game_t *g) { return g->cols * g->rows; }

// 列出邻格，返回个数。/ List neighbouring cells; returns how many.
static int neighbours(const mines_game_t *g, int cell, int out[8]) {
    const int col = cell % g->cols, row = cell / g->cols;
    int n = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            const int c = col + dx, r = row + dy;
            if (c >= 0 && c < g->cols && r >= 0 && r < g->rows) out[n++] = r * g->cols + c;
        }
    return n;
}

static bool is_neighbour_or_self(const mines_game_t *g, int a, int b) {
    const int dc = a % g->cols - b % g->cols, dr = a / g->cols - b / g->cols;
    return dc >= -1 && dc <= 1 && dr >= -1 && dr <= 1;
}

static uint32_t next_random(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *state = x;
}

static void place_mines(mines_game_t *g, int safe, uint32_t seed) {
    uint16_t pool[MINES_MAX_CELLS];
    int n = 0;
    for (int i = 0; i < cell_count(g); i++)
        if (!is_neighbour_or_self(g, i, safe)) pool[n++] = (uint16_t)i;
    uint32_t rng = seed ? seed : 0x9e3779b9u;
    for (int k = 0; k < g->mines && k < n; k++) {
        const int j = k + (int)(next_random(&rng) % (uint32_t)(n - k));
        const uint16_t t = pool[k];
        pool[k] = pool[j];
        pool[j] = t;
        g->cell[pool[k]] |= MINES_CELL_MINE;
    }
    int around[8];
    for (int i = 0; i < cell_count(g); i++) {
        const int m = neighbours(g, i, around);
        int count = 0;
        for (int k = 0; k < m; k++) count += (g->cell[around[k]] & MINES_CELL_MINE) != 0;
        g->cell[i] = (uint8_t)((g->cell[i] & ~MINES_CELL_COUNT) | count);
    }
    g->state = MINES_PLAYING;
}

bool mines_game_new(mines_game_t *game, mines_level_t level) {
    mines_level_info_t info;
    if (!mines_level_info(level, &info)) return false;
    memset(game, 0, sizeof(*game));
    game->version = MINES_SAVE_VERSION;
    game->level = (uint8_t)level;
    game->cols = info.cols;
    game->rows = info.rows;
    game->mines = info.mines;
    game->state = MINES_READY;
    game->exploded = -1;
    return true;
}

static void finish_win(mines_game_t *g) {
    g->state = MINES_WON;
    g->flags = 0;
    for (int i = 0; i < cell_count(g); i++) {
        if (g->cell[i] & MINES_CELL_MINE) g->cell[i] |= MINES_CELL_FLAG;
        else g->cell[i] &= (uint8_t)~MINES_CELL_FLAG;
        g->flags += (g->cell[i] & MINES_CELL_FLAG) != 0;
    }
}

// 翻开一格（若为 0 则展开）；踩雷返回 false。/ Open one cell, flooding zeros; false when it is a mine.
static bool open_one(mines_game_t *g, int start) {
    uint8_t *c = &g->cell[start];
    if (*c & (MINES_CELL_OPEN | MINES_CELL_FLAG)) return true;
    if (*c & MINES_CELL_MINE) {
        *c |= MINES_CELL_OPEN;
        g->exploded = (int16_t)start;
        g->state = MINES_LOST;
        return false;
    }
    uint16_t stack[MINES_MAX_CELLS];
    int top = 0, around[8];
    *c |= MINES_CELL_OPEN;
    g->opened++;
    stack[top++] = (uint16_t)start;
    while (top) {
        const int cell = stack[--top];
        if (g->cell[cell] & MINES_CELL_COUNT) continue;
        const int m = neighbours(g, cell, around);
        for (int k = 0; k < m; k++) {
            uint8_t *n = &g->cell[around[k]];
            if (*n & (MINES_CELL_OPEN | MINES_CELL_FLAG | MINES_CELL_MINE)) continue;
            *n |= MINES_CELL_OPEN;
            g->opened++;
            stack[top++] = (uint16_t)around[k];
        }
    }
    return true;
}

bool mines_open(mines_game_t *game, int cell, uint32_t seed) {
    if (mines_finished(game) || cell < 0 || cell >= cell_count(game)) return false;
    const uint8_t c = game->cell[cell];
    if (c & MINES_CELL_FLAG) return false;
    const uint16_t before = game->opened;
    if (game->state == MINES_READY) place_mines(game, cell, seed);
    if (c & MINES_CELL_OPEN) {
        // 快开：周围旗数等于数字时翻开其余邻格。/ Chord: open the rest when the flag count matches the number.
        int around[8], flags = 0;
        const int m = neighbours(game, cell, around);
        const int number = c & MINES_CELL_COUNT;
        if (!number) return false;
        for (int k = 0; k < m; k++) flags += (game->cell[around[k]] & MINES_CELL_FLAG) != 0;
        if (flags != number) return false;
        for (int k = 0; k < m && game->state == MINES_PLAYING; k++) open_one(game, around[k]);
        if (game->state == MINES_PLAYING && game->opened == before) return false;
    } else {
        open_one(game, cell);
    }
    game->moves++;
    if (game->state == MINES_PLAYING && game->opened == cell_count(game) - game->mines) finish_win(game);
    return true;
}

bool mines_toggle_flag(mines_game_t *game, int cell) {
    if (mines_finished(game) || cell < 0 || cell >= cell_count(game)) return false;
    uint8_t *c = &game->cell[cell];
    if (*c & MINES_CELL_OPEN) return false;
    *c ^= MINES_CELL_FLAG;
    if (*c & MINES_CELL_FLAG) game->flags++;
    else game->flags--;
    game->moves++;
    return true;
}

int mines_flags_left(const mines_game_t *game) { return (int)game->mines - (int)game->flags; }

bool mines_finished(const mines_game_t *game) { return game->state == MINES_WON || game->state == MINES_LOST; }

bool mines_game_valid(const mines_game_t *game) {
    mines_level_info_t info;
    if (game->version != MINES_SAVE_VERSION || !mines_level_info((mines_level_t)game->level, &info)) return false;
    if (game->cols != info.cols || game->rows != info.rows || game->mines != info.mines) return false;
    if (game->state > MINES_LOST) return false;
    const int total = cell_count(game);
    int mines = 0, opened = 0, flags = 0, open_mines = 0, around[8];
    for (int i = 0; i < MINES_MAX_CELLS; i++) {
        const uint8_t c = game->cell[i];
        if (i >= total) { if (c) return false; continue; }
        if (c & 0x10) return false;
        if ((c & MINES_CELL_OPEN) && (c & MINES_CELL_FLAG)) return false;
        mines += (c & MINES_CELL_MINE) != 0;
        flags += (c & MINES_CELL_FLAG) != 0;
        if (c & MINES_CELL_OPEN) {
            if (c & MINES_CELL_MINE) open_mines++;
            else opened++;
        }
        const int m = neighbours(game, i, around);
        int count = 0;
        for (int k = 0; k < m; k++) count += (game->cell[around[k]] & MINES_CELL_MINE) != 0;
        if (game->state != MINES_READY && (c & MINES_CELL_COUNT) != count) return false;
    }
    if (opened != game->opened || flags != game->flags) return false;
    if (game->state == MINES_READY)
        return !mines && !opened && !open_mines && game->exploded == -1;
    if (mines != game->mines) return false;
    if (game->state == MINES_LOST)
        return open_mines == 1 && game->exploded >= 0 && game->exploded < total &&
               (game->cell[game->exploded] & (MINES_CELL_MINE | MINES_CELL_OPEN)) == (MINES_CELL_MINE | MINES_CELL_OPEN);
    if (open_mines || game->exploded != -1) return false;
    if (game->state == MINES_WON) return opened == total - mines;
    return opened < total - mines;
}
