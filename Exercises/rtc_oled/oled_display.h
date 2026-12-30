#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include "driver/i2c_master.h"
#include "esp_lcd_types.h"

#define OLED_ADDRESS 0x3C

esp_err_t oled_display_init(i2c_master_bus_handle_t bus, esp_lcd_panel_handle_t *panel);
esp_err_t oled_display_show(esp_lcd_panel_handle_t panel, const char *time, const char *date);

#endif
