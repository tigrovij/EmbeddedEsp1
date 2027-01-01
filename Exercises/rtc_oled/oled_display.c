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
    DEGREE_GLYPH = 127,
};

static uint8_t pixels[SSD1306_WIDTH * SSD1306_HEIGHT / PAGE_HEIGHT];

// Characters used in the date, time and weather labels.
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
    ['-'] = {0, 0, 0, 14, 0, 0, 0},
    ['%'] = {25, 25, 2, 4, 8, 19, 19},
    ['C'] = {14, 17, 16, 16, 16, 17, 14},
    ['H'] = {17, 17, 17, 31, 17, 17, 17},
    ['P'] = {30, 17, 17, 30, 16, 16, 16},
    ['R'] = {30, 17, 17, 30, 20, 18, 17},
    ['p'] = {0, 0, 30, 17, 30, 16, 16},
    [DEGREE_GLYPH] = {6, 9, 9, 6, 0, 0, 0},
};

// Reads one glyph, treating the UTF-8 degree symbol as a single character.
static unsigned read_glyph(const unsigned char **text)
{
    const unsigned char *cursor = *text;
    const unsigned character = cursor[0];
    if (character == 0xC2 && cursor[1] == 0xB0)
    {
        *text = cursor + 2;
        return DEGREE_GLYPH;
    }

    *text = cursor + 1;
    return character < 128 ? character : ' ';
}

// Draws scaled, horizontally centered text into the OLED framebuffer at the given row.
static void draw_centered_text(const char *text, unsigned y, unsigned scale)
{
    const unsigned advance = (GLYPH_WIDTH + 1) * scale;
    const unsigned char *cursor = (const unsigned char *)text;
    unsigned length = 0;
    while (*cursor != '\0')
    {
        read_glyph(&cursor);
        ++length;
    }
    if (length == 0 || length > (SSD1306_WIDTH + scale) / advance)
    {
        return;
    }

    const unsigned width = length * advance - scale;
    unsigned x = (SSD1306_WIDTH - width) / 2;
    cursor = (const unsigned char *)text;
    while (*cursor != '\0')
    {
        const uint8_t *glyph = glyphs[read_glyph(&cursor)];
        for (unsigned row = 0; row < GLYPH_HEIGHT; ++row)
        {
            for (unsigned column = 0; column < GLYPH_WIDTH; ++column)
            {
                if ((glyph[row] & (1U << (GLYPH_WIDTH - 1 - column))) == 0)
                {
                    continue;
                }

                const unsigned left = x + column * scale;
                const unsigned top = y + row * scale;
                for (unsigned py = top; py < top + scale; ++py)
                {
                    for (unsigned px = left; px < left + scale; ++px)
                    {
                        pixels[(py / PAGE_HEIGHT) * SSD1306_WIDTH + px] |= 1U << (py % PAGE_HEIGHT);
                    }
                }
            }
        }
        x += advance;
    }
}

// Renders both clock rows and the three weather rows into one OLED frame.
esp_err_t oled_display_show(esp_lcd_panel_handle_t panel, const oled_display_values_t *values)
{
    memset(pixels, 0, sizeof(pixels));
    draw_centered_text(values->time, 1, 2);
    draw_centered_text(values->date, 18, 1);
    draw_centered_text(values->temperature, 29, 1);
    draw_centered_text(values->humidity, 40, 1);
    draw_centered_text(values->pressure, 51, 1);
    return esp_lcd_panel_draw_bitmap(panel, 0, 0, SSD1306_WIDTH, SSD1306_HEIGHT, pixels);
}
