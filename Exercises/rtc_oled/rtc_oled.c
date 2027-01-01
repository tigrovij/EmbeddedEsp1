#include "rtc_oled.h"

#include <stdio.h>

#include "ds1307.h"
#include "esp_log.h"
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

// Initializes the clock and display, then shows and logs each new RTC second.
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

    static const char *const weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    rtc_console_init();

    // Sample faster than the RTC ticks so the serial output follows each change.
    unsigned last_second = 60;
    while (true)
    {
        rtc_console_poll(device);

        unsigned poll_interval_ms = 100;
        ds1307_datetime_t datetime;
        result = ds1307_read_datetime(device, &datetime);
        if (result != ESP_OK)
        {
            ESP_LOGW(TAG, "DS1307 read failed: %s", esp_err_to_name(result));
            poll_interval_ms = 1000;
        }
        else if (datetime.halted)
        {
            result = ds1307_resume(device, datetime.seconds);
            if (result == ESP_OK)
            {
                ESP_LOGI(TAG, "DS1307 oscillator started (CH cleared)");
            }
            else
            {
                ESP_LOGW(TAG, "DS1307 oscillator start failed: %s", esp_err_to_name(result));
                poll_interval_ms = 1000;
            }
        }
        else if (datetime.seconds != last_second)
        {
            last_second = datetime.seconds;
            char time[12];
            char date[18];
            snprintf(time, sizeof(time), "%02u:%02u:%02u",
                     datetime.hours, datetime.minutes, datetime.seconds);
            snprintf(date, sizeof(date), "%s %02u.%02u.%04u",
                     weekdays[datetime.weekday - 1], datetime.day, datetime.month, datetime.year);
            ESP_LOGI(TAG, "%s  %s", time, date);
            if (display != NULL)
            {
                result = oled_display_show(display, time, date);
                if (result != ESP_OK)
                {
                    ESP_LOGW(TAG, "OLED update failed: %s", esp_err_to_name(result));
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(poll_interval_ms));
    }
}
