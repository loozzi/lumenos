/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：小游戏共用纯逻辑的实现，见 game_kit.h。
 * English: Implementation of the shared mini-game helpers; see game_kit.h.
 */
#include "game_kit.h"
#include <stdio.h>
#include <string.h>

void game_clock_start(game_clock_t *clock, int64_t now_ms) {
    clock->last_input_ms = now_ms;
    clock->carry_ms = 0;
}

void game_clock_tick(game_clock_t *clock, int64_t now_ms, bool running, uint32_t *elapsed_s) {
    if (running && clock->last_input_ms) {
        int64_t delta = now_ms - clock->last_input_ms;
        if (delta > GAME_MAX_IDLE_MS) delta = GAME_MAX_IDLE_MS;
        if (delta > 0) clock->carry_ms += delta;
        *elapsed_s += (uint32_t)(clock->carry_ms / 1000);
        clock->carry_ms %= 1000;
    }
    clock->last_input_ms = now_ms;
}

void game_refresh_reset(game_refresh_t *refresh) { refresh->fast_updates = 0; }

bool game_refresh_next_is_page(game_refresh_t *refresh) {
    if (++refresh->fast_updates < GAME_FAST_UPDATES_BEFORE_PAGE) return false;
    refresh->fast_updates = 0;
    return true;
}

void game_elapsed_text(char *out, size_t cap, uint32_t seconds) {
    if (seconds >= 3600) snprintf(out, cap, "%u giờ %u phút", (unsigned)(seconds / 3600), (unsigned)(seconds / 60 % 60));
    else snprintf(out, cap, "%u phút", (unsigned)(seconds / 60));
}

void game_clock_text(char *out, size_t cap, uint32_t seconds) {
    if (seconds >= 3600)
        snprintf(out, cap, "%u:%02u:%02u", (unsigned)(seconds / 3600), (unsigned)(seconds / 60 % 60), (unsigned)(seconds % 60));
    else snprintf(out, cap, "%u:%02u", (unsigned)(seconds / 60), (unsigned)(seconds % 60));
}

void game_stats_init(game_stats_t *stats) {
    memset(stats, 0, sizeof(*stats));
    stats->version = GAME_STATS_VERSION;
}

bool game_stats_valid(const game_stats_t *stats) {
    if (stats->version != GAME_STATS_VERSION) return false;
    for (int i = 0; i < GAME_LEVELS; i++) {
        const game_level_stats_t *l = &stats->level[i];
        if (l->won > l->started || (!l->won && l->best_s)) return false;
    }
    return true;
}

void game_stats_on_start(game_stats_t *stats, int level) {
    if (level < 0 || level >= GAME_LEVELS) return;
    if (stats->level[level].started < UINT32_MAX) stats->level[level].started++;
}

bool game_stats_on_win(game_stats_t *stats, int level, uint32_t elapsed_s) {
    if (level < 0 || level >= GAME_LEVELS) return false;
    game_level_stats_t *l = &stats->level[level];
    // 旧档或异常顺序下胜局不得多于开局。/ Keep wins no greater than starts even for odd sequences.
    if (l->won >= l->started) l->started = l->won + 1;
    const bool best = !l->won || elapsed_s < l->best_s;
    l->won++;
    if (best) l->best_s = elapsed_s;
    return best;
}

void game_stats_text(char *out, size_t cap, const game_level_stats_t *level) {
    if (!level->started) { snprintf(out, cap, "Chưa chơi"); return; }
    if (!level->won) { snprintf(out, cap, "Thắng 0/%u", (unsigned)level->started); return; }
    char best[24];
    game_clock_text(best, sizeof(best), level->best_s);
    snprintf(out, cap, "Thắng %u/%u · nhanh nhất %s", (unsigned)level->won, (unsigned)level->started, best);
}
