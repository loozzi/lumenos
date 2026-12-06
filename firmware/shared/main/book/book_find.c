/* SPDX-License-Identifier: Apache-2.0
 * 中文：书内查找。不分大小写；默认去掉越南语声调（đ 当 d），NFD 组合符号忽略。
 * English: In-book search. Case-insensitive; by default Vietnamese marks are stripped (đ as d) and
 * NFD combining marks are ignored.
 */
#include "book_find.h"
#include <string.h>

static uint32_t decode(const char *text, size_t length, size_t *pos) {
    const unsigned char *s = (const unsigned char *)text;
    size_t i = *pos;
    unsigned char c = s[i];
    unsigned more = c >= 0xf0 && c <= 0xf4 ? 3 : c >= 0xe0 && c <= 0xef ? 2 : c >= 0xc2 && c <= 0xdf ? 1 : 0;
    *pos = i + 1;
    if (!more) return c;
    uint32_t cp = c & (0x3f >> more);
    for (unsigned k = 1; k <= more; ++k) {
        if (i + k >= length || (s[i + k] & 0xc0) != 0x80) return c;
        cp = (cp << 6) | (s[i + k] & 0x3f);
    }
    *pos = i + more + 1;
    return cp;
}

static bool space(uint32_t cp) {
    return cp == ' ' || cp == '\t' || cp == '\n' || cp == '\r' || cp == '\f' || cp == '\v' ||
        cp == 0xa0 || cp == 0x3000 || (cp >= 0x2000 && cp <= 0x200a) || cp == 0x202f;
}

static uint32_t lower(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    if (cp >= 0xc0 && cp <= 0xde && cp != 0xd7) return cp + 32;
    if (cp >= 0x1ea0 && cp <= 0x1ef9) return cp | 1;
    switch (cp) {
    case 0x102: case 0x110: case 0x128: case 0x168: case 0x1a0: return cp + 1;
    case 0x1af: return 0x1b0;
    default: return cp;
    }
}

static uint32_t strip(uint32_t cp) {
    if (cp < 0x80) return cp;
    if (cp >= 0x300 && cp <= 0x36f) return 0;
    if ((cp >= 0xe0 && cp <= 0xe5) || cp == 0x103) return 'a';
    if (cp == 0x111 || cp == 0xf0) return 'd';
    if (cp >= 0xe8 && cp <= 0xeb) return 'e';
    if ((cp >= 0xec && cp <= 0xef) || cp == 0x129) return 'i';
    if ((cp >= 0xf2 && cp <= 0xf6) || cp == 0x1a1) return 'o';
    if ((cp >= 0xf9 && cp <= 0xfc) || cp == 0x169 || cp == 0x1b0) return 'u';
    if (cp == 0xfd || cp == 0xff) return 'y';
    if (cp >= 0x1ea0 && cp <= 0x1eb7) return 'a';
    if (cp >= 0x1eb8 && cp <= 0x1ec7) return 'e';
    if (cp >= 0x1ec8 && cp <= 0x1ecb) return 'i';
    if (cp >= 0x1ecc && cp <= 0x1ee3) return 'o';
    if (cp >= 0x1ee4 && cp <= 0x1ef1) return 'u';
    if (cp >= 0x1ef2 && cp <= 0x1ef9) return 'y';
    return cp;
}

// 0 表示跳过（组合符号）；空白统一为空格。/ 0 means skip (a combining mark); whitespace becomes a space.
static uint32_t fold(uint32_t cp, bool exact) {
    if (space(cp)) return ' ';
    cp = lower(cp);
    return exact ? cp : strip(cp);
}

bool book_find_prepare(const char *query, bool exact, book_find_pattern_t *pattern) {
    if (!pattern) return false;
    memset(pattern, 0, sizeof(*pattern));
    pattern->exact = exact;
    if (!query) return false;
    size_t length = strlen(query);
    for (size_t i = 0; i < length;) {
        uint32_t f = fold(decode(query, length, &i), exact);
        if (!f) continue;
        if (f == ' ' && (!pattern->n || pattern->cp[pattern->n - 1] == ' ')) continue;
        if (pattern->n == BOOK_FIND_QUERY_MAX) return false;
        pattern->cp[pattern->n++] = f;
    }
    while (pattern->n && pattern->cp[pattern->n - 1] == ' ') --pattern->n;
    return pattern->n > 0;
}

