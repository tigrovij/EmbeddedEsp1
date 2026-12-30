#include "oled_display.h"

#include <stdint.h>
#include <string.h>

#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"

static const char *TAG = "oled_display";

enum
{
    WIDTH = 128,
    HEIGHT = 64,
    PAGE_HEIGHT = 8,
    GLYPH_WIDTH = 5,
    GLYPH_HEIGHT = 7,
};

static uint8_t pixels[WIDTH * HEIGHT / PAGE_HEIGHT];

// Only the characters used by HH:MM:SS and EEE DD.MM.YYYY.
static const uint8_t glyphs[128][GLYPH_HEIGHT] =
{
    ['0'] = {14, 17, 17, 17, 17, 17, 14},
    ['1'] = {4, 12, 4, 4, 4, 4, 14},
    ['2'] = {14, 17, 1, 2, 4, 8, 31},
    ['3'] = {30, 1, 1, 14, 1, 1, 30},
    ['4'] = {2, 6, 10, 18, 31, 2, 2},
    ['5'] = {31, 16, 16, 30, 1, 1, 30},
    ['6'] = {14, 16, 16, 30, 17, 17, 14},
    ['7'] = {31, 1, 2, 4, 8, 8, 8},
    ['8'] = {14, 17, 17, 14, 17, 17, 14},
    ['9'] = {14, 17, 17, 15, 1, 1, 14},
    [':'] = {0, 0, 4, 0, 0, 4, 0},
    ['.'] = {0, 0, 0, 0, 0, 0, 4},
    ['F'] = {31, 16, 16, 30, 16, 16, 16},
    ['M'] = {17, 27, 21, 21, 17, 17, 17},
    ['S'] = {15, 16, 16, 14, 1, 1, 30},
    ['T'] = {31, 4, 4, 4, 4, 4, 4},
    ['W'] = {17, 17, 17, 21, 21, 27, 17},
    ['a'] = {0, 0, 14, 1, 15, 17, 15},
    ['d'] = {1, 1, 15, 17, 17, 17, 15},
    ['e'] = {0, 0, 14, 17, 31, 16, 15},
    ['h'] = {16, 16, 30, 17, 17, 17, 17},
    ['i'] = {4, 0, 12, 4, 4, 4, 14},
    ['n'] = {0, 0, 30, 17, 17, 17, 17},
    ['o'] = {0, 0, 14, 17, 17, 17, 14},
    ['r'] = {0, 0, 22, 25, 16, 16, 16},
    ['t'] = {8, 8, 30, 8, 8, 9, 6},
    ['u'] = {0, 0, 17, 17, 17, 17, 15},
};

static void draw_centered_text(const char *text, unsigned y, unsigned scale_x, unsigned scale_y)
{
    const unsigned advance = (GLYPH_WIDTH + 1) * scale_x;
    const unsigned length = strlen(text);
    const unsigned width = length * advance - scale_x;
    unsigned x = (WIDTH - width) / 2;
    for (unsigned index = 0; index < length; ++index)
    {
        const unsigned character = (unsigned char)text[index];
        const uint8_t *glyph = glyphs[character < 128 ? character : ' '];
        for (unsigned row = 0; row < GLYPH_HEIGHT; ++row)
        {
            for (unsigned column = 0; column < GLYPH_WIDTH; ++column)
            {
                if ((glyph[row] & (1U << (GLYPH_WIDTH - 1 - column))) == 0)
                {
                    continue;
                }

                const unsigned left = x + column * scale_x;
                const unsigned top = y + row * scale_y;
                for (unsigned py = top; py < top + scale_y; ++py)
                {
                    for (unsigned px = left; px < left + scale_x; ++px)
                    {
                        pixels[(py / PAGE_HEIGHT) * WIDTH + px] |= 1U << (py % PAGE_HEIGHT);
                    }
                }
            }
        }
        x += advance;
    }
}

esp_err_t oled_display_init(i2c_master_bus_handle_t bus, esp_lcd_panel_handle_t *panel)
{
    const esp_lcd_panel_io_i2c_config_t io_config =
    {
        .dev_addr = OLED_ADDRESS,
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
    ESP_GOTO_ON_ERROR(esp_lcd_panel_draw_bitmap(display, 0, 0, WIDTH, HEIGHT, pixels), cleanup, TAG, "Panel clear failed");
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

esp_err_t oled_display_show(esp_lcd_panel_handle_t panel, const char *time, const char *date)
{
    if (strlen(time) != 8 || strlen(date) != 14)
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(pixels, 0, sizeof(pixels));
    draw_centered_text(time, 11, 2, 3);
    draw_centered_text(date, 40, 1, 2);
    return esp_lcd_panel_draw_bitmap(panel, 0, 0, WIDTH, HEIGHT, pixels);
}
