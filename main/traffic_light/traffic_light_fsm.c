#include "traffic_light_fsm.h"

// Значення зменшені порівняно з реальними ПДР, для наглядності
#define GREEN_US         10000000LL
#define GREEN_BLINK_US    3000000LL
#define YELLOW_US         3000000LL
#define RED_US           10000000LL
#define RED_YELLOW_US     2000000LL
#define BLINK_HALF_US      500000LL

static const int64_t state_duration_us[TRAFFIC_STATE_COUNT] =
{
    [TRAFFIC_GREEN] = GREEN_US,
    [TRAFFIC_GREEN_BLINK] = GREEN_BLINK_US,
    [TRAFFIC_YELLOW] = YELLOW_US,
    [TRAFFIC_RED] = RED_US,
    [TRAFFIC_RED_YELLOW] = RED_YELLOW_US,
};

void traffic_light_fsm_init(traffic_light_fsm_t *fsm, int64_t now_us)
{
    fsm->state = TRAFFIC_GREEN;
    fsm->state_started_us = now_us;
}

bool traffic_light_fsm_poll(traffic_light_fsm_t *fsm, int64_t now_us)
{
    if (now_us - fsm->state_started_us < state_duration_us[fsm->state])
    {
        return false;
    }

    // Порядок enum відповідає циклу сигналів. Після RED_YELLOW — GREEN
    fsm->state = (traffic_light_state_t)((fsm->state + 1) % TRAFFIC_STATE_COUNT);
    // Починаємо від фактичного переходу: запізніле опитування не пропускає фаз.
    fsm->state_started_us = now_us;
    return true;
}

traffic_light_outputs_t traffic_light_fsm_outputs(
    const traffic_light_fsm_t *fsm, int64_t now_us)
{
    traffic_light_outputs_t outputs =
    {
        0
    };

    switch (fsm->state)
    {
    case TRAFFIC_GREEN:
        outputs.green = true;
        break;
    case TRAFFIC_GREEN_BLINK:
        // Відлік від входу в стан: 500 мс світиться, 500 мс вимкнений
        outputs.green = ((now_us - fsm->state_started_us) / BLINK_HALF_US) % 2 == 0;
        break;
    case TRAFFIC_YELLOW:
        outputs.yellow = true;
        break;
    case TRAFFIC_RED:
        outputs.red = true;
        break;
    case TRAFFIC_RED_YELLOW:
        outputs.red = true;
        outputs.yellow = true;
        break;
    case TRAFFIC_STATE_COUNT:
        break;
    }

    return outputs;
}
