#include "spinwin_matching_doors.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

static int valid_random(double value)
{
    return isfinite(value) && value >= 0.0 && value < 1.0;
}

SpinWinMatchingDoorsStatus spinwin_matching_doors_init(
    SpinWinMatchingDoorsState *state,
    uint32_t mode,
    const double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT])
{
    uint32_t i;
    uint32_t swap;

    if (state == NULL || random_units == NULL) {
        return SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT;
    }
    if (mode > 4U) {
        return SPINWIN_MATCHING_DOORS_INVALID_MODE;
    }

    for (i = 0U; i < SPINWIN_MATCHING_DOORS_RANDOM_COUNT; ++i) {
        if (!valid_random(random_units[i])) {
            return SPINWIN_MATCHING_DOORS_INVALID_RANDOM;
        }
    }

    memset(state, 0, sizeof(*state));
    state->mode = mode;
    state->first_index = -1;
    state->second_index = -1;
    state->mismatch_counter =
        (mode == SPINWIN_MATCHING_DOORS_MODE_MEMORY) ? 3 : 8;
    state->pending_pair = SPINWIN_MATCHING_DOORS_PAIR_NONE;
    state->selected_option = -1;

    for (i = 0U; i < SPINWIN_MATCHING_DOORS_COUNT; ++i) {
        state->value[i] = i / 2U;
        state->position_state[i] = 0U;
    }

    if (mode == SPINWIN_MATCHING_DOORS_MODE_MEMORY ||
        mode == SPINWIN_MATCHING_DOORS_MODE_FORTUNE) {
        state->value[4] = 13U;
        state->value[5] = 13U;
    }

    for (swap = 0U; swap < SPINWIN_MATCHING_DOORS_SHUFFLE_SWAPS; ++swap) {
        const uint32_t first =
            (uint32_t)(random_units[swap * 2U] *
                       (double)SPINWIN_MATCHING_DOORS_COUNT);
        const uint32_t second =
            (uint32_t)(random_units[swap * 2U + 1U] *
                       (double)SPINWIN_MATCHING_DOORS_COUNT);
        const uint32_t temporary = state->value[first];

        state->value[first] = state->value[second];
        state->value[second] = temporary;
    }

    return SPINWIN_MATCHING_DOORS_OK;
}

SpinWinMatchingDoorsPickResult spinwin_matching_doors_pick(
    SpinWinMatchingDoorsState *state,
    uint32_t position)
{
    if (state == NULL) {
        return SPINWIN_MATCHING_DOORS_PICK_INVALID_ARGUMENT;
    }
    if (position >= SPINWIN_MATCHING_DOORS_COUNT) {
        return SPINWIN_MATCHING_DOORS_PICK_OUT_OF_RANGE;
    }
    if (state->finished != 0U) {
        return SPINWIN_MATCHING_DOORS_PICK_FINISHED;
    }
    if (state->pending_pair != SPINWIN_MATCHING_DOORS_PAIR_NONE) {
        return SPINWIN_MATCHING_DOORS_PICK_WAIT_FOR_RESOLUTION;
    }
    if (state->position_state[position] != 0U) {
        return SPINWIN_MATCHING_DOORS_PICK_ALREADY_PROCESSED;
    }

    state->position_state[position] = UINT32_MAX;

    if (state->first_index < 0) {
        state->first_index = (int32_t)position;
        return SPINWIN_MATCHING_DOORS_PICK_FIRST;
    }

    state->second_index = (int32_t)position;
    if (state->value[(uint32_t)state->first_index] ==
        state->value[(uint32_t)state->second_index]) {
        if (state->value[position] ==
            SPINWIN_MATCHING_DOORS_SPECIAL_SPIN_VALUE) {
            state->bonus_spin_pair_found = 1U;
        }
        state->pending_pair = SPINWIN_MATCHING_DOORS_PAIR_MATCH;
        return SPINWIN_MATCHING_DOORS_PICK_MATCH_PENDING;
    }

    state->pending_pair = SPINWIN_MATCHING_DOORS_PAIR_MISMATCH;
    return SPINWIN_MATCHING_DOORS_PICK_MISMATCH_PENDING;
}

