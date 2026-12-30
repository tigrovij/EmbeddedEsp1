#include "ssd1306.h"

#include <stddef.h>

#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"

static const char *TAG = "ssd1306";
static const uint8_t blank_frame[SSD1306_WIDTH * SSD1306_HEIGHT / 8] = {0};

esp_err_t ssd1306_init(i2c_master_bus_handle_t bus, uint8_t address, esp_lcd_panel_handle_t *panel)
{
    const esp_lcd_panel_io_i2c_config_t io_config =
    {
        .dev_addr = address,
        .scl_speed_hz = 100000,
        .control_phase_bytes = 1,
        .dc_bit_offset = 6,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .transaction_timeout_ms = 200,
    };
    const esp_lcd_panel_dev_config_t panel_config =
    {
        .reset_gpio_num = GPIO_NUM_NC,
        .bits_per_pixel = 1,
    };

    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_handle_t display = NULL;
    esp_err_t ret = ESP_OK;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(bus, &io_config, &io), TAG, "I2C setup failed");
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_ssd1306(io, &panel_config, &display), cleanup, TAG, "Panel creation failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(display), cleanup, TAG, "Panel setup failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_mirror(display, true, true), cleanup, TAG, "Panel orientation failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_invert_color(display, false), cleanup, TAG, "Panel color mode failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_draw_bitmap(display, 0, 0, SSD1306_WIDTH, SSD1306_HEIGHT, blank_frame), cleanup, TAG, "Panel clear failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_disp_on_off(display, true), cleanup, TAG, "Panel power on failed");

    *panel = display;
    return ESP_OK;

cleanup:
    if (display != NULL)
    {
        esp_lcd_panel_del(display);
    }
    esp_lcd_panel_io_del(io);
    return ret;
}
