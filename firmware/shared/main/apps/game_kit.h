/* SPDX-License-Identifier: Apache-2.0 */
/*
 * 中文：小游戏共用的纯逻辑：只算操作间活跃时间的计时器、快刷计数、时间文字与各难度战绩。不画屏、不读写存储。
 * English: Pure helpers shared by mini games: an input-gap play clock, fast-refresh counter, time text and
 * per-level records. No drawing or storage.
 *
 * 冻结：计时只累计两次操作之间的时间且每段最多 5 分钟；快刷 16 次后整页刷新一次。
 * Frozen: the clock only counts gaps between inputs, capped at 5 minutes each; every 16 fast updates refresh the page.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// 快刷累计次数到此整页刷新一次。/ Page-refresh after this many fast updates.
#define GAME_FAST_UPDATES_BEFORE_PAGE 16
/// 每走这么多步存档一次。/ Save after this many moves.
#define GAME_SAVE_EVERY_MOVES 10
/// 两次操作间最多计入的毫秒数。/ Most milliseconds counted between two inputs.
#define GAME_MAX_IDLE_MS 300000
/// 每个游戏最多的难度数。/ Most difficulty levels per game.
#define GAME_LEVELS 3
/// 战绩存档版本。/ Records save format.
#define GAME_STATS_VERSION 1

typedef struct {
    int64_t last_input_ms; ///< 上次操作时刻，0 表示未开始 / Last input time, 0 = not started
    int64_t carry_ms;      ///< 不足一秒的余数 / Sub-second remainder
} game_clock_t;

typedef struct {
    int fast_updates; ///< 上次整页刷新后的快刷次数 / Fast updates since the last page refresh
} game_refresh_t;

typedef struct {
    uint32_t started; ///< 开局数 / Games started
    uint32_t won;     ///< 胜局数 / Games won
    uint32_t best_s;  ///< 最快胜局秒数，won 为 0 时无效 / Fastest win in seconds, unused while won is 0
} game_level_stats_t;

typedef struct {
    uint8_t version;
    uint8_t reserved[3];
    game_level_stats_t level[GAME_LEVELS];
} game_stats_t;

/// 从 now_ms 开始计时，清掉余数。/ Start timing at now_ms and clear the remainder.
void game_clock_start(game_clock_t *clock, int64_t now_ms);
/// running 时把上次操作到 now_ms 的时间（最多 5 分钟）加进 elapsed_s；总是记下 now_ms。
/// While running, add the time since the last input (at most 5 minutes) to elapsed_s; always records now_ms.
void game_clock_tick(game_clock_t *clock, int64_t now_ms, bool running, uint32_t *elapsed_s);

void game_refresh_reset(game_refresh_t *refresh);
/// 记一次画面变化；需要整页刷新时返回 true 并清零。/ Count one change; true (and reset) when a page refresh is due.
bool game_refresh_next_is_page(game_refresh_t *refresh);

/// “N phút” 或 “H giờ M phút”。/ "N phút" or "H giờ M phút".
void game_elapsed_text(char *out, size_t cap, uint32_t seconds);
/// “M:SS” 或 “H:MM:SS”。/ "M:SS" or "H:MM:SS".
void game_clock_text(char *out, size_t cap, uint32_t seconds);

/// 清空为当前版本的空战绩。/ Reset to empty records of the current version.
void game_stats_init(game_stats_t *stats);
bool game_stats_valid(const game_stats_t *stats);
void game_stats_on_start(game_stats_t *stats, int level);
/// 记一局胜利；创下最快纪录时返回 true。/ Record a win; true when it sets a new best time.
bool game_stats_on_win(game_stats_t *stats, int level, uint32_t elapsed_s);
/// 菜单里的一行战绩文字。/ One line of record text for the menu.
void game_stats_text(char *out, size_t cap, const game_level_stats_t *level);
