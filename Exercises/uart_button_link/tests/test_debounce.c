#include "uart_link_logic.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    button_debounce_t button = {0};
    assert(!button_debounce_pressed(&button, true, 10U));
    assert(!button_debounce_pressed(&button, false, 15U));
    assert(!button_debounce_pressed(&button, true, 20U));
    assert(!button_debounce_pressed(&button, true, 49U));
    assert(button_debounce_pressed(&button, true, 50U));
    assert(!button_debounce_pressed(&button, true, 10000U));

    /* A short release bounce must not produce another press. */
    assert(!button_debounce_pressed(&button, false, 10010U));
    assert(!button_debounce_pressed(&button, true, 10015U));
    assert(!button_debounce_pressed(&button, true, 10050U));
    assert(!button_debounce_pressed(&button, false, 10060U));
    assert(!button_debounce_pressed(&button, false, 10090U));
    assert(!button_debounce_pressed(&button, true, 10100U));
    assert(button_debounce_pressed(&button, true, 10130U));

    /* A held button at startup counts as one press after debounce. */
    button = (button_debounce_t){0};
    assert(!button_debounce_pressed(&button, true, 0U));
    assert(!button_debounce_pressed(&button, true, 29U));
    assert(button_debounce_pressed(&button, true, 30U));
    assert(!button_debounce_pressed(&button, true, 100U));
    assert(!button_debounce_pressed(&button, false, 110U));
    assert(!button_debounce_pressed(&button, false, 140U));
    assert(!button_debounce_pressed(&button, true, 150U));
    assert(button_debounce_pressed(&button, true, 180U));

    /* HAL_GetTick and the ESP millisecond counter both wrap at UINT32_MAX. */
    button = (button_debounce_t){0};
    assert(!button_debounce_pressed(&button, true, UINT32_MAX - 10U));
    assert(!button_debounce_pressed(&button, true, 18U));
    assert(button_debounce_pressed(&button, true, 19U));
    assert(!button_debounce_pressed(&button, true, 20U));

    assert(UART_LINK_TOGGLE_COMMAND == 0x54U);
    puts("Button debounce tests passed.");
    return 0;
}
