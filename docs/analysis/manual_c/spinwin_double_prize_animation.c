#include "spinwin_double_prize_animation.h"

#include <stddef.h>
#include <string.h>

static void append_object_helper(
    SpinWinDoublePrizeAnimationResult *result,
    uint32_t global_address)
{
    if (result->object_helper_count < SPINWIN_DOUBLE_PRIZE_MAX_OBJECT_HELPERS) {
        result->object_helper_globals[result->object_helper_count] =
            global_address;
        ++result->object_helper_count;
    }
}

static int pending_credits_are_positive(uint32_t bits)
{
    return bits != 0U && (bits & UINT32_C(0x80000000)) == 0U;
}

static int32_t increment_i32_wrapping(int32_t value)
{
    uint32_t bits;

    memcpy(&bits, &value, sizeof(bits));
    ++bits;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int32_t decrement_i32(int32_t value)
{
    return value - 1;
}

static void finish_if_ready(
    SpinWinDoublePrizeAnimationState *state,
    SpinWinDoublePrizeAnimationResult *result)
{
    if (state->completion_delay_8eae80 == 400 &&
        state->refresh_guard_8ea74c == 0U) {
        append_object_helper(result, UINT32_C(0x008EA5BC));
        result->called_result_handle_helper = 1U;
        result->result_handle_argument = state->result_handle_8ead24;
        state->refresh_guard_8ea74c = 1U;
    }
}

void spinwin_double_prize_animation_init(
    SpinWinDoublePrizeAnimationState *state,
    int32_t initial_delay)
{
    if (state == NULL) {
        return;
    }

    state->timer.active_gate_8eace0 = UINT32_MAX;
    state->timer.delay_8eac38 = initial_delay;
    state->timer.countdown_8ea7a8 = 0;
    state->current_credits_8eac4c = 0U;
    state->frame_counter_8eaf54 = 0;
    state->completion_delay_8eae80 = 0;
    state->refresh_guard_8ea74c = 1U;
}

SpinWinDoublePrizeAnimationResult spinwin_double_prize_animation_step(
    SpinWinDoublePrizeAnimationState *state,
    uint32_t context_helper_result,
    uint32_t counting_helper_result)
{
    SpinWinDoublePrizeAnimationResult result = {
        {
            SPINWIN_DOUBLE_PRIZE_TIMER_NO_CHANGE,
            0U,
            0U,
            0U
        },
        SPINWIN_DOUBLE_PRIZE_TEXT_NONE,
        0U,
        {0U, 0U},
        0U,
        0U,
        0U,
        0U,
        0U,
        0U,
        0U
    };
    int32_t i;

    if (state == NULL) {
        return result;
    }

    result.timer_result =
        spinwin_double_prize_timer_step(&state->timer);

    if (result.timer_result.kind != SPINWIN_DOUBLE_PRIZE_TIMER_OTHER_PATH) {
        return result;
    }

    state->frame_counter_8eaf54 =
        increment_i32_wrapping(state->frame_counter_8eaf54);

    if (state->completion_delay_8eae80 > 0) {
        state->completion_delay_8eae80 =
            decrement_i32(state->completion_delay_8eae80);

        if (state->completion_delay_8eae80 == 0) {
            result.text = SPINWIN_DOUBLE_PRIZE_TEXT_SPIN;
            result.text_address = UINT32_C(0x00423A38);
        }

        finish_if_ready(state, &result);
        return result;
    }

    if (state->frame_counter_8eaf54 < 384 &&
        (((uint32_t)state->frame_counter_8eaf54 & UINT32_C(0x7F)) ==
         UINT32_C(0x7D))) {
        append_object_helper(&result, UINT32_C(0x008EA57C));
    }

    if (state->frame_counter_8eaf54 == 559 &&
        state->timer.multiplier_flag_8ea7c0 != 0U &&
        pending_credits_are_positive(state->timer.value_8ead08)) {
        state->timer.countdown_8ea7a8 = 640;
        result.started_multiplier_countdown = 1U;
        append_object_helper(&result, UINT32_C(0x008EA560));
    }

    if (state->frame_counter_8eaf54 == 560) {
        if (pending_credits_are_positive(state->timer.value_8ead08)) {
            append_object_helper(&result, UINT32_C(0x008EA5C4));
            state->result_handle_8ead24 = counting_helper_result;
            result.stored_result_handle = 1U;
            result.text = SPINWIN_DOUBLE_PRIZE_TEXT_COUNTING;
            result.text_address = UINT32_C(0x00423A24);
        } else {
            result.text = SPINWIN_DOUBLE_PRIZE_TEXT_NO_CREDITS;
            result.text_address = UINT32_C(0x00423A14);
        }

        finish_if_ready(state, &result);
        return result;
    }

    if (state->frame_counter_8eaf54 > 560) {
        if (((uint32_t)state->frame_counter_8eaf54 & UINT32_C(0x1F)) == 0U) {
            append_object_helper(&result, UINT32_C(0x008EA5B0));
        }

        for (i = 0; i < 3; ++i) {
            if (!pending_credits_are_positive(state->timer.value_8ead08)) {
                state->completion_delay_8eae80 = 400;
                continue;
            }

            ++state->current_credits_8eac4c;
            --state->timer.value_8ead08;
            ++result.credits_paid;
            ++result.context_helper_calls;

            if (context_helper_result != 0U &&
                pending_credits_are_positive(state->timer.value_8ead08)) {
                ++state->current_credits_8eac4c;
                --state->timer.value_8ead08;
                ++result.credits_paid;
            }

            state->refresh_guard_8ea74c = 0U;
        }
    }

    finish_if_ready(state, &result);
    return result;
}
