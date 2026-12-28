/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define MUSIC_SPEAKER_RATE 16000

esp_err_t music_speaker_open(const atomic_bool *cancel);
esp_err_t music_speaker_write(const int32_t *stereo, size_t frames);
void music_speaker_close(void);

void music_usb_recover(void);
bool music_usb_connected(void);
esp_err_t music_usb_open(unsigned source_rate, unsigned *rate, const atomic_bool *cancel);
esp_err_t music_usb_write(const int32_t *stereo, size_t frames);
esp_err_t music_usb_flush(void);
void music_usb_close(void);
