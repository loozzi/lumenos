/* SPDX-License-Identifier: Apache-2.0 */
#include "music_output.h"

#include "driver/usb_serial_jtag.h"
#include "esp_heap_caps.h"
#include "esp_attr.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "metalio_hw.h"
#include "usb/uac2_host.h"
#include "usb/usb_host.h"
#include "tusb.h"

enum {
    CHARGER = 0x6b, OTG_CURRENT_LO = 0x0a, OTG_CURRENT_HI = 0x0b,
    OTG_VOLTAGE_LO = 0x0c, OTG_VOLTAGE_HI = 0x0d,
    CHARGE_CTRL = 0x16, BOOST_CTRL = 0x18, VBUS_STATUS = 0x1e,
    VBUS_FAULT = 0x1f, CHARGER_PART = 0x38, ENABLE_CHARGE = 1 << 5, ENABLE_OTG = 1 << 6,
};
static const uint8_t k_regs[] = {CHARGE_CTRL, OTG_CURRENT_LO, OTG_CURRENT_HI,
                                 OTG_VOLTAGE_LO, OTG_VOLTAGE_HI, BOOST_CTRL};
#define CHARGER_CHECKPOINT UINT32_C(0x43584231)
static RTC_NOINIT_ATTR struct {
    uint32_t valid;
    uint8_t registers[sizeof(k_regs)];
} s_checkpoint;

static void boost_off(void);
static bool s_boost_changed, s_routed, s_host, s_uac;
static atomic_bool s_closing, s_lib_done, s_disconnected, s_abort_open;
// Set from an unplug until the host library has freed the device and recovered the root port.
static atomic_bool s_port_recovering;
// E-ink feeder tasks run at this priority on both cores for a whole refresh; a lower
// one would stall enumeration and the isochronous stream until the refresh ends.
#define USB_TASK_PRIORITY (configMAX_PRIORITIES - 1)
typedef enum { USB_IDLE, USB_WAITING, USB_OPENING, USB_READY, USB_INCOMPATIBLE } usb_state_t;
static atomic_int s_open_state;
static uac2_stream_handle_t s_stream;
static uac2_stream_params_t s_params;
static unsigned s_source_rate;
static uac2_buffer_t s_tx_buffer;
static unsigned s_tx_used;

void music_usb_recover(void) {
    uint8_t part, boost, charge;
    if (metalio_read(CHARGER, CHARGER_PART, &part, 1) != ESP_OK || part != 2) return;
    if (s_checkpoint.valid == CHARGER_CHECKPOINT &&
        !(s_checkpoint.registers[sizeof(k_regs) - 1] & ENABLE_OTG)) {
        s_boost_changed = true;
        boost_off();
        return;
    }
    if (metalio_read(CHARGER, BOOST_CTRL, &boost, 1) != ESP_OK || !(boost & ENABLE_OTG)) return;
    if (metalio_write8(CHARGER, BOOST_CTRL, boost & ~ENABLE_OTG) != ESP_OK ||
        metalio_read(CHARGER, CHARGE_CTRL, &charge, 1) != ESP_OK ||
        metalio_write8(CHARGER, CHARGE_CTRL, charge | ENABLE_CHARGE) != ESP_OK) {
        ESP_LOGE("music_usb", "Cannot clear USB boost left on by reset");
    }
}

bool music_usb_connected(void) {
    return s_stream && !atomic_load(&s_disconnected);
}

static bool charger_idle(void) {
    uint8_t status, part, fault, gauge[2];
    // The gauge only confirms the charger's own status, so a failed read does not block the port.
    if (metalio_read(0x55, 0x0c, gauge, sizeof(gauge)) == ESP_OK &&
        (int16_t)((gauge[1] << 8) | gauge[0]) > 10) return false;
    return !usb_serial_jtag_is_connected() &&
           metalio_read(CHARGER, CHARGER_PART, &part, 1) == ESP_OK && part == 2 &&
           metalio_read(CHARGER, VBUS_STATUS, &status, 1) == ESP_OK && !(status & 7) &&
           metalio_read(CHARGER, VBUS_FAULT, &fault, 1) == ESP_OK && (fault & 0x80);
}

