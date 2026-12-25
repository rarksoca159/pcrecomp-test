#include "spinwin_bonus_prize_pick.h"

#include <stddef.h>

SpinWinBonusPrizeResult spinwin_bonus_prize_pick_step(
    SpinWinBonusPrizeState *state,
    int32_t event,
    int32_t transient_selector,
    int32_t progress_8ed618)
{
    SpinWinBonusPrizeResult result = {
        SPINWIN_BONUS_PRIZE_MESSAGE_NONE,
        0U,
        0U,
        0U,
        0U
    };

    if (state == NULL) {
        return result;
    }

    if (event == SPINWIN_BONUS_PRIZE_EVENT_INITIALIZE) {
        state->object_value_7c = (float)transient_selector;
        result.wrote_object_value_7c = 1U;

        switch (transient_selector) {
        case 0:
            result.message = SPINWIN_BONUS_PRIZE_MESSAGE_100_CREDITS;
            result.message_address = UINT32_C(0x00423F20);
            result.refresh_global_address = UINT32_C(0x008EA5D0);
            result.credits_awarded = 100U;
            break;

        case 1:
            result.message = SPINWIN_BONUS_PRIZE_MESSAGE_250_CREDITS;
            result.message_address = UINT32_C(0x00423F04);
            result.refresh_global_address = UINT32_C(0x008EA5D0);
            result.credits_awarded = 250U;
            break;

        case 2:
            result.message = SPINWIN_BONUS_PRIZE_MESSAGE_500_CREDITS;
            result.message_address = UINT32_C(0x00423EE8);
            result.refresh_global_address = UINT32_C(0x008EA5F0);
            result.credits_awarded = 500U;
            break;

        case 3:
            result.message = SPINWIN_BONUS_PRIZE_MESSAGE_750_CREDITS;
            result.message_address = UINT32_C(0x00423ECC);
            result.refresh_global_address = UINT32_C(0x008EA5E0);
            result.credits_awarded = 750U;
            break;

        default:
            break;
        }

        state->value_8eac4c += result.credits_awarded;
    } else if (event == SPINWIN_BONUS_PRIZE_EVENT_UPDATE &&
               progress_8ed618 == 500) {
        result.message = SPINWIN_BONUS_PRIZE_MESSAGE_SPIN_LABEL;
        result.message_address = UINT32_C(0x00423A38);
    }

    return result;
}
