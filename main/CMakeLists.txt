idf_component_register(
    SRCS
        "main.c"
        "../Exercises/rtc_oled/rtc_oled.c"
        "../Exercises/rtc_oled/rtc_console.c"
        "../Exercises/rtc_oled/oled_display.c"
    PRIV_INCLUDE_DIRS "../Exercises/rtc_oled"
    PRIV_REQUIRES bme280 ds1307 ssd1306 esp_driver_i2c esp_lcd esp_timer log vfs)
