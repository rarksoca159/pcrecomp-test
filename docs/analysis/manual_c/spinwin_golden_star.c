#include "spinwin_golden_star.h"

#include <stddef.h>
#include <string.h>

SpinWinGoldenStarStatus spinwin_golden_star_init(
    SpinWinGoldenStarState *state,
    double random_unit,
    double target_scale)
{
    double scaled_target;

    if (state == NULL) {
        return SPINWIN_GOLDEN_STAR_INVALID_ARGUMENT;
    }

    if (!(random_unit >= 0.0 && random_unit < 1.0) ||
        !(target_scale > 0.0 && target_scale <=
          (double)SPINWIN_GOLDEN_STAR_DOORS)) {
        return SPINWIN_GOLDEN_STAR_INVALID_RANDOM;
    }

    scaled_target = random_unit * target_scale;
    if (!(scaled_target >= 0.0 &&
          scaled_target < (double)SPINWIN_GOLDEN_STAR_DOORS)) {
        return SPINWIN_GOLDEN_STAR_INVALID_RANDOM;
    }

    memset(state, 0, sizeof(*state));
    state->target_index = (uint32_t)scaled_target;
    return SPINWIN_GOLDEN_STAR_OK;
}

SpinWinGoldenStarPickResult spinwin_golden_star_pick(
    SpinWinGoldenStarState *state,
    uint32_t door_index)
{
    if (state == NULL) {
        return SPINWIN_GOLDEN_STAR_PICK_INVALID_ARGUMENT;
    }

    if (door_index >= SPINWIN_GOLDEN_STAR_DOORS) {
        return SPINWIN_GOLDEN_STAR_PICK_OUT_OF_RANGE;
    }

    if (state->won != 0U || state->finished != 0U) {
        return SPINWIN_GOLDEN_STAR_PICK_ALREADY_RESOLVED;
    }

    if (state->picked[door_index] != 0U) {
        return SPINWIN_GOLDEN_STAR_PICK_ALREADY_REVEALED;
    }

    state->picked[door_index] = 1U;
    if (door_index == state->target_index) {
        state->won = 1U;
        return SPINWIN_GOLDEN_STAR_PICK_FOUND;
    }

    return SPINWIN_GOLDEN_STAR_PICK_WRONG;
}

SpinWinGoldenStarUpdateResult spinwin_golden_star_update(
    SpinWinGoldenStarState *state,
    uint32_t *bonus_credits,
    uint32_t *awarded_credits)
{
    uint32_t i;

    if (state == NULL || bonus_credits == NULL ||
        awarded_credits == NULL) {
        return SPINWIN_GOLDEN_STAR_UPDATE_INVALID;
    }

    *awarded_credits = 0U;

    if (state->finished != 0U) {
        return SPINWIN_GOLDEN_STAR_UPDATE_ALREADY_COMPLETED;
    }

    if (state->won == 0U) {
        return SPINWIN_GOLDEN_STAR_UPDATE_IDLE;
    }

    for (i = 0U; i < SPINWIN_GOLDEN_STAR_DOORS; ++i) {
        if (state->picked[i] == 0U &&
            state->bonus_revealed[i] == 0U) {
            state->bonus_revealed[i] = 1U;
            *awarded_credits = SPINWIN_GOLDEN_STAR_CREDITS_PER_DOOR;
            *bonus_credits += *awarded_credits;
            return SPINWIN_GOLDEN_STAR_UPDATE_DOOR_REVEALED;
        }
    }

    state->won = 0U;
    state->finished = 1U;
    return SPINWIN_GOLDEN_STAR_UPDATE_COMPLETED;
}

uint32_t spinwin_golden_star_remaining_covered(
    const SpinWinGoldenStarState *state)
{
    uint32_t i;
    uint32_t remaining = 0U;

    if (state == NULL) {
        return 0U;
    }

    for (i = 0U; i < SPINWIN_GOLDEN_STAR_DOORS; ++i) {
        if (state->picked[i] == 0U &&
            state->bonus_revealed[i] == 0U) {
            ++remaining;
        }
    }

    return remaining;
}
