/* SPDX-License-Identifier: Apache-2.0 */
#include "music_output.h"

#include <string.h>
#include "driver/i2s_std.h"
#include "driver/uart.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "metalio_hw.h"

enum { AMP_ENABLE = 4, AMP_SELECT = 6 };
static i2s_chan_handle_t s_tx;
static bool s_enabled;

static esp_err_t speaker_mode(const atomic_bool *cancel) {
    // Metalio 4 Plus: BH1098G supplies the 16 kHz I2S clocks in mode 1.
    ESP_RETURN_ON_ERROR(uart_driver_install(UART_NUM_1, 256, 0, 0, NULL, 0), "music", "UART");
    const uart_config_t config = {
        .baud_rate = 115200, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_param_config(UART_NUM_1, &config);
    if (err == ESP_OK) err = uart_set_pin(UART_NUM_1, 39, 38, -1, -1, -1, -1);
    if (err == ESP_OK) {
        static const char role[] = "AT+RX=2\r\n";
        static const char mode[] = "AT+MODE=1\r\n";
        uart_flush_input(UART_NUM_1);
        uart_write_bytes(UART_NUM_1, role, sizeof(role) - 1);
        for (int i = 0; i < 35 && !atomic_load(cancel); ++i) vTaskDelay(pdMS_TO_TICKS(20));
        uart_flush_input(UART_NUM_1);
        uart_write_bytes(UART_NUM_1, mode, sizeof(mode) - 1);
        err = ESP_ERR_TIMEOUT;
        char line[80] = {0};
        size_t length = 0;
        const int64_t deadline = esp_timer_get_time() + 1000000;
        while (!atomic_load(cancel) && esp_timer_get_time() < deadline) {
            uint8_t byte;
            if (uart_read_bytes(UART_NUM_1, &byte, 1, pdMS_TO_TICKS(20)) != 1) continue;
            if (byte == '\n' || byte == '\r') {
                if (strstr(line, "SET MODE 1")) {
                    err = ESP_OK;
                    break;
                }
                if (strstr(line, "ERROR") || strstr(line, "FAIL")) break;
                line[0] = 0;
                length = 0;
            } else if (length < sizeof(line) - 1) {
                line[length++] = (char)byte;
                line[length] = 0;
            }
        }
    }
    uart_driver_delete(UART_NUM_1);
    return err;
}

esp_err_t music_speaker_open(const atomic_bool *cancel) {
    esp_err_t err = metalio_io_set(AMP_ENABLE, false);
    if (err == ESP_OK) err = metalio_io_set(AMP_SELECT, false);
    if (err == ESP_OK) err = speaker_mode(cancel);
    if (err != ESP_OK || atomic_load(cancel)) return err == ESP_OK ? ESP_ERR_INVALID_STATE : err;

    i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_SLAVE);
    channel.auto_clear = true;
    channel.dma_desc_num = 6;
    channel.dma_frame_num = 192;
    const i2s_std_config_t config = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(MUSIC_SPEAKER_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {.mclk = I2S_GPIO_UNUSED, .bclk = 42, .ws = 43, .dout = 44, .din = I2S_GPIO_UNUSED},
    };
    err = i2s_new_channel(&channel, &s_tx, NULL);
    if (err == ESP_OK) err = i2s_channel_init_std_mode(s_tx, &config);
    if (err == ESP_OK) err = i2s_channel_enable(s_tx);
    if (err == ESP_OK) {
        s_enabled = true;
        int32_t silence[128] = {0};
        err = music_speaker_write(silence, 64);
    }
    if (err == ESP_OK && !atomic_load(cancel)) err = metalio_io_set(AMP_ENABLE, true);
    if (err != ESP_OK || atomic_load(cancel)) {
        music_speaker_close();
        return err == ESP_OK ? ESP_ERR_INVALID_STATE : err;
    }
    return ESP_OK;
}

esp_err_t music_speaker_write(const int32_t *stereo, size_t frames) {
    size_t written = 0;
    size_t bytes = frames * 2 * sizeof(*stereo);
    esp_err_t err = i2s_channel_write(s_tx, stereo, bytes, &written, 150);
    return err == ESP_OK && written != bytes ? ESP_ERR_TIMEOUT : err;
}

void music_speaker_close(void) {
    if (!s_tx) return;
    if (metalio_io_set(AMP_ENABLE, false) != ESP_OK) (void)metalio_io_set(AMP_ENABLE, false);
    if (s_enabled) i2s_channel_disable(s_tx);
    i2s_del_channel(s_tx);
    s_tx = NULL;
    s_enabled = false;
}
