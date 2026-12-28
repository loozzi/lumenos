#!/usr/bin/env python3
"""Exercise speaker startup without a UART acknowledgement and with delayed I2S clocks."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "components/metalio_music/music_speaker.c").read_text()
stubs = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

typedef int esp_err_t;
enum { ESP_OK, ESP_FAIL, ESP_ERR_TIMEOUT, ESP_ERR_INVALID_STATE };
enum { UART_NUM_1, UART_DATA_8_BITS, UART_PARITY_DISABLE, UART_STOP_BITS_1,
       UART_HW_FLOWCTRL_DISABLE, UART_SCLK_DEFAULT, I2S_NUM_0, I2S_ROLE_SLAVE,
       I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO, I2S_GPIO_UNUSED };
typedef int *i2s_chan_handle_t;
typedef struct { int baud_rate,data_bits,parity,stop_bits,flow_ctrl,source_clk; } uart_config_t;
typedef struct { bool auto_clear; unsigned dma_desc_num,dma_frame_num; } i2s_chan_config_t;
typedef struct { int clk_cfg,slot_cfg; struct {int mclk,bclk,ws,dout,din;} gpio_cfg; } i2s_std_config_t;
#define I2S_CHANNEL_DEFAULT_CONFIG(...) {0}
#define I2S_STD_CLK_DEFAULT_CONFIG(x) (x)
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(...) 0
#define pdMS_TO_TICKS(x) (x)
#define MUSIC_SPEAKER_RATE 16000
#define ESP_RETURN_ON_ERROR(call, ...) do { int err = (call); if (err) return err; } while (0)
#define ESP_LOGE(...) ((void)0)
static unsigned elapsed, attempts, delays, command_count, deletes;
static unsigned now_ms = 5, last_command_ms, gap_ms, cancel_at_ms;
static atomic_bool cancel;
static int64_t esp_timer_get_time(void) { return (int64_t)now_ms * 1000; }
static bool amp;
static int channel;
static void vTaskDelay(unsigned ms) {
    elapsed += ms;
    now_ms += ms;
    if (cancel_at_ms && now_ms >= cancel_at_ms) atomic_store(&cancel, true);
}
static int uart_driver_install(int port, int rx, int tx, int q, void *queue, int flags) {
    (void)port; (void)rx; (void)tx; (void)q; (void)queue; (void)flags; return ESP_OK;
}
static int uart_param_config(int port, const uart_config_t *cfg) {
    (void)port; assert(cfg->baud_rate == 115200); return ESP_OK;
}
static int uart_set_pin(int port, int tx, int rx, int a, int b, int c, int d) {
    (void)port; (void)a; (void)b; (void)c; (void)d; assert(tx==39 && rx==38); return ESP_OK;
}
static int uart_write_bytes(int port, const char *command, size_t size) {
    (void)port;
    if (command_count++ == 0) {
        assert(!strcmp(command, "AT+RX=2\r\n"));
        gap_ms = now_ms - last_command_ms;
    } else {
        assert(now_ms - last_command_ms >= 700 && !strcmp(command, "AT+MODE=1\r\n"));
    }
    last_command_ms = now_ms;
    return (int)size;
}
static int uart_wait_tx_done(int port, unsigned ms) { (void)port; (void)ms; return ESP_OK; }
static void uart_driver_delete(int port) { (void)port; }
static int metalio_io_set(unsigned pin, bool on) {
    if (pin==4) { if (on) assert(attempts > delays); amp=on; }
    return ESP_OK;
}
static int i2s_new_channel(const i2s_chan_config_t *cfg, i2s_chan_handle_t *tx, void *rx) {
    (void)cfg; (void)rx; assert(elapsed>=1200 && !amp); *tx=&channel; return ESP_OK;
}
static int i2s_channel_init_std_mode(i2s_chan_handle_t tx,const i2s_std_config_t *cfg) {
    (void)tx; assert(cfg->clk_cfg==16000 && cfg->gpio_cfg.dout==44); return ESP_OK;
}
static int i2s_channel_enable(i2s_chan_handle_t tx) { (void)tx; return ESP_OK; }
static void i2s_channel_disable(i2s_chan_handle_t tx) { (void)tx; }
static void i2s_del_channel(i2s_chan_handle_t tx) { (void)tx; ++deletes; }
static int i2s_channel_write(i2s_chan_handle_t tx,const void *src,size_t bytes,size_t *written,unsigned ms) {
    (void)tx; (void)src; (void)ms;
    if (++attempts<=delays) return ESP_ERR_TIMEOUT;
    *written=bytes; return ESP_OK;
}
int music_speaker_write(const int32_t*,size_t);
void music_speaker_close(void);
'''
test = r'''
int main(void) {
    delays=2;
    assert(music_speaker_open(&cancel)==ESP_OK && attempts==3 && amp);
    assert(elapsed < 1300);  // The first open has no earlier command to wait for.
    music_speaker_close();
    assert(!amp && deletes==1);
    attempts=command_count=elapsed=0;
    delays=10;
    assert(music_speaker_open(&cancel)==ESP_ERR_TIMEOUT && attempts==4 && !amp && deletes==2);
    assert(command_count==2 && gap_ms>=2000);  // The module ignores a switch sent too soon.

    // Cancelling during the wait sends nothing.
    command_count=0;
    cancel_at_ms=now_ms+100;
    assert(music_speaker_open(&cancel)!=ESP_OK && command_count==0 && !amp);

    // A switch cancelled halfway still counts for the next open.
    atomic_store(&cancel, false);
    now_ms+=5000;
    cancel_at_ms=now_ms+100;
    assert(music_speaker_open(&cancel)!=ESP_OK && command_count==1);
    atomic_store(&cancel, false);
    cancel_at_ms=attempts=command_count=delays=elapsed=0;
    assert(music_speaker_open(&cancel)==ESP_OK && command_count==2 && gap_ms>=2000 && amp);
    music_speaker_close();
}
'''
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    (work / "test.c").write_text(stubs + source[source.index("enum { AMP_ENABLE"):] + test)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    str(work / "test.c"), "-o", str(work / "test")], check=True)
    subprocess.run([str(work / "test")], check=True)
print("Music speaker: no UART reply required, delayed clock recovery, amplifier held off on timeout, 2 s between mode switches")
