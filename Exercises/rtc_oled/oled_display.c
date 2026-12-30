#include "oled_display.h"

#include <stdint.h>
#include <string.h>

#include "esp_lcd_panel_ops.h"
#include "ssd1306.h"

enum
{
    PAGE_HEIGHT = 8,
    GLYPH_WIDTH = 5,
    GLYPH_HEIGHT = 7,
};

static uint8_t pixels[SSD1306_WIDTH * SSD1306_HEIGHT / PAGE_HEIGHT];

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

// Draws scaled, horizontally centered text into the OLED framebuffer at the given row.
static void draw_centered_text(const char *text, unsigned y, unsigned scale_x, unsigned scale_y)
{
    const unsigned advance = (GLYPH_WIDTH + 1) * scale_x;
    const unsigned length = strlen(text);
    const unsigned width = length * advance - scale_x;
    unsigned x = (SSD1306_WIDTH - width) / 2;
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
                        pixels[(py / PAGE_HEIGHT) * SSD1306_WIDTH + px] |= 1U << (py % PAGE_HEIGHT);
                    }
                }
            }
        }
        x += advance;
    }
}

// Renders the formatted time and date and sends the complete frame to the OLED.
esp_err_t oled_display_show(esp_lcd_panel_handle_t panel, const char *time, const char *date)
{
    if (strlen(time) != 8 || strlen(date) != 14)
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(pixels, 0, sizeof(pixels));
    draw_centered_text(time, 11, 2, 3);
    draw_centered_text(date, 40, 1, 2);
    return esp_lcd_panel_draw_bitmap(panel, 0, 0, SSD1306_WIDTH, SSD1306_HEIGHT, pixels);
}
