#include <stdbool.h>

#include "driver/spi_slave.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

enum
{
    SPI_FRAME_SIZE = 4,
    SPI_REQUEST_MARKER = 0xA5,
    SPI_RESPONSE_MARKER = 0x5A,
};

static const char *const TAG = "SPI_SLAVE";

static bool spi_exchange_frame(const char *phase, const uint8_t *tx_data, uint8_t *rx_data)
{
    spi_slave_transaction_t transaction =
    {
        .length = SPI_FRAME_SIZE * 8U,
        .tx_buffer = tx_data,
        .rx_buffer = rx_data,
    };

    esp_err_t result = spi_slave_transmit(SPI2_HOST, &transaction, portMAX_DELAY);
    if (result != ESP_OK)
    {
        ESP_LOGE(TAG, "%s transfer failed: %s", phase, esp_err_to_name(result));
        return false;
    }

    if (transaction.trans_len != transaction.length)
    {
        ESP_LOGW(TAG, "%s frame: expected %zu bits, received %zu",
            phase, transaction.length, transaction.trans_len);
        return false;
    }

    return true;
}

static void build_response(const uint8_t *request, uint8_t *response)
{
    response[0] = SPI_RESPONSE_MARKER;
    response[1] = request[1];
    response[2] = request[2];
    response[3] = (uint8_t)(request[3] + 1U);
}

void app_main(void)
{
    spi_bus_config_t bus_config =
    {
        .mosi_io_num = 11,
        .miso_io_num = 13,
        .sclk_io_num = 12,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };

    spi_slave_interface_config_t slave_config =
    {
        .spics_io_num = 10,
        .mode = 0,
        .queue_size = 1,
    };

    ESP_ERROR_CHECK(spi_slave_initialize(
        SPI2_HOST,
        &bus_config,
        &slave_config,
        SPI_DMA_DISABLED));

    const uint8_t dummy_tx[SPI_FRAME_SIZE] = {0};
    uint8_t request_rx[SPI_FRAME_SIZE] = {0};
    uint8_t response_tx[SPI_FRAME_SIZE] = {0};
    uint8_t dummy_rx[SPI_FRAME_SIZE] = {0};

    while (1)
    {
        if (!spi_exchange_frame("Request", dummy_tx, request_rx)
            || request_rx[0] != SPI_REQUEST_MARKER)
        {
            continue;
        }

        build_response(request_rx, response_tx);
        if (!spi_exchange_frame("Response", response_tx, dummy_rx))
        {
            continue;
        }

        ESP_LOG_BUFFER_HEX(TAG, request_rx, sizeof(request_rx));
    }
}
