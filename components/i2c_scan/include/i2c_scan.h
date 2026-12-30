#ifndef I2C_SCAN_H
#define I2C_SCAN_H

#include "driver/i2c_master.h"
#include "esp_err.h"

// Probe addresses 0x08 through 0x77 on an initialized bus and log each response.
// Returns ESP_OK after a full scan, even if no device responded.
esp_err_t i2c_scan_run(i2c_master_bus_handle_t bus);

#endif