// ESP_ERR_NOT_ALLOWED: a charger or computer is powering the port.
static esp_err_t boost_on(void) {
    if (!charger_idle()) return ESP_ERR_NOT_ALLOWED;
    for (size_t i = 0; i < sizeof(k_regs); ++i) {
        esp_err_t err = metalio_read(CHARGER, k_regs[i], &s_checkpoint.registers[i], 1);
        if (err != ESP_OK) return err;
    }
    if (s_checkpoint.registers[5] & ENABLE_OTG) return ESP_ERR_INVALID_STATE;
    if (!charger_idle()) return ESP_ERR_NOT_ALLOWED;
    // CX25601N: 5.04 V (63) and the board vendor's 1 A limit (50, 20 mA steps).
    // IOTG keeps code[3:0] in LO[7:4] and code[7:4] in HI[3:0]. The existing VOUT rail stays on.
    s_checkpoint.valid = CHARGER_CHECKPOINT;
    s_boost_changed = true;
    const uint8_t value[] = {
        s_checkpoint.registers[0] & ~(ENABLE_CHARGE | (1 << 4) | 3),
        (s_checkpoint.registers[1] & 0x0f) | 0x20, (s_checkpoint.registers[2] & 0xf0) | 0x03,
        (s_checkpoint.registers[3] & 0x3f) | 0xc0, (s_checkpoint.registers[4] & 0xe0) | 0x0f,
        s_checkpoint.registers[5] | ENABLE_OTG,
    };
    for (size_t i = 0; i < sizeof(k_regs); ++i) {
        if (i == 5 && !charger_idle()) return ESP_ERR_NOT_ALLOWED;
        const esp_err_t err = metalio_write8(CHARGER, k_regs[i], value[i]);
        if (err != ESP_OK) return err;
    }
    for (int i = 0; i < 20; ++i) {
        uint8_t status;
        vTaskDelay(pdMS_TO_TICKS(10));
        if (metalio_read(CHARGER, VBUS_STATUS, &status, 1) != ESP_OK) return ESP_FAIL;
        if ((status & 7) == 7) return ESP_OK;
    }
    return ESP_ERR_TIMEOUT;
}

static void boost_off(void) {
    if (!s_boost_changed) return;
    bool restored = true;
    for (int i = sizeof(k_regs) - 1; i >= 0; --i) {
        esp_err_t err = metalio_write8(CHARGER, k_regs[i], s_checkpoint.registers[i]);
        if (err != ESP_OK) err = metalio_write8(CHARGER, k_regs[i], s_checkpoint.registers[i]);
        if (err != ESP_OK) restored = false;
    }
    if (!restored) ESP_LOGE("music_usb", "Cannot restore USB charger settings");
    s_boost_changed = !restored;
    if (restored) s_checkpoint.valid = 0;
}

static void usb_events(void *unused) {
    (void)unused;
    for (;;) {
        uint32_t flags = 0;
        usb_host_lib_handle_events(pdMS_TO_TICKS(50), &flags);
        // Reported only after the unplugged device's port recovery has run.
        if (flags & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE) atomic_store(&s_port_recovering, false);
        if (!atomic_load(&s_closing)) continue;
        if (flags & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE) break;
        esp_err_t err = usb_host_device_free_all();
        if (err == ESP_OK) {
            usb_host_lib_info_t info;
            if (usb_host_lib_info(&info) == ESP_OK && !info.num_devices && !info.num_clients) break;
        }
    }
    atomic_store(&s_lib_done, true);
    vTaskDelete(NULL);
}

static bool open_stream(uac2_dev_handle_t dev) {
    uint8_t count;
    if (uac2_host_get_stream_count(dev, &count) != ESP_OK) return false;
    const unsigned rates[] = {s_source_rate <= 48000 ? s_source_rate : 48000, 48000, 44100};
    for (size_t r = 0; r < sizeof(rates) / sizeof(rates[0]); ++r) {
        if (r && rates[r] == rates[0]) continue;
        for (uint8_t i = 0; i < count; ++i) {
            uac2_stream_info_t info;
            if (uac2_host_get_stream_info(dev, i, &info) != ESP_OK || info.dir != UAC2_DIR_TX) continue;
            for (uint8_t a = 0; a < info.num_alts && !atomic_load(&s_abort_open); ++a) {
                uac2_alt_info_t alt;
                if (uac2_host_get_alt_info(dev, info.iface, a, &alt) != ESP_OK ||
                    alt.format_type != UAC2_FORMAT_TYPE_I || !(alt.formats & UAC2_TYPE_I_PCM) ||
                    alt.channels != 2 || alt.subslot_size < 2 || alt.subslot_size > 4 ||
                    alt.bit_resolution < 16 || alt.bit_resolution > 8 * alt.subslot_size ||
                    (alt.rate_min && rates[r] < alt.rate_min) ||
                    (alt.rate_max && rates[r] > alt.rate_max)) continue;

                const uac2_stream_config_t config = {
                    .iface = info.iface, .alt = alt.alt, .channels = 2,
                    .bit_resolution = alt.bit_resolution, .sample_rate = rates[r],
                };
                if (uac2_stream_open(dev, &config, &s_stream) != ESP_OK) continue;
                if (uac2_stream_get_params(s_stream, &s_params) == ESP_OK &&
                    s_params.sample_rate >= 8000 && s_params.sample_rate <= 48000) {
                    ESP_LOGI("music_usb", "DAC PCM %u Hz, %u bits in %u bytes",
                             (unsigned)s_params.sample_rate, s_params.bit_resolution, s_params.subslot_size);
                    return true;
                }
                uac2_stream_close(s_stream);
                s_stream = NULL;
            }
        }
    }
    return false;
}

