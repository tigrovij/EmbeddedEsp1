#ifndef LDR_LIGHT_H
#define LDR_LIGHT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LDR_SMA_WINDOW 8
#define LDR_LED_ON_BELOW 1600
#define LDR_LED_OFF_ABOVE 2200

typedef struct
{
    uint16_t samples[LDR_SMA_WINDOW];
    uint32_t sum;
    size_t index;
    size_t count;
    uint16_t average;
    bool led_on;
} ldr_light_t;

void ldr_light_init(ldr_light_t *light);
bool ldr_light_update(ldr_light_t *light, uint16_t raw);

#endif
