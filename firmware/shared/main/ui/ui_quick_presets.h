/* SPDX-License-Identifier: Apache-2.0
 * 中文：快捷层三档灯光预设；值域与滑杆相同（亮度值、色温位置均为 0..240）。
 * English: Three Quick Settings light presets; values share the slider domain (0..240 brightness value and warmth position).
 */
#pragma once
#include <stdlib.h>

typedef struct { const char *name; unsigned brightness, warmth; } ui_quick_preset_t;

static const ui_quick_preset_t k_ui_quick_presets[] = {
    {"Ấm dịu", 48, 200},
    {"Ban ngày", 120, 60},
    {"Sáng nhất", 240, 120},
};
#define UI_QUICK_PRESET_COUNT (sizeof(k_ui_quick_presets) / sizeof(k_ui_quick_presets[0]))

/// 当前值接近某档时取下一档，否则从第一档开始。/ Advance from a matching preset, otherwise start at the first.
static inline const ui_quick_preset_t *ui_quick_preset_next(unsigned brightness, unsigned warmth) {
    for (unsigned i = 0; i < UI_QUICK_PRESET_COUNT; ++i) {
        const ui_quick_preset_t *p = &k_ui_quick_presets[i];
        if (abs((int)brightness - (int)p->brightness) <= 4 && abs((int)warmth - (int)p->warmth) <= 4)
            return &k_ui_quick_presets[(i + 1) % UI_QUICK_PRESET_COUNT];
    }
    return &k_ui_quick_presets[0];
}
