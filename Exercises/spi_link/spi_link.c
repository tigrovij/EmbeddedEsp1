#include "spi_link.h"

#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PIN_SCLK GPIO_NUM_12
#define PIN_MOSI GPIO_NUM_11
#define PIN_MISO GPIO_NUM_13
#define PIN_CS GPIO_NUM_10
#define PIN_READY GPIO_NUM_9

#define FRAME_LEN 6
#define MAGIC_REQ 0xA5
#define MAGIC_RSP 0x5A

static const char *TAG = "SPI_MASTER";

typedef struct
{
    uint16_t random_value;
    uint32_t long_random;
    uint16_t sum;
    uint16_t sequence;
    uint16_t inverted_random;
} spi_reply_t;

_Static_assert(sizeof(spi_reply_t) == 16, "Both boards must use the same SPI reply layout");

static spi_device_handle_t init_spi(int max_transfer_size)
{
    const gpio_config_t ready =
    {
        .pin_bit_mask = 1ULL << PIN_READY,
        .mode = GPIO_MODE_INPUT,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&ready));

    const spi_bus_config_t bus =
    {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = max_transfer_size,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_DISABLED));

    const spi_device_interface_config_t device =
    {
        .clock_speed_hz = 100 * 1000,
        .mode = 0,
        .spics_io_num = PIN_CS,
        .queue_size = 1,
    };
    spi_device_handle_t handle;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &device, &handle));
    return handle;
}

static uint8_t checksum(const uint8_t *frame)
{
    return (uint8_t)(frame[0] ^ frame[1] ^ frame[2] ^ frame[3]);
}

static bool wait_ready(void)
{
    const TickType_t start = xTaskGetTickCount();
    do
    {
        if (gpio_get_level(PIN_READY))
        {
            return true;
        }
        vTaskDelay(1);
    } while (xTaskGetTickCount() - start < pdMS_TO_TICKS(2000));
    return false;
}

void spi_link_run_frames(void)
{
    const spi_device_handle_t device = init_spi(FRAME_LEN);
    ESP_LOGI(TAG, "Slave replies to the previous request");
    uint8_t seq = 0;

    while (true)
    {
        if (!wait_ready())
        {
            ESP_LOGW(TAG, "READY timeout. Check STM32 SPI, PA8, GND and power.");
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        uint8_t tx[FRAME_LEN] = {MAGIC_REQ, 0x01, seq, (uint8_t)(20 + seq % 30), 0, 0x5A};
        uint8_t rx[FRAME_LEN] = {0};
        tx[4] = checksum(tx);

        spi_transaction_t transaction =
        {
            .length = FRAME_LEN * 8,
            .tx_buffer = tx,
            .rx_buffer = rx,
        };
        const esp_err_t err = spi_device_transmit(device, &transaction);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "SPI failed: %s", esp_err_to_name(err));
        }
        else if (rx[0] == MAGIC_RSP && rx[4] == checksum(rx) && rx[5] == 0xA5)
        {
            ESP_LOGI(TAG, "TX seq=%u value=%u | RX previous seq=%u status=%u echoed=%u",
                     seq, tx[3], rx[2], rx[1], rx[3]);
        }
        else
        {
            ESP_LOGW(TAG, "TX seq=%u | RX invalid: %02X %02X %02X %02X %02X %02X",
                     seq, rx[0], rx[1], rx[2], rx[3], rx[4], rx[5]);
        }

        ++seq;
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

void spi_link_run_struct(void)
{
    const spi_device_handle_t device = init_spi(sizeof(spi_reply_t));
    uint8_t seq = 0;

    while (true)
    {
        spi_transaction_t request =
        {
            .length = 8,
            .tx_buffer = &seq,
        };
        ESP_ERROR_CHECK(spi_device_transmit(device, &request));

        vTaskDelay(pdMS_TO_TICKS(10));

        spi_reply_t reply = {0};
        const uint8_t dummy[sizeof(reply)] = {0};
        spi_transaction_t response =
        {
            .length = sizeof(reply) * 8,
            .tx_buffer = dummy,
            .rx_buffer = &reply,
        };
        if (spi_device_transmit(device, &response) == ESP_OK)
        {
            ESP_LOGI(TAG, "SEQ: %x", reply.sequence);
            ESP_LOGI(TAG, "RAND: %x", reply.random_value);
            ESP_LOGI(TAG, "LONG RAND: %" PRIx32, reply.long_random);
            ESP_LOGI(TAG, "SUM: %x", reply.sum);
            ESP_LOGI(TAG, "REVERSE: %x", reply.inverted_random);
            ++seq;
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
