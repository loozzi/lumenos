/* SPDX-License-Identifier: Apache-2.0 */
#define DR_FLAC_NO_OGG
#define DR_FLAC_NO_WCHAR
#define DR_FLAC_IMPLEMENTATION
#include "dr_flac.h"

#define DR_WAV_NO_WCHAR
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#include <strings.h>

#include "music_decode.h"
_Static_assert(sizeof(int) == 4, "The decoders use 32-bit int samples");

struct music_decoder {
    drflac *flac;
    drwav wav;
    drmp3 *mp3;
    unsigned channels;
    unsigned rate;
    uint64_t length;
};

music_decoder_t *music_decoder_open(const char *path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return NULL;
    music_decoder_t *d = calloc(1, sizeof(*d));
    if (!d) return NULL;

    if (strcasecmp(ext, ".flac") == 0) {
        d->flac = drflac_open_file(path, NULL);
        if (!d->flac) goto fail;
        d->rate = d->flac->sampleRate;
        d->channels = d->flac->channels;
        d->length = d->flac->totalPCMFrameCount;
    } else if (strcasecmp(ext, ".wav") == 0) {
        if (!drwav_init_file(&d->wav, path, NULL)) goto fail;
        if (d->wav.translatedFormatTag != DR_WAVE_FORMAT_PCM ||
            (d->wav.bitsPerSample != 8 && d->wav.bitsPerSample != 16 &&
             d->wav.bitsPerSample != 24 && d->wav.bitsPerSample != 32)) {
            drwav_uninit(&d->wav);
            goto fail;
        }
        d->rate = d->wav.sampleRate;
        d->channels = d->wav.channels;
        d->length = d->wav.totalPCMFrameCount;
    } else if (strcasecmp(ext, ".mp3") == 0) {
        d->mp3 = malloc(sizeof(*d->mp3));
        if (!d->mp3 || !drmp3_init_file(d->mp3, path, NULL)) {
            free(d->mp3);
            goto fail;
        }
        d->rate = d->mp3->sampleRate;
        d->channels = d->mp3->channels;
        if (d->mp3->totalPCMFrameCount != DRMP3_UINT64_MAX) d->length = drmp3_get_pcm_frame_count(d->mp3);
    } else {
        goto fail;
    }
    if (d->rate >= 8000 && d->rate <= 192000 && (d->channels == 1 || d->channels == 2)) return d;
    music_decoder_close(d);
    return NULL;

fail:
    free(d);
    return NULL;
}

unsigned music_decoder_rate(const music_decoder_t *d) { return d->rate; }
uint64_t music_decoder_length(const music_decoder_t *d) { return d->length; }

size_t music_decoder_read(music_decoder_t *d, int *stereo, size_t frames) {
    size_t count;
    if (d->flac) {
        count = drflac_read_pcm_frames_s32(d->flac, frames, stereo);
    } else if (d->mp3) {
        int16_t pcm[2 * 256];
        if (frames > 256) frames = 256;
        count = drmp3_read_pcm_frames_s16(d->mp3, frames, pcm);
        for (size_t i = 0; i < count * d->channels; ++i) stereo[i] = pcm[i] * 65536;
    } else {
        count = drwav_read_pcm_frames_s32(&d->wav, frames, stereo);
    }
    if (d->channels == 1) {
        for (size_t i = count; i > 0; --i) {
            const int32_t sample = stereo[i - 1];
            stereo[(i - 1) * 2] = sample;
            stereo[(i - 1) * 2 + 1] = sample;
        }
    }
    return count;
}

void music_decoder_close(music_decoder_t *d) {
    if (!d) return;
    if (d->flac) drflac_close(d->flac);
    else if (d->mp3) {
        drmp3_uninit(d->mp3);
        free(d->mp3);
    } else drwav_uninit(&d->wav);
    free(d);
}
