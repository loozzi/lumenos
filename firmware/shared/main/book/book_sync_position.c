/* SPDX-License-Identifier: Apache-2.0 */
#include "book_sync_position.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "book_epub.h"
#include "html_text.h"
#include "book_source_internal.h"
static bool epub_path(const char* path) {
    const char* dot = path ? strrchr(path, '.') : NULL;
    return dot && !strcasecmp(dot, ".epub");
}
static uint32_t chapter_end(book_epub_t* b, size_t i) {
    return i + 1 < book_epub_chapter_count(b) ? book_epub_chapter_byte_offset(b, i + 1)
                                              : book_epub_total_bytes(b);
}
esp_err_t book_sync_export(
    const char* path, uint16_t chapter, uint32_t offset, char* pointer, size_t cap, double* ratio,
    bool* precise) {
    if (!pointer || !cap || !ratio || !epub_path(path)) return ESP_ERR_NOT_SUPPORTED;
    pointer[0] = 0;
    if (precise) *precise = false;
    book_epub_t* book = NULL;
    char* html = NULL;
    size_t len = 0;
    html_text_t text = { 0 };
    esp_err_t err = book_epub_open(path, &book);
    if (err != ESP_OK) return err;
    err = book_epub_chapter_markup(book, chapter, &html, &len);
    if (err == ESP_OK) {
        html_source_map_t map = { .source_target = SIZE_MAX, .text_target = offset };
        err = html_to_blocks_mapped(html, len, &map, &text);
        if (err == ESP_OK) {
            uint32_t start = book_epub_chapter_byte_offset(book, chapter),
                     end = chapter_end(book, chapter), total = book_epub_total_bytes(book);
            size_t source = map.text_found ? map.source_result : 0;
            *ratio = total ? (double)(start + source) / (double)total : 0;
            if (!map.text_found) {
                *ratio = total ? (double)(start + (uint64_t)(end - start) *
                                                      (offset < text.len ? offset : text.len) /
                                                      (text.len ? text.len : 1)) /
                                     (double)total
                               : 0;
                err = ESP_ERR_NOT_FOUND;
            } else {
                err = book_xpointer_export_checked(
                    html, len, chapter, source, pointer, cap,
                    !book_epub_sync_style_safe(book, chapter, html, len));
                if (err == ESP_OK) {
                    if (precise) *precise = true;
                } else if (err == ESP_ERR_NOT_SUPPORTED)
                    err = book_xpointer_export_element(html, len, chapter, source, pointer, cap);
            }
        }
    }
    html_text_free(&text);
    free(html);
    book_epub_close(book);
    return err;
}
bool book_sync_txt_position(const uint32_t *chapter_offsets, size_t count, uint32_t total, uint32_t bom,
                            double ratio, uint16_t *chapter, uint32_t *text_offset) {
    if (!chapter_offsets || !count || !chapter || !text_offset || !isfinite(ratio) || ratio < 0 || ratio > 1) return false;
    if (count > UINT16_MAX + 1u) count = UINT16_MAX + 1u;
    uint32_t target = (uint32_t)(ratio * (double)total);
    size_t lo = 0, hi = count;
    while (hi - lo > 1) {
        size_t mid = lo + (hi - lo) / 2;
        if (chapter_offsets[mid] <= target) lo = mid; else hi = mid;
    }
    uint32_t start = chapter_offsets[lo] ? chapter_offsets[lo] : bom;
    uint32_t end = lo + 1 < count ? chapter_offsets[lo + 1] : total;
    if (target < start) target = start;
    // 留在本章内：最后一个字节之前。/ Stay inside the chapter, before its last byte.
    if (end > start && target >= end) target = end - 1;
    *chapter = (uint16_t)lo;
    *text_offset = target - start;
    return true;
}

// TXT 只有百分比可用：独立打开文件读目录，不碰当前书源。
// TXT can use only the percentage: open the file independently for its index without touching the current source.
static esp_err_t txt_import(const char *path, double ratio, uint16_t *chapter, uint32_t *offset) {
    book_txt_t txt;
    memset(&txt, 0, sizeof(txt));
    esp_err_t err = book_txt_open(&txt, path);
    uint32_t *offsets = NULL;
    if (err == ESP_OK && txt.count) offsets = malloc(sizeof(uint32_t) * txt.count);
    if (err == ESP_OK && txt.count && !offsets) err = ESP_ERR_NO_MEM;
    if (err == ESP_OK) {
        for (size_t i = 0; i < txt.count; ++i) offsets[i] = txt.entries[i].offset;
        if (!book_sync_txt_position(offsets, txt.count, txt.total, txt.bom, ratio, chapter, offset)) err = ESP_ERR_NOT_FOUND;
    }
    free(offsets);
    if (txt.file) fclose(txt.file);
    free(txt.entries);
    return err;
}

esp_err_t book_sync_import(
    const char* path, const char* pointer, double ratio, uint16_t* chapter, uint32_t* offset,
    bool* exact) {
    if (!chapter || !offset || !exact || !path || !isfinite(ratio) || ratio < 0 || ratio > 1)
        return ESP_ERR_INVALID_ARG;
    if (!epub_path(path)) {
        *exact = false;
        return txt_import(path, ratio, chapter, offset);
    }
    *exact = false;
    book_epub_t* book = NULL;
    char* html = NULL;
    size_t len = 0;
    html_text_t text = { 0 };
    esp_err_t err = book_epub_open(path, &book);
    if (err != ESP_OK) return err;
    uint16_t selected = 0;
    bool has_chapter = book_xpointer_chapter(pointer, &selected);
    size_t count = book_epub_chapter_count(book);
    if (!has_chapter || selected >= count) {
        uint32_t target = (uint32_t)(ratio * book_epub_total_bytes(book));
        size_t lo = 0, hi = count;
        while (lo + 1 < hi) {
            size_t mid = lo + (hi - lo) / 2;
            if (book_epub_chapter_byte_offset(book, mid) <= target)
                lo = mid;
            else
                hi = mid;
        }
        selected = (uint16_t)lo;
    }
    err = book_epub_chapter_markup(book, selected, &html, &len);
    if (err == ESP_OK) {
        size_t source = SIZE_MAX;
        bool resolved = has_chapter && selected < count &&
                        book_xpointer_import_checked(
                            html, len, selected, pointer, &source,
                            !book_epub_sync_style_safe(book, selected, html, len)) == ESP_OK;
        html_source_map_t map = { .source_target = resolved ? source : SIZE_MAX,
                                  .text_target = SIZE_MAX };
        err = html_to_blocks_mapped(html, len, &map, &text);
        if (err == ESP_OK) {
            *chapter = selected;
            if (resolved && map.source_found) {
                *offset = (uint32_t)map.text_result;
                *exact = true;
            } else {
                uint32_t start = book_epub_chapter_byte_offset(book, selected),
                         end = chapter_end(book, selected);
                double target = ratio * book_epub_total_bytes(book),
                       part = end > start ? (target - start) / (end - start) : 0;
                if (part < 0) part = 0;
                if (part > 1) part = 1;
                size_t at = (size_t)(part * text.len);
                if (at >= text.len && text.len) at = text.len - 1;
                while (at && at < text.len && (((unsigned char)text.utf8[at] & 0xc0) == 0x80)) --at;
                *offset = (uint32_t)at;
            }
        }
    }
    html_text_free(&text);
    free(html);
    book_epub_close(book);
    return err;
}
