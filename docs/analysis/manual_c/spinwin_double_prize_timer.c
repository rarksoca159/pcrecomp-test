#include "spinwin_double_prize_timer.h"

#include <stddef.h>

SpinWinDoublePrizeTimerResult spinwin_double_prize_timer_step(
    SpinWinDoublePrizeTimerState *state)
{
    SpinWinDoublePrizeTimerResult result = {
        SPINWIN_DOUBLE_PRIZE_TIMER_NO_CHANGE,
        0U,
        0U,
        0U
    };
    uint32_t phase;

    if (state == NULL) {
        return result;
    }

    if (state->active_gate_8eace0 == 0U) {
        result.kind = SPINWIN_DOUBLE_PRIZE_TIMER_GATE_CLOSED;
        return result;
    }

    if (state->delay_8eac38 > 0) {
        --state->delay_8eac38;
        result.kind = SPINWIN_DOUBLE_PRIZE_TIMER_DELAY_TICK;
        return result;
    }

    if (state->countdown_8ea7a8 <= 0) {
        result.kind = SPINWIN_DOUBLE_PRIZE_TIMER_OTHER_PATH;
        return result;
    }

    --state->countdown_8ea7a8;
    result.wrote_multiplier_flag = 1U;

    if (state->countdown_8ea7a8 <= 320) {
        state->multiplier_flag_8ea7c0 = 0U;
    } else {
        phase = (uint32_t)state->countdown_8ea7a8 & UINT32_C(0x3F);
        state->multiplier_flag_8ea7c0 =
            phase > UINT32_C(32) ? UINT32_MAX : 0U;
    }

    result.kind = SPINWIN_DOUBLE_PRIZE_TIMER_COUNTDOWN_TICK;

    if (state->countdown_8ea7a8 == 320) {
        state->value_8ead08 *= UINT32_C(2);
        result.kind = SPINWIN_DOUBLE_PRIZE_TIMER_BONUS_DOUBLED;
        result.helper_object_global_address = UINT32_C(0x004259B4);
        result.doubled_value_8ead08 = 1U;
    }

    return result;
}
