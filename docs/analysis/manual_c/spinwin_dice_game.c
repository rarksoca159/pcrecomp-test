#include "spinwin_dice_game.h"

#include <math.h>
#include <stddef.h>

SpinWinDiceResult spinwin_dice_start_speed(
    double random_unit,
    float *speed)
{
    if (speed == NULL) {
        return SPINWIN_DICE_INVALID_ARGUMENT;
    }
    if (!isfinite(random_unit) || random_unit < 0.0 || random_unit >= 1.0) {
        return SPINWIN_DICE_INVALID_VALUE;
    }

    *speed = (float)(random_unit * 0.03 + 0.05);
    return SPINWIN_DICE_OK;
}

SpinWinDiceResult spinwin_dice_face_award(
    uint32_t die_index,
    uint32_t face,
    uint32_t *award)
{
    if (award == NULL) {
        return SPINWIN_DICE_INVALID_ARGUMENT;
    }
    if (die_index >= SPINWIN_DICE_COUNT ||
        face == 0U || face > SPINWIN_DICE_FACE_COUNT) {
        return SPINWIN_DICE_OUT_OF_RANGE;
    }

    *award = SPINWIN_DICE_REWARD_PER_FACE * face * (die_index + 1U);
    return SPINWIN_DICE_OK;
}

SpinWinDiceResult spinwin_dice_step(
    SpinWinDieState *die,
    uint32_t die_index,
    uint32_t *award)
{
    float next_speed;
    uint32_t face;
    SpinWinDiceResult result;

    if (die == NULL || award == NULL) {
        return SPINWIN_DICE_INVALID_ARGUMENT;
    }
    if (die_index >= SPINWIN_DICE_COUNT) {
        return SPINWIN_DICE_OUT_OF_RANGE;
    }
    if (!isfinite(die->phase) || !isfinite(die->speed) ||
        die->phase < 0.0F || die->phase >= 6.0F || die->speed < 0.0F) {
        return SPINWIN_DICE_INVALID_VALUE;
    }

    *award = 0U;
    if (die->stopped) {
        return SPINWIN_DICE_OK;
    }

    die->phase += die->speed;
    if (die->phase >= 6.0F) {
        die->phase -= 6.0F;
    }

    next_speed = die->speed * SPINWIN_DICE_SPEED_DAMPING;
    die->speed = next_speed;
    if (next_speed >= 0.0F && next_speed < SPINWIN_DICE_STOP_SPEED) {
        face = (uint32_t)trunc((double)(die->phase + 1.0F));
        if (face == 0U || face > SPINWIN_DICE_FACE_COUNT) {
            return SPINWIN_DICE_INVALID_VALUE;
        }

        result = spinwin_dice_face_award(die_index, face, award);
        if (result != SPINWIN_DICE_OK) {
            return result;
        }
        die->face = (uint8_t)face;
        die->speed = 0.0F;
        die->stopped = true;
    }

    return SPINWIN_DICE_OK;
}
