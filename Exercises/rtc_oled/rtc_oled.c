#include "rtc_oled.h"

#include <stdio.h>
#include <string.h>

#include "bme280_esp.h"
#include "ds1307.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "oled_display.h"
#include "rtc_console.h"
#include "ssd1306.h"

static const char *TAG = "rtc_oled";

#define OLED_ADDRESS 0x3C

// Creates the shared I2C bus and attaches the DS1307. Releases the bus if attachment fails.
static esp_err_t initialize_rtc(i2c_master_bus_handle_t *bus,
                                i2c_master_dev_handle_t *device)
{
    const i2c_master_bus_config_t bus_config =
    {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = GPIO_NUM_15,
        .scl_io_num = GPIO_NUM_16,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
    };
    esp_err_t result = i2c_new_master_bus(&bus_config, bus);
    if (result != ESP_OK)
    {
        return result;
    }

    result = ds1307_add_device(*bus, device);
    if (result != ESP_OK)
    {
        i2c_del_master_bus(*bus);
    }
    return result;
}

enum
{
    LOOP_WAKE_US = 50000,
    RTC_POLL_US = 100000,
    RTC_ERROR_RETRY_US = 1000000,
    WEATHER_POLL_US = 750000,
};

typedef struct
{
    int64_t next_read_us;
    unsigned last_second;
} clock_update_t;

// Refreshes the clock strings when the RTC advances by a second.
static bool update_clock(i2c_master_dev_handle_t device, int64_t now_us,
                         clock_update_t *clock, oled_display_values_t *values)
{
    static const char *const weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    if (now_us < clock->next_read_us)
    {
        return false;
    }

    clock->next_read_us = now_us + RTC_POLL_US;
    ds1307_datetime_t datetime;
    esp_err_t result = ds1307_read_datetime(device, &datetime);
    if (result != ESP_OK)
    {
        ESP_LOGW(TAG, "DS1307 read failed: %s", esp_err_to_name(result));
        clock->next_read_us = now_us + RTC_ERROR_RETRY_US;
        return false;
    }
    if (datetime.halted)
    {
        result = ds1307_resume(device, datetime.seconds);
        if (result == ESP_OK)
        {
            ESP_LOGI(TAG, "DS1307 oscillator started (CH cleared)");
        }
        else
        {
            ESP_LOGW(TAG, "DS1307 oscillator start failed: %s", esp_err_to_name(result));
            clock->next_read_us = now_us + RTC_ERROR_RETRY_US;
        }
        return false;
    }
    if (datetime.seconds == clock->last_second)
    {
        return false;
    }

    clock->last_second = datetime.seconds;
    snprintf(values->time, sizeof(values->time), "%02u:%02u:%02u",
             datetime.hours, datetime.minutes, datetime.seconds);
    snprintf(values->date, sizeof(values->date), "%s %02u.%02u.%04u",
             weekdays[datetime.weekday - 1], datetime.day, datetime.month, datetime.year);
    return true;
}

// Formats the next sample, converting Pa to hPa, and reports any visible change.
static bool update_weather(bme280_esp_t *sensor, oled_display_values_t *values)
{
    char temperature[sizeof(values->temperature)] = "T: --";
    char humidity[sizeof(values->humidity)] = "RH: --";
    char pressure[sizeof(values->pressure)] = "P: --";

    struct bme280_data sample;
    const esp_err_t result = bme280_esp_read(sensor, &sample);
    if (result == ESP_OK)
    {
        snprintf(temperature, sizeof(temperature), "T: %.1f" "\xC2\xB0" "C", sample.temperature);
        snprintf(humidity, sizeof(humidity), "RH: %.0f%%", sample.humidity);
        snprintf(pressure, sizeof(pressure), "P: %.0f hPa", sample.pressure / 100.0);
    }
    else
    {
        ESP_LOGW(TAG, "BME280 read failed: %s", esp_err_to_name(result));
    }

    if (strcmp(values->temperature, temperature) == 0 &&
        strcmp(values->humidity, humidity) == 0 &&
        strcmp(values->pressure, pressure) == 0)
    {
        return false;
    }

    strcpy(values->temperature, temperature);
    strcpy(values->humidity, humidity);
    strcpy(values->pressure, pressure);
    return true;
}

// Logs the same five strings that are sent to the OLED.
static void publish_values(esp_lcd_panel_handle_t display, const oled_display_values_t *values)
{
    ESP_LOGI(TAG, "%s  %s  %s  %s  %s", values->time, values->date, values->temperature,
             values->humidity, values->pressure);
    if (display != NULL)
    {
        const esp_err_t result = oled_display_show(display, values);
        if (result != ESP_OK)
        {
            ESP_LOGW(TAG, "OLED update failed: %s", esp_err_to_name(result));
        }
    }
}

// Wakes the application task without performing I2C transfers in the timer callback.
static void wake_clock_task(void *task)
{
    xTaskNotifyGive(task);
}

// Initializes the devices and handles the clock, weather and serial console in one task.
void rtc_oled_run(void)
{
    i2c_master_bus_handle_t bus = NULL;
    i2c_master_dev_handle_t device = NULL;
    esp_err_t result = initialize_rtc(&bus, &device);
    if (result != ESP_OK)
    {
        ESP_LOGE(TAG, "RTC initialization failed: %s", esp_err_to_name(result));
        return;
    }

    esp_lcd_panel_handle_t display = NULL;
    result = ssd1306_init(bus, OLED_ADDRESS, &display);
    if (result == ESP_OK)
    {
        ESP_LOGI(TAG, "SSD1306 initialized at 0x%02X (128x64)", OLED_ADDRESS);
    }
    else
    {
        ESP_LOGW(TAG, "SSD1306 initialization failed: %s", esp_err_to_name(result));
    }

    bme280_esp_t sensor;
    result = bme280_esp_init(bus, &sensor);
    const bool weather_available = result == ESP_OK;
    if (weather_available)
    {
        ESP_LOGI(TAG, "BME280 initialized at 0x%02X", sensor.address);
    }
    else
    {
        ESP_LOGW(TAG, "BME280 initialization failed: %s", esp_err_to_name(result));
    }

    rtc_console_init();

    const esp_timer_create_args_t timer_args =
    {
        .callback = wake_clock_task,
        .arg = xTaskGetCurrentTaskHandle(),
        .name = "rtc_oled",
    };
    esp_timer_handle_t timer;
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer, LOOP_WAKE_US));

    oled_display_values_t values =
    {
        .time = "--:--:--",
        .date = "--- --.--.----",
        .temperature = "T: --",
        .humidity = "RH: --",
        .pressure = "P: --",
    };
    clock_update_t clock = {.last_second = 60};
    int64_t next_weather_us = 0;
    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        rtc_console_poll(device);

        const int64_t now_us = esp_timer_get_time();
        bool changed = update_clock(device, now_us, &clock, &values);
        if (weather_available && now_us >= next_weather_us)
        {
            next_weather_us = now_us + WEATHER_POLL_US;
            const bool weather_changed = update_weather(&sensor, &values);
            changed = changed || weather_changed;
        }

        if (changed)
        {
            publish_values(display, &values);
        }
    }
}
