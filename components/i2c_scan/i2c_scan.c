#include "i2c_scan.h"

#include "esp_log.h"

static const char *TAG = "i2c_scan";

enum
{
    FIRST_DEVICE_ADDRESS = 0x08,
    LAST_DEVICE_ADDRESS = 0x77,
    PROBE_TIMEOUT_MS = 50,
};

esp_err_t i2c_scan_run(i2c_master_bus_handle_t bus)
{
    unsigned devices = 0;
    for (unsigned address = FIRST_DEVICE_ADDRESS; address <= LAST_DEVICE_ADDRESS; ++address)
    {
        const esp_err_t result = i2c_master_probe(bus, address, PROBE_TIMEOUT_MS);
        if (result == ESP_OK)
        {
            ++devices;
            ESP_LOGI(TAG, "Device found at 0x%02X", address);
        }
        else if (result != ESP_ERR_NOT_FOUND)
        {
            ESP_LOGE(TAG, "Scan stopped at 0x%02X: %s", address, esp_err_to_name(result));
            return result;
        }
    }

    ESP_LOGI(TAG, "Scan complete: %u device(s) found", devices);
    return ESP_OK;
}
