#include "ldr_light.h"

_Static_assert(LDR_SMA_WINDOW > 0, "SMA window must not be empty");
_Static_assert(LDR_LED_ON_BELOW < LDR_LED_OFF_ABOVE, "Invalid hysteresis");
_Static_assert(LDR_LED_OFF_ABOVE <= 4095, "Threshold exceeds 12-bit ADC range");

void ldr_light_init(ldr_light_t *light)
{
    *light = (ldr_light_t)
    {
        0
    };
}

bool ldr_light_update(ldr_light_t *light, uint16_t raw)
{
    if (light->count == LDR_SMA_WINDOW)
    {
        light->sum -= light->samples[light->index];
    }
    else
    {
        ++light->count;
    }
    light->samples[light->index] = raw;
    light->sum += raw;
    light->index = (light->index + 1) % LDR_SMA_WINDOW;

    light->average = (uint16_t)(light->sum / light->count);

    if (!light->led_on && light->average < LDR_LED_ON_BELOW)
    {
        light->led_on = true;
    }
    else if (light->led_on && light->average > LDR_LED_OFF_ABOVE)
    {
        light->led_on = false;
    }
    return light->led_on;
}
