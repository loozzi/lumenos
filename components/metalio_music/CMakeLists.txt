idf_component_register(SRCS "music_speaker.c" "music_usb.c"
    INCLUDE_DIRS "include"
    REQUIRES freertos
    PRIV_REQUIRES metalio_hw esp_driver_i2s esp_driver_uart esp_driver_usb_serial_jtag
                  espressif__esp_tinyusb esp_timer esp_hw_support)