size_t book_find_scan(const char *text, size_t length, const book_find_pattern_t *pattern,
                      book_find_hit_fn hit, void *user) {
    if (!text || !pattern || !pattern->n) return 0;
    size_t count = 0;
    for (size_t i = 0; i < length;) {
        size_t start = i;
        uint32_t f = fold(decode(text, length, &i), pattern->exact);
        if (f != pattern->cp[0]) continue;
        size_t j = i, k = 1;
        bool previous_space = f == ' ';
        while (k < pattern->n && j < length) {
            size_t next = j;
            uint32_t g = fold(decode(text, length, &next), pattern->exact);
            if (!g || (g == ' ' && previous_space)) { j = next; continue; }
            if (g != pattern->cp[k]) break;
            previous_space = g == ' ';
            ++k; j = next;
        }
        if (k < pattern->n) continue;
        // 把紧跟的组合符号算进匹配。/ Include trailing combining marks in the match.
        while (j < length) {
            size_t next = j;
            uint32_t cp = decode(text, length, &next);
            if (cp < 0x300 || cp > 0x36f) break;
            j = next;
        }
        ++count;
        if (hit && !hit(start, j - start, user)) break;
        i = j;
    }
    return count;
}

static size_t back_chars(const char *text, size_t pos, size_t chars) {
    while (pos && chars) {
        --pos;
        while (pos && ((unsigned char)text[pos] & 0xc0) == 0x80) --pos;
        --chars;
    }
    return pos;
}

static size_t forward_chars(const char *text, size_t length, size_t pos, size_t chars) {
    while (pos < length && chars) {
        ++pos;
        while (pos < length && ((unsigned char)text[pos] & 0xc0) == 0x80) ++pos;
        --chars;
    }
    return pos;
}

// 追加一段并合并空白；空间不足时在字符边界截断。/ Append with collapsed whitespace, cutting on a character boundary.
static bool append(char *out, size_t cap, size_t *used, const char *text, size_t from, size_t to, bool *was_space) {
    for (size_t i = from; i < to;) {
        size_t next = i;
        uint32_t cp = decode(text, to, &next);
        const char *piece = text + i;
        size_t n = next - i;
        if (space(cp)) {
            if (*was_space) { i = next; continue; }
            piece = " "; n = 1;
            *was_space = true;
        } else {
            *was_space = false;
        }
        if (*used + n + 1 > cap) return false;
        memcpy(out + *used, piece, n);
        *used += n;
        i = next;
    }
    return true;
}

void book_find_snippet(const char *text, size_t length, size_t offset, size_t match_length,
                       size_t radius, char *out, size_t cap, size_t *mark_start, size_t *mark_end) {
    if (mark_start) *mark_start = 0;
    if (mark_end) *mark_end = 0;
    if (!out || !cap) return;
    out[0] = 0;
    if (!text || offset > length) return;
    if (offset + match_length > length) match_length = length - offset;
    size_t from = back_chars(text, offset, radius), to = forward_chars(text, length, offset + match_length, radius);
    size_t used = 0;
    bool was_space = true, ok = true;
    if (from > 0 && used + 4 <= cap) { memcpy(out, "…", 3); used = 3; }
    ok = append(out, cap, &used, text, from, offset, &was_space);
    size_t m0 = used;
    if (ok) ok = append(out, cap, &used, text, offset, offset + match_length, &was_space);
    size_t m1 = used;
    if (ok) ok = append(out, cap, &used, text, offset + match_length, to, &was_space);
    while (used && out[used - 1] == ' ') --used;
    if ((to < length || !ok) && used + 4 <= cap) { memcpy(out + used, "…", 3); used += 3; }
    out[used] = 0;
    if (mark_start) *mark_start = m0;
    if (mark_end) *mark_end = m1 < used ? m1 : used;
}
