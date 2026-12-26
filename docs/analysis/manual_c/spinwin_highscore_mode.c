#include "spinwin_highscore_mode.h"

#include <string.h>

static const char *const mode_descriptions[SPINWIN_HIGHSCORE_MODE_COUNT] = {
    "'ORIGINAL CLASSIC MODE' - 20 SPINS AT A CLASSIC WHEEL OF MIXED SCORE TOKENS AND GAME TOKENS.",
    "'STAIRWAY MODE' - 20 SPINS AT A WHEEL OF GAME TOKENS AND RAISING SCORE TOKENS.",
    "'MEMORY MODE' - A WHEEL BASED ON SCORE TOKENS. 20 SPINS AT THE WHEEL, BUT ONLY 3 MOVES IN THE MEMORY GAME.",
    "THE 100 SPIN 'MARATHON MODE' - FEATURES THE ORIGINAL CLASSIC WHEEL WITH MUCH LONGER PLAY TIME.",
    "'FORTUNE MODE' - THE GAME MODE WHERE YOU HAVE TO COLLECT 50,000 CREDITS WITH AS FEW SPINS AS POSSIBLE."
};

static const uint32_t mode_description_addresses[SPINWIN_HIGHSCORE_MODE_COUNT] = {
    0x00424450u,
    0x00424400u,
    0x00424394u,
    0x00424518u,
    0x004244B0u
};