static void driver_event(uac2_dev_handle_t dev, uac2_host_event_t event, uint8_t addr, int reason, void *arg) {
    (void)arg;
    if (event == UAC2_HOST_EVENT_DEVICE_DISCONNECTED) {
        atomic_store(&s_port_recovering, true);
        atomic_store(&s_disconnected, true);
        return;
    }
    if (event == UAC2_HOST_EVENT_DEVICE_UNSUPPORTED) {
        ESP_LOGW("music_usb", "USB device %u, unsupported class/descriptor (%d)", addr, reason);
        int waiting = USB_WAITING;
        atomic_compare_exchange_strong(&s_open_state, &waiting, USB_INCOMPATIBLE);
        return;
    }
    if (event != UAC2_HOST_EVENT_DEVICE_CONNECTED && event != UAC2_HOST_EVENT_DEVICE_RECONNECTED) return;

    // Configure on the class driver's dispatch task. A disconnected device
    // can be freed as soon as the next event is dispatched.
    int waiting = USB_WAITING;
    if (!atomic_compare_exchange_strong(&s_open_state, &waiting, USB_OPENING)) return;
    atomic_store(&s_disconnected, false);
    if (open_stream(dev)) {
        atomic_store(&s_open_state, USB_READY);
    } else {
        uac2_host_close_device(dev);
        atomic_store(&s_open_state, USB_INCOMPATIBLE);
    }
}

static bool accept_configuration(const usb_device_desc_t *desc, uint8_t *configuration) {
    (void)desc;
    (void)configuration;
    return true;
}

static esp_err_t start_usb(void) {
    if (s_host || s_boost_changed) music_usb_close();  // Finish a cleanup that timed out last time.
    if (s_host || s_boost_changed || tud_inited()) return ESP_ERR_INVALID_STATE;
    if (!charger_idle()) return ESP_ERR_NOT_ALLOWED;
    atomic_store(&s_lib_done, false);
    atomic_store(&s_disconnected, false);
    atomic_store(&s_port_recovering, false);
    atomic_store(&s_closing, false);
    atomic_store(&s_abort_open, false);
    atomic_store(&s_open_state, USB_WAITING);
    const usb_host_config_t host = {
        .enum_filter_cb = accept_configuration, .root_port_unpowered = true,
        .intr_flags = ESP_INTR_FLAG_LOWMED,
    };
    esp_err_t err = usb_host_install(&host);
    if (err != ESP_OK) return err;
    s_host = true;
    if (xTaskCreate(usb_events, "music_usb", 4608, NULL, USB_TASK_PRIORITY, NULL) != pdPASS) {
        usb_host_uninstall();
        s_host = false;
        return ESP_ERR_NO_MEM;
    }
    const uac2_host_config_t uac = {
        .create_background_task = true, .task_priority = USB_TASK_PRIORITY, .stack_size = 4608,
        .core_id = tskNO_AFFINITY, .callback = driver_event,
    };
    err = uac2_host_install(&uac);
    if (err == ESP_OK) {
        s_uac = true;
        s_routed = true;
        err = metalio_usb_route_serial(false);
    }
    if (err == ESP_OK) err = boost_on();
    if (err == ESP_OK) err = usb_host_lib_set_root_port_power(true);
    return err;
}

