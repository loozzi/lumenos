#!/usr/bin/env python3
"""Verify Music's PCM byte packing, USB transfer boundaries, port power and teardown order."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "components/metalio_music/music_usb.c").read_text()
start = source.index("esp_err_t music_usb_flush(void)")
end = source.index("static bool port_settled(void)", start)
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
# Port power and teardown: the charger register file and host library are simulated.
port_stubs = r'''
#include <assert.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef int esp_err_t;
enum { ESP_OK, ESP_FAIL, ESP_ERR_TIMEOUT, ESP_ERR_INVALID_STATE, ESP_ERR_NOT_ALLOWED };
#define ESP_LOGE(tag, ...) log_text(__VA_ARGS__)
#define RTC_NOINIT_ATTR
#define pdMS_TO_TICKS(x) (x)
#define configMAX_PRIORITIES 25
static void log_text(const char *format, ...) { (void)format; }
typedef void *uac2_stream_handle_t;
typedef struct { unsigned sample_rate; } uac2_stream_params_t;
typedef struct { void *ctx; uint8_t *data; unsigned frames; } uac2_buffer_t;
static uint8_t regs[256], before[256];
static bool gauge_ok, host_connected, port_on, stuck;
static int16_t current;
static unsigned now_ms, freed_at;
static int port_offs;
static void vTaskDelay(unsigned ms);
static bool usb_serial_jtag_is_connected(void) { return host_connected; }
static int64_t esp_timer_get_time(void) { return (int64_t)now_ms * 1000; }
static int metalio_read(uint8_t dev, uint8_t reg, uint8_t *out, size_t n) {
    if (dev == 0x55) {
        if (!gauge_ok) return ESP_FAIL;
        out[0] = (uint8_t)current; out[1] = (uint8_t)((uint16_t)current >> 8);
        return ESP_OK;
    }
    assert(dev == 0x6b && n == 1);
    *out = regs[reg];
    return ESP_OK;
}
static int metalio_write8(uint8_t dev, uint8_t reg, uint8_t value) {
    assert(dev == 0x6b);
    regs[reg] = value;
    if (reg == 0x18) regs[0x1e] = value & 0x40 ? 7 : 0;
    return ESP_OK;
}
static int metalio_usb_route_serial(bool on) { (void)on; return ESP_OK; }
static int uac2_stream_close(void *stream);
static int usb_host_lib_set_root_port_power(bool on);
static int uac2_host_uninstall(void) { return stuck ? ESP_FAIL : ESP_OK; }
static void usb_host_lib_unblock(void);
static int usb_host_uninstall(void) { return ESP_OK; }
static const char *esp_err_to_name(int err) { (void)err; return ""; }
'''
port_test = r'''
static void vTaskDelay(unsigned ms) {
    now_ms += ms;
    if (freed_at && now_ms >= freed_at) { atomic_store(&s_port_recovering, false); freed_at = 0; }
}
static int uac2_stream_close(void *stream) {
    (void)stream;
    if (atomic_load(&s_port_recovering) && !stuck) freed_at = now_ms + 120;
    return ESP_OK;
}
static int usb_host_lib_set_root_port_power(bool on) {
    assert(on || !atomic_load(&s_port_recovering));  // The host library aborts here.
    if (!on) ++port_offs;
    port_on = on;
    return ESP_OK;
}
static void usb_host_lib_unblock(void) { atomic_store(&s_lib_done, true); }
static void reset(void) {
    for (unsigned i = 0; i < 256; ++i) regs[i] = 0xa5;
    regs[0x38] = 2; regs[0x1e] = 0; regs[0x1f] = 0x80; regs[0x18] = 0x05;
    for (unsigned i = 0; i < 256; ++i) before[i] = regs[i];
    gauge_ok = true; current = -80; host_connected = stuck = false;
}
static void opened(void) {
    reset();
    assert(boost_on() == ESP_OK);
    port_on = s_host = s_uac = s_routed = true;
    s_stream = &regs;
    atomic_store(&s_lib_done, false);
    port_offs = 0;
}
static void restored(void) {
    for (unsigned i = 0x0a; i <= 0x18; ++i) assert(regs[i] == before[i]);
}
int main(void) {
    reset();
    assert(boost_on() == ESP_OK);
    // 1 A is code 50: low nibble in LO[7:4], high nibble in HI[3:0]; other bits stay.
    assert(((regs[0x0a] >> 4) | ((regs[0x0b] & 0x0f) << 4)) == 50);
    assert((regs[0x0a] & 0x0f) == 5 && (regs[0x0b] & 0xf0) == 0xa0);
    assert((regs[0x18] & 0x40) && !(regs[0x16] & 0x20));
    boost_off();
    restored();

    reset(); gauge_ok = false;
    assert(boost_on() == ESP_OK);
    boost_off();
    reset(); current = 300;
    assert(boost_on() == ESP_ERR_NOT_ALLOWED);
    restored();
    reset(); regs[0x1e] = 1;
    assert(boost_on() == ESP_ERR_NOT_ALLOWED);
    reset(); host_connected = true;
    assert(boost_on() == ESP_ERR_NOT_ALLOWED);

    opened();
    music_usb_close();
    assert(port_offs == 1 && !s_host && !s_uac && !s_stream);
    restored();

    // Unplugged while playing: the port goes off only after the device was freed.
    opened();
    atomic_store(&s_port_recovering, true);
    music_usb_close();
    assert(port_offs == 1 && !s_host);
    restored();

    // Never freed: leave the port on, still remove VBUS, and finish on a later close.
    opened();
    stuck = true;
    atomic_store(&s_port_recovering, true);
    music_usb_close();
    assert(port_offs == 0 && port_on && s_host && s_uac);
    restored();
    stuck = false;
    atomic_store(&s_port_recovering, false);
    music_usb_close();
    assert(port_offs == 1 && !s_host);
}
'''
setup = source[source.index("enum {\n    CHARGER"):source.index("void music_usb_recover(void)")]
power = source[source.index("static bool charger_idle(void)"):source.index("static void usb_events(")]
teardown = source[source.index("static bool port_settled(void)"):]

with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    (work / "test.c").write_text(stubs + source[start:end] + test)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined",
                    str(work / "test.c"), "-o", str(work / "test")], check=True)
    subprocess.run([str(work / "test")], check=True)
    (work / "port.c").write_text(port_stubs + setup + power + teardown + port_test)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-Wno-unused-variable",
                    "-fsanitize=undefined", str(work / "port.c"), "-o", str(work / "port")], check=True)
    subprocess.run([str(work / "port")], check=True)
print("Music USB: 16/24/32-bit PCM packing, partial blocks, final flush, disconnect,\n"
      "           1 A boost registers, port-in-use refusal and unplug teardown order pass")
