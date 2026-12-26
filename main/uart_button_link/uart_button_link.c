#include "uart_button_link.h"
#include "uart_link_logic.h"

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LINK_UART UART_NUM_1
#define LINK_TX GPIO_NUM_17
#define LINK_RX GPIO_NUM_18
#define BUTTON_PIN GPIO_NUM_4
#define LED_PIN GPIO_NUM_5

void uart_button_link_start(void)
{
    const gpio_config_t button_config =
    {
        .pin_bit_mask = 1ULL << BUTTON_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    const gpio_config_t led_config =
    {
        .pin_bit_mask = 1ULL << LED_PIN,
        .mode = GPIO_MODE_OUTPUT,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button_config));
    ESP_ERROR_CHECK(gpio_config(&led_config));
    ESP_ERROR_CHECK(gpio_set_level(LED_PIN, 0));

    const uart_config_t uart_config =
    {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_param_config(LINK_UART, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(LINK_UART, LINK_TX, LINK_RX,
                               UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(LINK_UART, 256, 0, 0, NULL, 0));

    button_debounce_t button = {0};
    bool led_on = false;

    while (true)
    {
        uint8_t received;
        const int count = uart_read_bytes(LINK_UART, &received, 1, 0);
        ESP_ERROR_CHECK(count < 0 ? ESP_FAIL : ESP_OK);
        if (count == 1 && received == UART_LINK_TOGGLE_COMMAND)
        {
            led_on = !led_on;
            ESP_ERROR_CHECK(gpio_set_level(LED_PIN, led_on));
        }

        const uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
        if (button_debounce_pressed(&button, gpio_get_level(BUTTON_PIN) == 0, now))
        {
            const uint8_t command = UART_LINK_TOGGLE_COMMAND;
            ESP_ERROR_CHECK(uart_write_bytes(LINK_UART, &command, 1) == 1
                            ? ESP_OK : ESP_FAIL);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
