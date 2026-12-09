#ifndef UART_LINK_LOGIC_H
#define UART_LINK_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

#define UART_LINK_TOGGLE_COMMAND ((uint8_t)'T')
#define BUTTON_DEBOUNCE_MS 30U

typedef struct
{
    bool raw_pressed;
    bool stable_pressed;
    uint32_t changed_at;
} button_debounce_t;

/* Return true once per debounced press. */
static inline bool button_debounce_pressed(button_debounce_t *button,
                                           bool pressed, uint32_t now)
{
    if (pressed != button->raw_pressed)
    {
        button->raw_pressed = pressed;
        button->changed_at = now;
    }
    if (pressed != button->stable_pressed
        && (uint32_t)(now - button->changed_at) >= BUTTON_DEBOUNCE_MS)
    {
        button->stable_pressed = pressed;
        return pressed;
    }
    return false;
}

#endif
