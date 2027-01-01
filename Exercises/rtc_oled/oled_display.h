#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include "esp_lcd_types.h"
#include "esp_err.h"

esp_err_t oled_display_show(esp_lcd_panel_handle_t panel, const char *time, const char *date);

#endif