static int32_t uint32_bits_to_int32(uint32_t bits)
{
    int32_t value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

static SpinWinHighscoreModeResult make_result(
    SpinWinHighscoreModeAction action)
{
    SpinWinHighscoreModeResult result;

    result.status = SPINWIN_HIGHSCORE_MODE_INVALID_ARGUMENT;
    result.action = action;
    result.previous_mode = 0;
    result.selected_mode = 0;
    result.basic_mode_index = 0;
    result.transition_requested = false;
    result.transition_description_address = 0U;
    result.transition_description = NULL;
    result.sound_request_count = 0U;
    result.sound_channel = SPINWIN_HIGHSCORE_NO_SOUND_CHANNEL;
    result.sound_sample = 0U;
    return result;
}

const char *spinwin_highscore_mode_description(
    uint32_t mode,
    uint32_t *guest_address)
{
    if (guest_address != NULL)
        *guest_address = 0U;
    if (mode >= SPINWIN_HIGHSCORE_MODE_COUNT)
        return NULL;

    if (guest_address != NULL)
        *guest_address = mode_description_addresses[mode];
    return mode_descriptions[mode];
}

static void request_mode_transition(
    SpinWinHighscoreModeState *state,
    SpinWinHighscoreModeResult *result,
    uint32_t mode,
    uint32_t sound_count)
{
    uint32_t description_address = 0U;

    result->transition_requested = true;
    result->transition_description = spinwin_highscore_mode_description(
        mode, &description_address);
    result->transition_description_address = description_address;
    result->selected_mode = (int32_t)mode;
    result->sound_request_count = sound_count;
    result->sound_channel = SPINWIN_HIGHSCORE_NO_SOUND_CHANNEL;
    result->sound_sample = state->selection_sound_sample_8ea5e4;

    state->selected_mode_8ea718 = (int32_t)mode;
    state->mode_transition_guard_8ea714 = -1;
    state->high_score_insert_rank_41f5a8 =
        SPINWIN_HIGHSCORE_INVALID_RANK;
}

static uint32_t selected_basic_mode(int32_t index)
{
    if (index == 0)
        return SPINWIN_HIGHSCORE_MODE_ORIGINAL_CLASSIC;
    if (index == 1)
        return SPINWIN_HIGHSCORE_MODE_STAIRWAY;
    return SPINWIN_HIGHSCORE_MODE_MEMORY;
}

static void consume_pending_basic_selection(
    SpinWinHighscoreModeState *state,
    SpinWinHighscoreModeResult *result,
    uint32_t sound_count)
{
    const uint32_t mode = selected_basic_mode(
        state->basic_mode_index_8eaf50);

    /* 0x00409DDC consumes the pending flag before selecting the mode. */
    state->pending_mode_selection_8eae84 = 0;
    request_mode_transition(state, result, mode, sound_count);
}

SpinWinHighscoreModeResult spinwin_highscore_mode_apply_action(
    SpinWinHighscoreModeState *state,
    SpinWinHighscoreModeAction action,
    bool activated)
{
    SpinWinHighscoreModeResult result = make_result(action);
    uint32_t next_bits;
    int32_t next_index;
    uint32_t target_mode;

    if (state == NULL)
        return result;
    if (action < SPINWIN_HIGHSCORE_ACTION_CYCLE_BASIC_MODE ||
        action > SPINWIN_HIGHSCORE_ACTION_SELECT_FORTUNE) {
        result.status = SPINWIN_HIGHSCORE_MODE_INVALID_ACTION;
        return result;
    }

    result.previous_mode = state->selected_mode_8ea718;
    result.selected_mode = state->selected_mode_8ea718;
    result.basic_mode_index = state->basic_mode_index_8eaf50;
    result.sound_sample = state->selection_sound_sample_8ea5e4;

    if (!activated) {
        result.status = SPINWIN_HIGHSCORE_MODE_NO_CHANGE;
        return result;
    }

    switch (action) {
    case SPINWIN_HIGHSCORE_ACTION_CYCLE_BASIC_MODE:
        /* x86 INC wraps as a DWORD; the following JLE is a signed compare. */
        next_bits = (uint32_t)state->basic_mode_index_8eaf50 + 1U;
        next_index = uint32_bits_to_int32(next_bits);
        if (next_index > 2)
            next_index = 0;

        state->basic_mode_index_8eaf50 = next_index;
        state->action_result_41f5a0 = 0;
        state->pending_mode_selection_8eae84 = -1;
        state->mode_transition_guard_8ea714 = -1;
        result.basic_mode_index = next_index;

        /* One click sound, followed by the mode-transition sound. */
        consume_pending_basic_selection(state, &result, 2U);
        result.status = SPINWIN_HIGHSCORE_MODE_APPLIED;
        return result;

    case SPINWIN_HIGHSCORE_ACTION_CONFIRM_BASIC_MODE:
        /* 0x00409BE1 skips confirmation when the action-result field is zero. */
        if (state->action_result_41f5a0 == 0) {
            result.status = SPINWIN_HIGHSCORE_MODE_NO_CHANGE;
            return result;
        }

        state->action_result_41f5a0 = 0;
        state->pending_mode_selection_8eae84 = -1;
        state->mode_transition_guard_8ea714 = -1;
        consume_pending_basic_selection(state, &result, 2U);
        result.status = SPINWIN_HIGHSCORE_MODE_APPLIED;
        return result;

    case SPINWIN_HIGHSCORE_ACTION_SELECT_MARATHON:
        state->action_result_41f5a0 = 1;
        target_mode = SPINWIN_HIGHSCORE_MODE_MARATHON;
        break;

    case SPINWIN_HIGHSCORE_ACTION_SELECT_FORTUNE:
        state->action_result_41f5a0 = 2;
        target_mode = SPINWIN_HIGHSCORE_MODE_FORTUNE;
        break;

    default:
        result.status = SPINWIN_HIGHSCORE_MODE_INVALID_ACTION;
        return result;
    }

    /* The direct rows re-apply the same mode only when the guard is zero. */
    if (state->selected_mode_8ea718 != (int32_t)target_mode ||
        state->mode_transition_guard_8ea714 == 0) {
        request_mode_transition(state, &result, target_mode, 1U);
        result.status = SPINWIN_HIGHSCORE_MODE_APPLIED;
    } else {
        result.status = SPINWIN_HIGHSCORE_MODE_NO_CHANGE;
    }

    return result;
}
