#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_lcd_types.h"

#define SSD1306_WIDTH 128
#define SSD1306_HEIGHT 64

// Initialize a 128x64 OLED on an existing bus and return its esp_lcd panel.
esp_err_t ssd1306_init(i2c_master_bus_handle_t bus, uint8_t address, esp_lcd_panel_handle_t *panel);

#endif
