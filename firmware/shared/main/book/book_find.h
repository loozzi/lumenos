/* SPDX-License-Identifier: Apache-2.0
 * 中文：书内文字查找的纯函数部分：查询规范化、整章扫描、上下文摘录；不读文件、不分配内存。
 * English: Pure in-book text search: query normalisation, chapter scanning and context snippets;
 * no file access and no allocation.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// 查询最多 64 个规范化字符。/ Queries hold at most 64 normalised characters.
#define BOOK_FIND_QUERY_MAX 64

typedef struct {
    uint32_t cp[BOOK_FIND_QUERY_MAX]; ///< 规范化后的码点 / Normalised code points
    size_t n;                         ///< 码点数 / Code point count
    bool exact;                       ///< 区分越南语声调与符号，仍不分大小写 / Match Vietnamese marks; case still ignored
} book_find_pattern_t;

/// 规范化查询：去首尾空白，连续空白算一个空格；不分大小写；非 exact 时去掉越南语声调与符号。
/// Normalise a query: trim, collapse whitespace, ignore case, and strip Vietnamese marks unless exact.
bool book_find_prepare(const char *query, bool exact, book_find_pattern_t *pattern);
/// 每个匹配回调一次（不重叠）；回调返回 false 时停止。返回匹配数。
/// Call back once per non-overlapping match; a false return stops the scan. Returns the match count.
typedef bool (*book_find_hit_fn)(size_t offset, size_t length, void *user);
size_t book_find_scan(const char *text, size_t length, const book_find_pattern_t *pattern,
                      book_find_hit_fn hit, void *user);
/// 摘录匹配前后各 radius 个字符，空白合并，截断处加“…”；mark_start/mark_end 为匹配在摘录中的字节区间。
/// Copy radius characters around a match with collapsed whitespace and “…” at cuts; mark_* bound the match.
void book_find_snippet(const char *text, size_t length, size_t offset, size_t match_length,
                       size_t radius, char *out, size_t cap, size_t *mark_start, size_t *mark_end);
