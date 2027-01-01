idf_component_register(
    SRCS "bme280_esp.c" "bosch/bme280.c"
    INCLUDE_DIRS "include" "bosch"
    REQUIRES esp_driver_i2c)
