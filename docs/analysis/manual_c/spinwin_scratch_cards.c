#include "spinwin_scratch_cards.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

static const uint32_t k_prizes[5] = {
    10U, 250U, 1250U, 2500U, 5000U
};

uint32_t spinwin_scratch_cards_prize_for_value(uint32_t card_value)
{
    if (card_value >= (uint32_t)(sizeof(k_prizes) / sizeof(k_prizes[0]))) {
        return 0U;
    }
    return k_prizes[card_value];
}

SpinWinScratchCardsStatus spinwin_scratch_cards_init(
    SpinWinScratchCardsState *state,
    const double random_units[SPINWIN_SCRATCH_RANDOM_COUNT])
{
    uint32_t i;

    if (state == NULL || random_units == NULL) {
        return SPINWIN_SCRATCH_CARDS_INVALID_ARGUMENT;
    }
    for (i = 0U; i < SPINWIN_SCRATCH_RANDOM_COUNT; ++i) {
        if (!isfinite(random_units[i]) || random_units[i] < 0.0 ||
            random_units[i] >= 1.0) {
            return SPINWIN_SCRATCH_CARDS_INVALID_RANDOM;
        }
    }

    memset(state, 0, sizeof(*state));
    state->matched_first = -1;
    state->matched_second = -1;

    /* Original values: four each of 0, 1, 2 and 3, before overrides. */
    for (i = 0U; i < SPINWIN_SCRATCH_CARD_COUNT; ++i) {
        state->card_value[i] = (uint8_t)(i / 4U);
    }
    state->card_value[3] = 2U;
    state->card_value[4] = 3U;
    state->card_value[14] = 4U;
    state->card_value[15] = 4U;

    /* The PE performs 128 independent pair swaps, not Fisher-Yates. */
    for (i = 0U; i < SPINWIN_SCRATCH_SHUFFLE_SWAPS; ++i) {
        const uint32_t first = (uint32_t)(random_units[i * 2U] * 16.0);
        const uint32_t second = (uint32_t)(random_units[i * 2U + 1U] * 16.0);
        const uint8_t temporary = state->card_value[first];

        state->card_value[first] = state->card_value[second];
        state->card_value[second] = temporary;
    }

    return SPINWIN_SCRATCH_CARDS_OK;
}

SpinWinScratchCardsStatus spinwin_scratch_cards_reveal(
    SpinWinScratchCardsState *state,
    uint32_t card_index)
{
    if (state == NULL) {
        return SPINWIN_SCRATCH_CARDS_INVALID_ARGUMENT;
    }
    if (card_index >= SPINWIN_SCRATCH_CARD_COUNT) {
        return SPINWIN_SCRATCH_CARDS_OUT_OF_RANGE;
    }
    if (state->matched_first >= 0 || state->finished != 0U) {
        return SPINWIN_SCRATCH_CARDS_ALREADY_RESOLVED;
    }
    if (state->revealed[card_index] != 0U) {
        return SPINWIN_SCRATCH_CARDS_ALREADY_REVEALED;
    }

    state->revealed[card_index] = 1U;
    return SPINWIN_SCRATCH_CARDS_OK;
}

SpinWinScratchCardsUpdate spinwin_scratch_cards_update(
    SpinWinScratchCardsState *state)
{
    uint32_t first;

    if (state == NULL) {
        return SPINWIN_SCRATCH_UPDATE_INVALID_ARGUMENT;
    }
    if (state->finished != 0U) {
        return SPINWIN_SCRATCH_UPDATE_FINISHED;
    }

    if (state->matched_first >= 0) {
        ++state->result_ticks;
        if (state->result_ticks == SPINWIN_SCRATCH_RESULT_SOUND_TICK) {
            return SPINWIN_SCRATCH_UPDATE_RESULT_SOUND;
        }
        if (state->result_ticks > SPINWIN_SCRATCH_RESULT_END_TICK) {
            state->finished = 1U;
            return SPINWIN_SCRATCH_UPDATE_FINISHED;
        }
        return SPINWIN_SCRATCH_UPDATE_IDLE;
    }

    /* The original nested loops scan first index, then second index. */
    for (first = 0U; first < SPINWIN_SCRATCH_CARD_COUNT; ++first) {
        uint32_t second;

        if (state->revealed[first] == 0U) {
            continue;
        }
        for (second = 0U; second < SPINWIN_SCRATCH_CARD_COUNT; ++second) {
            if (first == second || state->revealed[second] == 0U) {
                continue;
            }
            if (state->card_value[first] == state->card_value[second]) {
                state->matched_first = (int32_t)first;
                state->matched_second = (int32_t)second;
                state->award = spinwin_scratch_cards_prize_for_value(
                    state->card_value[first]);
                return SPINWIN_SCRATCH_UPDATE_MATCH_FOUND;
            }
        }
    }

    return SPINWIN_SCRATCH_UPDATE_IDLE;
}