esp_err_t music_usb_open(unsigned source_rate, unsigned *rate, const atomic_bool *cancel) {
    s_source_rate = source_rate;
    const esp_err_t err = start_usb();
    if (err != ESP_OK) {
        ESP_LOGE("music_usb", "USB host/port startup: %s", esp_err_to_name(err));
        return err;
    }
    const int64_t deadline = esp_timer_get_time() + 5000000;
    do {
        if (atomic_load(cancel) || esp_timer_get_time() >= deadline) {
            atomic_store(&s_abort_open, true);
            int waiting = USB_WAITING;
            if (atomic_compare_exchange_strong(&s_open_state, &waiting, USB_IDLE)) return ESP_ERR_NOT_FOUND;
        }
        const int state = atomic_load(&s_open_state);
        if (state == USB_INCOMPATIBLE) return ESP_ERR_NOT_SUPPORTED;
        if (state == USB_READY) {
            *rate = s_params.sample_rate;
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    } while (true);
}

esp_err_t music_usb_flush(void) {
    if (!s_tx_buffer.ctx) return ESP_OK;
    const esp_err_t err = uac2_stream_tx_commit(s_stream, &s_tx_buffer, s_tx_used);
    s_tx_buffer.ctx = NULL;
    s_tx_used = 0;
    return err;
}

esp_err_t music_usb_write(const int32_t *stereo, size_t frames) {
    const unsigned slot = s_params.subslot_size;
    const unsigned storage_shift = 32 - slot * 8;
    const uint32_t mask = UINT32_MAX << (32 - s_params.bit_resolution);
    unsigned empty = 0;
    while (frames) {
        if (atomic_load(&s_disconnected)) return ESP_ERR_NOT_FOUND;
        if (!s_tx_buffer.ctx) {
            const esp_err_t err = uac2_stream_tx_acquire(s_stream, &s_tx_buffer, pdMS_TO_TICKS(150));
            if (err != ESP_OK) return err;
        }
        size_t count = s_tx_buffer.frames - s_tx_used;
        if (count > frames) count = frames;
        uint8_t *out = s_tx_buffer.data + s_tx_used * 2 * slot;
        for (size_t i = 0; i < count * 2; ++i) {
            uint32_t sample = ((uint32_t)stereo[i] & mask) >> storage_shift;
            for (unsigned b = 0; b < slot; ++b) *out++ = (uint8_t)(sample >> (8 * b));
        }
        s_tx_used += count;
        stereo += count * 2;
        frames -= count;
        if (s_tx_used == s_tx_buffer.frames) {
            const esp_err_t err = music_usb_flush();
            if (err != ESP_OK) return err;
        }
        if (!count && ++empty == 8) return ESP_ERR_TIMEOUT;
        if (count) empty = 0;
    }
    return ESP_OK;
}

// Cutting root port power while the host library still has to recover the port after
// an unplug makes it abort, so let an unplug be noticed and its recovery finish first.
static bool port_settled(void) {
    vTaskDelay(pdMS_TO_TICKS(20));
    for (unsigned waited = 0; atomic_load(&s_port_recovering) && waited < 1000; waited += 10) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return !atomic_load(&s_port_recovering);
}

void music_usb_close(void) {
    atomic_store(&s_abort_open, true);
    atomic_store(&s_open_state, USB_IDLE);
    s_tx_buffer.ctx = NULL;
    s_tx_used = 0;
    if (s_stream) {
        (void)uac2_stream_close(s_stream);
        s_stream = NULL;
    }
    if (s_host) {
        if (port_settled()) (void)usb_host_lib_set_root_port_power(false);
        else ESP_LOGE("music_usb", "The unplugged DAC was not freed; root port left on");
    }
    boost_off();
    if (s_routed && metalio_usb_route_serial(true) == ESP_OK) s_routed = false;
    if (s_uac) {
        // Removing bus power lets the class driver close any idle or unresponsive device.
        esp_err_t err = ESP_FAIL;
        for (unsigned attempt = 0; attempt < 20; ++attempt) {
            err = uac2_host_uninstall();
            if (err == ESP_OK) break;
            vTaskDelay(pdMS_TO_TICKS(25));
        }
        if (err != ESP_OK) {
            ESP_LOGE("music_usb", "USB audio cleanup: %s", esp_err_to_name(err));
            return;
        }
        s_uac = false;
    }
    if (s_host) {
        atomic_store(&s_closing, true);
        usb_host_lib_unblock();
        const int64_t deadline = esp_timer_get_time() + 500000;
        while (!atomic_load(&s_lib_done) && esp_timer_get_time() < deadline) vTaskDelay(pdMS_TO_TICKS(10));
        if (!atomic_load(&s_lib_done) || usb_host_uninstall() != ESP_OK) return;
        s_host = false;
    }
}
