#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include "esp_lcd_types.h"
#include "esp_err.h"

typedef struct
{
    char time[12];
    char date[18];
    char temperature[24];
    char humidity[16];
    char pressure[20];
} oled_display_values_t;

esp_err_t oled_display_show(esp_lcd_panel_handle_t panel, const oled_display_values_t *values);

#endif
