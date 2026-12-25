#include "spinwin_double_prize.h"

#include <stddef.h>

SpinWinDoublePrizeResult spinwin_double_prize_step(
    SpinWinDoublePrizeState *state,
    int32_t event,
    int32_t progress_8ed618)
{
    SpinWinDoublePrizeResult result = {
        SPINWIN_DOUBLE_PRIZE_MESSAGE_NONE,
        0U,
        0U,
        0U,
        0U,
        0U
    };

    if (state == NULL) {
        return result;
    }

    if (event == SPINWIN_DOUBLE_PRIZE_EVENT_INITIALIZE) {
        result.helper_object_global_address = UINT32_C(0x004259F8);

        if (state->multiplier_flag_8ea7c0 == 0U) {
            state->multiplier_flag_8ea7c0 = UINT32_MAX;
            result.message = SPINWIN_DOUBLE_PRIZE_MESSAGE_AWARDED;
            result.message_address = UINT32_C(0x00423F8C);
            result.wrote_multiplier_flag = 1U;
        } else {
            result.message =
                SPINWIN_DOUBLE_PRIZE_MESSAGE_ALREADY_OWNED;
            result.message_address = UINT32_C(0x00423F3C);
            state->marker_8ead38 = -1;
            result.wrote_marker = 1U;

            if (state->fortune_spin_count_8ead34 > 0) {
                --state->fortune_spin_count_8ead34;
                result.decremented_fortune_spin_count = 1U;
            }
        }
    } else if (event == SPINWIN_DOUBLE_PRIZE_EVENT_UPDATE &&
               progress_8ed618 == 400) {
        result.message = SPINWIN_DOUBLE_PRIZE_MESSAGE_SPIN_LABEL;
        result.message_address = UINT32_C(0x00423A38);
    }

    return result;
}
