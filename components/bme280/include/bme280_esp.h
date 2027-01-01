#ifndef BME280_ESP_H
#define BME280_ESP_H

#include "bme280.h"
#include "driver/i2c_master.h"
#include "esp_err.h"

typedef struct
{
    struct bme280_dev device;
    i2c_master_dev_handle_t i2c;
    esp_err_t transfer_result;
    uint8_t address;
} bme280_esp_t;

esp_err_t bme280_esp_init(i2c_master_bus_handle_t bus, bme280_esp_t *sensor);
esp_err_t bme280_esp_read(bme280_esp_t *sensor, struct bme280_data *sample);

#endif
