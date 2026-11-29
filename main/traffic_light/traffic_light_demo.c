#include "traffic_light_demo.h"

#include "traffic_light_fsm.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define RED_GPIO    GPIO_NUM_4
#define YELLOW_GPIO GPIO_NUM_5
#define GREEN_GPIO  GPIO_NUM_6
#define POLL_MS     10

static const char *const TAG = "traffic_light";
static const char *const state_names[TRAFFIC_STATE_COUNT] =
{
    [TRAFFIC_GREEN] = "GREEN",
    [TRAFFIC_GREEN_BLINK] = "GREEN BLINK",
    [TRAFFIC_YELLOW] = "YELLOW",
    [TRAFFIC_RED] = "RED",
    [TRAFFIC_RED_YELLOW] = "RED + YELLOW",
};

static void apply_outputs(traffic_light_outputs_t outputs)
{
    // Спочатку гасимо зайві LED, потім вмикаємо потрібні
    if (!outputs.red)
    {
        ESP_ERROR_CHECK(gpio_set_level(RED_GPIO, 0));
    }
    if (!outputs.yellow)
    {
        ESP_ERROR_CHECK(gpio_set_level(YELLOW_GPIO, 0));
    }
    if (!outputs.green)
    {
        ESP_ERROR_CHECK(gpio_set_level(GREEN_GPIO, 0));
    }
    if (outputs.red)
    {
        ESP_ERROR_CHECK(gpio_set_level(RED_GPIO, 1));
    }
    if (outputs.yellow)
    {
        ESP_ERROR_CHECK(gpio_set_level(YELLOW_GPIO, 1));
    }
    if (outputs.green)
    {
        ESP_ERROR_CHECK(gpio_set_level(GREEN_GPIO, 1));
    }
}

void traffic_light_demo_start(void)
{
    const gpio_config_t config =
    {
        .pin_bit_mask = (1ULL << RED_GPIO) | (1ULL << YELLOW_GPIO) | (1ULL << GREEN_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    // Записуємо Low до ввімкнення виходів, щоб почати з вимкнених LED.
    ESP_ERROR_CHECK(gpio_set_level(RED_GPIO, 0));
    ESP_ERROR_CHECK(gpio_set_level(YELLOW_GPIO, 0));
    ESP_ERROR_CHECK(gpio_set_level(GREEN_GPIO, 0));
    ESP_ERROR_CHECK(gpio_config(&config));

    traffic_light_fsm_t light;
    int64_t now_us = esp_timer_get_time();
    traffic_light_fsm_init(&light, now_us);
    apply_outputs(traffic_light_fsm_outputs(&light, now_us));
    ESP_LOGI(TAG, "%s", state_names[light.state]);

    const TickType_t interval = pdMS_TO_TICKS(POLL_MS) > 0
        ? pdMS_TO_TICKS(POLL_MS) : 1;
    TickType_t last_wake = xTaskGetTickCount();
    while (true)
    {
        xTaskDelayUntil(&last_wake, interval);
        now_us = esp_timer_get_time();
        const bool changed = traffic_light_fsm_poll(&light, now_us);
        apply_outputs(traffic_light_fsm_outputs(&light, now_us));
        if (changed)
        {
            ESP_LOGI(TAG, "%s", state_names[light.state]);
        }
    }
}
