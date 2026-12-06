/* SPDX-License-Identifier: Apache-2.0 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "book_xpointer.h"
#include "esp_err.h"
/* File-local conversion; independent ZIP handles and no shared font engine calls. */
esp_err_t book_sync_export(
    const char* path, uint16_t chapter, uint32_t text_offset, char* pointer, size_t cap,
    double* ratio, bool* precise);
esp_err_t book_sync_import(
    const char* path, const char* pointer, double ratio, uint16_t* chapter, uint32_t* text_offset,
    bool* exact);
/// TXT 按 KOSync 百分比估计章与章内偏移（原文件字节比例）；目录为空返回 false。
/// Estimate a TXT chapter and in-chapter offset from a KOSync percentage by source-byte ratio; false for an empty index.
bool book_sync_txt_position(const uint32_t *chapter_offsets, size_t count, uint32_t total, uint32_t bom,
                            double ratio, uint16_t *chapter, uint32_t *text_offset);
