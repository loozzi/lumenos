/* SPDX-License-Identifier: Apache-2.0
 * 中文：Telex 越南语组字，纯函数；只处理一个单词的按键序列，不碰键盘或缓冲区。
 * English: Pure Vietnamese Telex composition for one word's key sequence; owns no keyboard or buffer.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>

/// 一个单词最多保留的按键数。/ Maximum keys kept for one word.
#define UI_TELEX_RAW_MAX 24

/// 可参与 Telex 组字的按键（ASCII 字母）。/ Keys that take part in Telex composition (ASCII letters).
bool ui_telex_key(char c);
/// 把按键序列组成预组合 UTF-8（新式声调位置：hoà、khoẻ、thuý）；容量不足返回 0。
/// Compose raw keys into precomposed UTF-8 using modern tone placement; return 0 on overflow.
size_t ui_telex_compose(const char *raw, char *out, size_t cap);
/// 把已组好的单词拆回按键序列（声调键放最后）；含非越南字母或多个声调返回 0。
/// Decompose a composed word back to keys (tone key last); return 0 on non-Vietnamese letters or several tones.
size_t ui_telex_decompose(const char *word, size_t len, char *raw, size_t cap);
/// 光标前最后一个越南语单词的起点（字节），最多回看 UI_TELEX_RAW_MAX 个字母。
/// Byte start of the Vietnamese word before the cursor, looking back at most UI_TELEX_RAW_MAX letters.
size_t ui_telex_word_start(const char *text, size_t cursor);
