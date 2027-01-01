#include "bme280_esp.h"

#include "esp_rom_sys.h"

enum
{
    TRANSFER_TIMEOUT_MS = 30,
    I2C_SPEED_HZ = 100000,
};

// Reads a consecutive register block without releasing the bus between write and read.
static int8_t read_registers(uint8_t reg, uint8_t *data, uint32_t length, void *context)
{
    bme280_esp_t *sensor = context;
    sensor->transfer_result = i2c_master_transmit_receive(sensor->i2c, &reg, 1, data, length,
                                                         TRANSFER_TIMEOUT_MS);
    return sensor->transfer_result == ESP_OK ? BME280_INTF_RET_SUCCESS : BME280_E_COMM_FAIL;
}

// Sends the starting register and Bosch payload in one I2C transaction.
static int8_t write_registers(uint8_t reg, const uint8_t *data, uint32_t length, void *context)
{
    bme280_esp_t *sensor = context;
    i2c_master_transmit_multi_buffer_info_t buffers[] =
    {
        {.write_buffer = &reg, .buffer_size = 1},
        {.write_buffer = data, .buffer_size = length},
    };

    sensor->transfer_result = i2c_master_multi_buffer_transmit(sensor->i2c, buffers, 2,
                                                              TRANSFER_TIMEOUT_MS);
    return sensor->transfer_result == ESP_OK ? BME280_INTF_RET_SUCCESS : BME280_E_COMM_FAIL;
}

// Bosch uses this during startup to wait for calibration data after reset.
static void wait_for_reset(uint32_t microseconds, void *context)
{
    (void)context;
    esp_rom_delay_us(microseconds);
}

// Translates Bosch status codes while preserving I2C transfer errors.
static esp_err_t sensor_result(const bme280_esp_t *sensor, int8_t status)
{
    switch (status)
    {
        case BME280_OK:
            return ESP_OK;
        case BME280_E_COMM_FAIL:
            return sensor->transfer_result;
        case BME280_E_DEV_NOT_FOUND:
            return ESP_ERR_INVALID_RESPONSE;
        default:
            return ESP_FAIL;
    }
}

// Configures continuous measurements so reading a sample requires no conversion wait.
static esp_err_t start_measurements(bme280_esp_t *sensor)
{
    const struct bme280_settings settings =
    {
        .osr_p = BME280_OVERSAMPLING_1X,
        .osr_t = BME280_OVERSAMPLING_1X,
        .osr_h = BME280_OVERSAMPLING_1X,
        .filter = BME280_FILTER_COEFF_OFF,
        .standby_time = BME280_STANDBY_TIME_500_MS,
    };

    int8_t status = bme280_set_sensor_settings(BME280_SEL_ALL_SETTINGS, &settings, &sensor->device);
    if (status == BME280_OK)
    {
        status = bme280_set_sensor_mode(BME280_POWERMODE_NORMAL, &sensor->device);
    }

    return sensor_result(sensor, status);
}

// Tries both BME280 addresses and checks the chip ID before enabling measurements.
esp_err_t bme280_esp_init(i2c_master_bus_handle_t bus, bme280_esp_t *sensor)
{
    static const uint8_t addresses[] = {BME280_I2C_ADDR_PRIM, BME280_I2C_ADDR_SEC};
    esp_err_t probe_error = ESP_ERR_NOT_FOUND;

    *sensor = (bme280_esp_t)
    {
        .device =
        {
            .intf = BME280_I2C_INTF,
            .intf_ptr = sensor,
            .read = read_registers,
            .write = write_registers,
            .delay_us = wait_for_reset,
        },
    };

    for (unsigned index = 0; index < sizeof(addresses); ++index)
    {
        const uint8_t address = addresses[index];
        esp_err_t result = i2c_master_probe(bus, address, TRANSFER_TIMEOUT_MS);
        if (result == ESP_ERR_NOT_FOUND)
        {
            continue;
        }
        if (result != ESP_OK)
        {
            return result;
        }

        const i2c_device_config_t config =
        {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = address,
            .scl_speed_hz = I2C_SPEED_HZ,
        };
        result = i2c_master_bus_add_device(bus, &config, &sensor->i2c);
        if (result != ESP_OK)
        {
            return result;
        }

        const int8_t status = bme280_init(&sensor->device);
        if (status == BME280_OK)
        {
            result = start_measurements(sensor);
            if (result == ESP_OK)
            {
                sensor->address = address;
                return ESP_OK;
            }
        }
        else
        {
            result = sensor_result(sensor, status);
        }

        i2c_master_bus_rm_device(sensor->i2c);
        sensor->i2c = NULL;
        if (status != BME280_E_DEV_NOT_FOUND)
        {
            return result;
        }
        probe_error = result;
    }

    return probe_error;
}

// Reads the most recent compensated temperature, humidity and pressure.
esp_err_t bme280_esp_read(bme280_esp_t *sensor, struct bme280_data *sample)
{
    return sensor_result(sensor, bme280_get_sensor_data(BME280_ALL, sample, &sensor->device));
}
