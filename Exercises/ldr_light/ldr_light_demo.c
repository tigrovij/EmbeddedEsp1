#include "ldr_light_demo.h"

#include "ldr_light.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LDR_ADC_CHANNEL ADC_CHANNEL_3
#define LED_GPIO GPIO_NUM_7
#define SAMPLE_PERIOD_MS 50
#define REPORT_EVERY_SAMPLES 10

static const char *const TAG = "ldr_light";

void ldr_light_demo_start(void)
{
    const gpio_config_t led_config =
    {
        .pin_bit_mask = 1ULL << LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_set_level(LED_GPIO, 0));
    ESP_ERROR_CHECK(gpio_config(&led_config));

    adc_oneshot_unit_handle_t adc;
    const adc_oneshot_unit_init_cfg_t unit_config =
    {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_config, &adc));
    const adc_oneshot_chan_cfg_t channel_config =
    {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, LDR_ADC_CHANNEL, &channel_config));

    ldr_light_t light;
    ldr_light_init(&light);
    ESP_LOGI(TAG, "LDR: GPIO4/ADC1_CH3, LED: GPIO7, SMA: %d, on < %d, off > %d",
             LDR_SMA_WINDOW, LDR_LED_ON_BELOW, LDR_LED_OFF_ABOVE);

    const TickType_t interval = pdMS_TO_TICKS(SAMPLE_PERIOD_MS) > 0
        ? pdMS_TO_TICKS(SAMPLE_PERIOD_MS) : 1;
    TickType_t last_wake = xTaskGetTickCount();
    unsigned report_count = 0;
    while (true)
    {
        int raw;
        const esp_err_t error = adc_oneshot_read(adc, LDR_ADC_CHANNEL, &raw);
        if (error == ESP_OK)
        {
            const bool previous_led = light.led_on;
            const bool led_on = ldr_light_update(&light, (uint16_t)raw);
            if (led_on != previous_led)
            {
                ESP_ERROR_CHECK(gpio_set_level(LED_GPIO, led_on));
            }
            if (++report_count >= REPORT_EVERY_SAMPLES || led_on != previous_led)
            {
                ESP_LOGI(TAG, "raw:%d avg:%u led:%u", raw,
                         (unsigned)light.average, (unsigned)led_on);
                report_count = 0;
            }
        }
        else
        {
            // Невдале читання не додаємо до SMA; стан LED зберігається
            ESP_LOGW(TAG, "ADC read skipped: %s", esp_err_to_name(error));
        }
        xTaskDelayUntil(&last_wake, interval);
    }
}
