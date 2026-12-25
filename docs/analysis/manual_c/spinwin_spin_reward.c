#include "spinwin_spin_reward.h"

#include <string.h>

static int32_t add_i32_wrapping(int32_t value, int32_t amount)
{
    uint32_t bits;

    memcpy(&bits, &value, sizeof(bits));
    bits += (uint32_t)amount;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

SpinWinSpinRewardResult spinwin_spin_reward_step(
    SpinWinSpinRewardState *state,
    int32_t event,
    int32_t transient_selector,
    int32_t progress_8ed618)
{
    SpinWinSpinRewardResult result = {
        SPINWIN_SPIN_REWARD_MESSAGE_NONE,
        0U,
        0U
    };

    if (state == NULL) {
        return result;
    }

    if (event == SPINWIN_SPIN_REWARD_EVENT_INITIALIZE) {
        state->object_value_7c = (float)transient_selector;
        result.wrote_object_value_7c = 1U;

        switch (transient_selector) {
        case 0:
            state->value_41f5a4 =
                add_i32_wrapping(state->value_41f5a4, 1);
            state->value_8ead34 =
                add_i32_wrapping(state->value_8ead34, -1);
            result.message = SPINWIN_SPIN_REWARD_MESSAGE_EXTRA_SPIN;
            break;

        case 1:
            state->value_8ead34 =
                add_i32_wrapping(state->value_8ead34, -2);
            state->value_41f5a4 =
                add_i32_wrapping(state->value_41f5a4, 2);
            result.message = SPINWIN_SPIN_REWARD_MESSAGE_TWO_EXTRA_SPINS;
            break;

        case 2:
            state->value_41f5a4 =
                add_i32_wrapping(state->value_41f5a4, -1);
            result.message = SPINWIN_SPIN_REWARD_MESSAGE_LOST_SPIN;
            break;

        default:
            break;
        }

        if (state->value_8ead34 < 0) {
            state->value_8ead34 = 0;
        }
    } else if (event == SPINWIN_SPIN_REWARD_EVENT_UPDATE &&
               progress_8ed618 == 400) {
        state->value_8ead38 = -1;
        result.message = SPINWIN_SPIN_REWARD_MESSAGE_SPIN_LABEL;
        result.wrote_value_8ead38 = 1U;
    }

    return result;
}