SpinWinMatchingDoorsResolveResult spinwin_matching_doors_resolve_pair(
    SpinWinMatchingDoorsState *state,
    uint32_t *extra_spins)
{
    if (state == NULL || extra_spins == NULL) {
        return SPINWIN_MATCHING_DOORS_RESOLVE_INVALID;
    }

    *extra_spins = 0U;
    if (state->pending_pair == SPINWIN_MATCHING_DOORS_PAIR_NONE) {
        return SPINWIN_MATCHING_DOORS_RESOLVE_NO_PENDING_PAIR;
    }

    if (state->pending_pair == SPINWIN_MATCHING_DOORS_PAIR_MISMATCH) {
        state->position_state[(uint32_t)state->first_index] = 0U;
        state->position_state[(uint32_t)state->second_index] = 0U;
        --state->mismatch_counter;
        state->first_index = -1;
        state->second_index = -1;
        state->pending_pair = SPINWIN_MATCHING_DOORS_PAIR_NONE;
        return SPINWIN_MATCHING_DOORS_RESOLVE_MISMATCH_CLEARED;
    }

    ++state->matched_pairs;
    state->first_index = -1;
    state->second_index = -1;
    state->pending_pair = SPINWIN_MATCHING_DOORS_PAIR_NONE;

    if (state->matched_pairs == SPINWIN_MATCHING_DOORS_PAIRS) {
        state->finished = 1U;
        if (state->bonus_spin_pair_found != 0U) {
            *extra_spins = 2U;
        }
        return SPINWIN_MATCHING_DOORS_RESOLVE_GAME_COMPLETED;
    }

    return SPINWIN_MATCHING_DOORS_RESOLVE_MATCH_KEPT;
}

uint32_t spinwin_matching_doors_remaining(
    const SpinWinMatchingDoorsState *state)
{
    uint32_t i;
    uint32_t remaining = 0U;

    if (state == NULL) {
        return 0U;
    }

    for (i = 0U; i < SPINWIN_MATCHING_DOORS_COUNT; ++i) {
        if (state->position_state[i] == 0U) {
            ++remaining;
        }
    }
    return remaining;
}

SpinWinMatchingDoorsStatus spinwin_matching_doors_select_option(
    SpinWinMatchingDoorsState *state,
    SpinWinMatchingDoorsOption option)
{
    if (state == NULL) {
        return SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT;
    }
    if (option < SPINWIN_MATCHING_DOORS_OPTION_SPINS ||
        option > SPINWIN_MATCHING_DOORS_OPTION_OTHER) {
        return SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT;
    }

    state->selected_option = (int32_t)option;
    state->option_timer =
        (option == SPINWIN_MATCHING_DOORS_OPTION_OTHER) ? 0x1FFU : 0x2FFU;
    state->option_reward_applied = 0U;
    return SPINWIN_MATCHING_DOORS_OK;
}

SpinWinMatchingDoorsOptionUpdate spinwin_matching_doors_update_option(
    SpinWinMatchingDoorsState *state,
    uint32_t *spins_remaining,
    uint32_t *credits,
    uint32_t *awarded_spins,
    uint32_t *awarded_credits)
{
    if (state == NULL || spins_remaining == NULL || credits == NULL ||
        awarded_spins == NULL || awarded_credits == NULL) {
        return SPINWIN_MATCHING_DOORS_OPTION_INVALID;
    }

    *awarded_spins = 0U;
    *awarded_credits = 0U;

    if (state->selected_option < 0 || state->option_timer == 0U ||
        state->option_reward_applied != 0U) {
        return SPINWIN_MATCHING_DOORS_OPTION_IDLE;
    }

    --state->option_timer;
    if (state->option_timer != 0x100U) {
        return SPINWIN_MATCHING_DOORS_OPTION_COUNTING;
    }

    state->option_reward_applied = 1U;

    if (state->selected_option ==
        (int32_t)SPINWIN_MATCHING_DOORS_OPTION_SPINS) {
        if (state->mode != SPINWIN_MATCHING_DOORS_MODE_FORTUNE) {
            *awarded_spins = 3U;
            *spins_remaining += *awarded_spins;
        }
    } else if (state->selected_option ==
               (int32_t)SPINWIN_MATCHING_DOORS_OPTION_CREDITS) {
        if (state->mode == 0U) {
            *awarded_credits = 2500U;
        } else if (state->mode == SPINWIN_MATCHING_DOORS_MODE_MEMORY) {
            *awarded_credits = 1500U;
        } else {
            *awarded_credits = 3500U;
        }
        *credits += *awarded_credits;
    }

    return SPINWIN_MATCHING_DOORS_OPTION_APPLIED;
}
