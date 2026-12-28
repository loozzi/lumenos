/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct music_decoder music_decoder_t;

music_decoder_t *music_decoder_open(const char *path);
unsigned music_decoder_rate(const music_decoder_t *decoder);
uint64_t music_decoder_length(const music_decoder_t *decoder);
size_t music_decoder_read(music_decoder_t *decoder, int *stereo, size_t frames);
void music_decoder_close(music_decoder_t *decoder);
