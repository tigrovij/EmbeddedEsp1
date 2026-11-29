#ifndef TRAFFIC_LIGHT_FSM_H
#define TRAFFIC_LIGHT_FSM_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    TRAFFIC_GREEN,
    TRAFFIC_GREEN_BLINK,
    TRAFFIC_YELLOW,
    TRAFFIC_RED,
    TRAFFIC_RED_YELLOW,
    TRAFFIC_STATE_COUNT,
} traffic_light_state_t;

typedef struct
{
    traffic_light_state_t state;
    int64_t state_started_us;
} traffic_light_fsm_t;

typedef struct
{
    bool red;
    bool yellow;
    bool green;
} traffic_light_outputs_t;

// Init starts with green. Supply monotonic timestamps in microseconds
void traffic_light_fsm_init(traffic_light_fsm_t *fsm, int64_t now_us);

// Advance by at most one state; return true on a state change
bool traffic_light_fsm_poll(traffic_light_fsm_t *fsm, int64_t now_us);
traffic_light_outputs_t traffic_light_fsm_outputs(
    const traffic_light_fsm_t *fsm, int64_t now_us);

#endif
