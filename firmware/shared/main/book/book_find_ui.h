/* SPDX-License-Identifier: Apache-2.0
 * 中文：书内查找整页（竖屏）。逐章在 UI tick 中扫描，可停止；结果留到换书为止。
 * English: Full-page in-book search (portrait). Scans one chapter per UI tick, can be stopped;
 * results stay until another book opens.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "app.h"
#include "ui_gesture.h"

/// 打开查找页；prefill 非空时直接开始查找，否则显示输入框与上次结果。
/// Open the search page; a non-empty prefill starts searching, otherwise show the field and last results.
void book_find_open(const char *prefill);
bool book_find_active(void);
/// 关闭页面，停止扫描，保留结果。/ Close the page and stop scanning, keeping results.
void book_find_close(void);
/// 换书：清空结果与查询。/ New book: clear results and query.
void book_find_reset(void);
/// 正在扫描，主循环需要连续 tick。/ Scanning; the loop must keep ticking.
bool book_find_busy(void);
/// 纯绘制整页。/ Paint the whole page only.
void book_find_draw(uint8_t *fb);
/// 事件：返回刷新方式；AREA 时 area/fast 给出区域与是否用快速刷新。
/// Events return the redraw; for AREA, area/fast give the region and whether to use a fast update.
app_redraw_t book_find_gesture(app_ctx_t *ctx, const ui_gesture_event_t *ev, EpdRect *area, bool *fast);
app_redraw_t book_find_key(int key);
/// 音量键翻结果页。/ Volume keys page through results.
app_redraw_t book_find_volume(int direction);
app_redraw_t book_find_tick(app_ctx_t *ctx, EpdRect *area, bool *fast);
/// 结果被点中：取走章、正文偏移与匹配字节数（length 可为 NULL）。
/// A result was chosen: take its chapter, text offset and match bytes (length may be NULL).
bool book_find_take_jump(uint32_t *chapter, size_t *offset, size_t *length);
