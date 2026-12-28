#!/usr/bin/env python3
"""Verify Music's PCM byte packing and USB transfer boundaries."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "components/metalio_music/music_usb.c").read_text()
start = source.index("esp_err_t music_usb_flush(void)")
end = source.index("void music_usb_close(void)", start)
stubs = r'''
#include <assert.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
typedef int esp_err_t;
typedef struct { void *ctx; uint8_t *data; unsigned frames; } uac2_buffer_t;
static void *s_stream;
static struct { unsigned subslot_size, bit_resolution; } s_params;
static atomic_bool s_disconnected;
static uac2_buffer_t s_tx_buffer;
static unsigned s_tx_used, commits, committed_frames;
static uint8_t bytes[24];
#define ESP_OK 0
#define ESP_ERR_NOT_FOUND 1
#define ESP_ERR_TIMEOUT 2
#define pdMS_TO_TICKS(x) (x)
static int uac2_stream_tx_acquire(void *stream, uac2_buffer_t *buf, unsigned timeout) {
    (void)stream;
    (void)timeout;
    *buf = (uac2_buffer_t){bytes, bytes, 3};
    return ESP_OK;
}
static int uac2_stream_tx_commit(void *stream, const uac2_buffer_t *buf, unsigned frames) {
    (void)stream;
    assert(buf->ctx && frames <= buf->frames);
    ++commits;
    committed_frames = frames;
    return ESP_OK;
}
'''
test = r'''
int main(void) {
    const int32_t pcm[] = {0x12345678, -1};
    const uint8_t expected[][8] = {
        {0x34,0x12,0xff,0xff},
        {0x56,0x34,0x12,0xff,0xff,0xff},
        {0x00,0x56,0x34,0x12,0x00,0xff,0xff,0xff},
        {0x78,0x56,0x34,0x12,0xff,0xff,0xff,0xff},
    };
    const unsigned slots[] = {2,3,4,4}, bits[] = {16,24,24,32};
    for (unsigned i = 0; i < 4; ++i) {
        s_params.subslot_size = slots[i];
        s_params.bit_resolution = bits[i];
        commits = committed_frames = 0;
        for (unsigned frame = 0; frame < 3; ++frame) {
            assert(music_usb_write(pcm, 1) == ESP_OK);
            assert(!memcmp(bytes + frame * 2 * slots[i], expected[i], 2 * slots[i]));
            assert(commits == (frame == 2));
        }
        assert(committed_frames == 3);
        assert(music_usb_write(pcm, 1) == ESP_OK && commits == 1);
        assert(music_usb_flush() == ESP_OK && commits == 2 && committed_frames == 1);
        assert(music_usb_flush() == ESP_OK && commits == 2);
    }
    atomic_store(&s_disconnected, true);
    assert(music_usb_write(pcm, 1) == ESP_ERR_NOT_FOUND);
}
'''
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    (work / "test.c").write_text(stubs + source[start:end] + test)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined",
                    str(work / "test.c"), "-o", str(work / "test")], check=True)
    subprocess.run([str(work / "test")], check=True)
print("Music USB: 16/24/32-bit PCM packing, partial blocks, final flush and disconnect pass")
