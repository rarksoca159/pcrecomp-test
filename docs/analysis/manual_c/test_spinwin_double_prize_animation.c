#include "spinwin_double_prize_animation.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_initializer_matches_guest_writes(void)
{
    SpinWinDoublePrizeAnimationState state;

    memset(&state, 0, sizeof(state));
    state.timer.multiplier_flag_8ea7c0 = UINT32_MAX;
    state.timer.value_8ead08 = 777U;
    state.current_credits_8eac4c = 1234U;
    state.result_handle_8ead24 = 0xABCDEF01U;

    spinwin_double_prize_animation_init(&state, 6);

    CHECK(state.timer.active_gate_8eace0 == UINT32_MAX);
    CHECK(state.timer.delay_8eac38 == 6);
    CHECK(state.timer.countdown_8ea7a8 == 0);
    CHECK(state.frame_counter_8eaf54 == 0);
    CHECK(state.completion_delay_8eae80 == 0);
    CHECK(state.refresh_guard_8ea74c == 1U);
    CHECK(state.timer.multiplier_flag_8ea7c0 == UINT32_MAX);
    CHECK(state.timer.value_8ead08 == 777U);
    CHECK(state.current_credits_8eac4c == 1234U);
    CHECK(state.result_handle_8ead24 == 0xABCDEF01U);
    return 0;
}

static int test_gate_and_initial_delay_return_early(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {0U, 0, 0, 0U, 9U}, 10U, 10, 0, 1U, 77U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 1U, 11U);
    CHECK(result.timer_result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_GATE_CLOSED);
    CHECK(state.frame_counter_8eaf54 == 10);
    CHECK(state.timer.value_8ead08 == 9U);
    CHECK(state.current_credits_8eac4c == 10U);

    state.timer.active_gate_8eace0 = UINT32_MAX;
    state.timer.delay_8eac38 = 2;
    result = spinwin_double_prize_animation_step(&state, 1U, 11U);
    CHECK(result.timer_result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_DELAY_TICK);
    CHECK(state.timer.delay_8eac38 == 1);
    CHECK(state.frame_counter_8eaf54 == 10);
    CHECK(state.current_credits_8eac4c == 10U);
    return 0;
}

static int test_embedded_multiplier_timer_and_one_time_double(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 321, UINT32_MAX, 75U},
        900U, 42, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(result.timer_result.kind ==
          SPINWIN_DOUBLE_PRIZE_TIMER_BONUS_DOUBLED);
    CHECK(result.timer_result.helper_object_global_address ==
          UINT32_C(0x004259B4));
    CHECK(state.timer.countdown_8ea7a8 == 320);
    CHECK(state.timer.multiplier_flag_8ea7c0 == 0U);
    CHECK(state.timer.value_8ead08 == 150U);
    CHECK(state.frame_counter_8eaf54 == 42);
    CHECK(state.current_credits_8eac4c == 900U);
    return 0;
}

static int test_periodic_helper_at_frame_125(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 0U},
        0U, 124, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(result.timer_result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_OTHER_PATH);
    CHECK(state.frame_counter_8eaf54 == 125);
    CHECK(result.object_helper_count == 1U);
    CHECK(result.object_helper_globals[0] == UINT32_C(0x008EA57C));
    return 0;
}

static int test_frame_559_starts_the_second_multiplier_countdown(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, UINT32_MAX, 240U},
        1000U, 558, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.frame_counter_8eaf54 == 559);
    CHECK(state.timer.countdown_8ea7a8 == 640);
    CHECK(result.started_multiplier_countdown == 1U);
    CHECK(result.object_helper_count == 1U);
    CHECK(result.object_helper_globals[0] == UINT32_C(0x008EA560));
    CHECK(state.timer.value_8ead08 == 240U);
    CHECK(state.current_credits_8eac4c == 1000U);
    return 0;
}

static int test_frame_560_counting_message(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 123U},
        500U, 559, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0x76543210U);
    CHECK(state.frame_counter_8eaf54 == 560);
    CHECK(result.text == SPINWIN_DOUBLE_PRIZE_TEXT_COUNTING);
    CHECK(result.text_address == UINT32_C(0x00423A24));
    CHECK(result.object_helper_count == 1U);
    CHECK(result.object_helper_globals[0] == UINT32_C(0x008EA5C4));
    CHECK(result.stored_result_handle == 1U);
    CHECK(state.result_handle_8ead24 == 0x76543210U);
    CHECK(state.timer.value_8ead08 == 123U);
    return 0;
}

static int test_frame_560_no_credit_message(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 0U},
        0U, 559, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(result.text == SPINWIN_DOUBLE_PRIZE_TEXT_NO_CREDITS);
    CHECK(result.text_address == UINT32_C(0x00423A14));
    CHECK(result.object_helper_count == 0U);
    return 0;
}

static int test_three_pass_credit_payout_and_final_refresh(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 5U},
        100U, 560, 0, 1U, 0xABCDEF01U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.frame_counter_8eaf54 == 561);
    CHECK(result.credits_paid == 3U);
    CHECK(result.context_helper_calls == 3U);
    CHECK(state.current_credits_8eac4c == 103U);
    CHECK(state.timer.value_8ead08 == 2U);
    CHECK(state.refresh_guard_8ea74c == 0U);
    CHECK(state.completion_delay_8eae80 == 0);

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.frame_counter_8eaf54 == 562);
    CHECK(result.credits_paid == 2U);
    CHECK(state.current_credits_8eac4c == 105U);
    CHECK(state.timer.value_8ead08 == 0U);
    CHECK(state.completion_delay_8eae80 == 400);
    CHECK(state.refresh_guard_8ea74c == 1U);
    CHECK(result.object_helper_count == 1U);
    CHECK(result.object_helper_globals[0] == UINT32_C(0x008EA5BC));
    CHECK(result.called_result_handle_helper == 1U);
    CHECK(result.result_handle_argument == 0xABCDEF01U);
    return 0;
}

static int test_context_gate_can_pay_second_credit_per_pass(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 5U},
        40U, 560, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 1U, 0U);
    CHECK(result.credits_paid == 5U);
    CHECK(result.context_helper_calls == 3U);
    CHECK(state.current_credits_8eac4c == 45U);
    CHECK(state.timer.value_8ead08 == 0U);
    CHECK(state.completion_delay_8eae80 == 0);
    CHECK(state.refresh_guard_8ea74c == 0U);

    result = spinwin_double_prize_animation_step(&state, 1U, 0U);
    CHECK(result.credits_paid == 0U);
    CHECK(state.completion_delay_8eae80 == 400);
    CHECK(state.refresh_guard_8ea74c == 1U);
    CHECK(result.called_result_handle_helper == 1U);
    return 0;
}

static int test_periodic_and_final_helpers_can_run_together(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 1U},
        0U, 607, 0, 0U, 0x1234U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.frame_counter_8eaf54 == 608);
    CHECK(result.object_helper_count == 2U);
    CHECK(result.object_helper_globals[0] == UINT32_C(0x008EA5B0));
    CHECK(result.object_helper_globals[1] == UINT32_C(0x008EA5BC));
    CHECK(state.current_credits_8eac4c == 1U);
    CHECK(state.timer.value_8ead08 == 0U);
    CHECK(state.completion_delay_8eae80 == 400);
    CHECK(state.refresh_guard_8ea74c == 1U);
    CHECK(result.called_result_handle_helper == 1U);
    CHECK(result.result_handle_argument == 0x1234U);
    return 0;
}

static int test_completion_delay_spin_label_and_refresh_gate(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 0U},
        0U, 100, 2, 0U, 55U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.completion_delay_8eae80 == 1);
    CHECK(result.text == SPINWIN_DOUBLE_PRIZE_TEXT_NONE);
    CHECK(result.called_result_handle_helper == 0U);

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.completion_delay_8eae80 == 0);
    CHECK(result.text == SPINWIN_DOUBLE_PRIZE_TEXT_SPIN);
    CHECK(result.text_address == UINT32_C(0x00423A38));
    CHECK(result.called_result_handle_helper == 0U);

    state.completion_delay_8eae80 = 401;
    state.refresh_guard_8ea74c = 0U;
    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.completion_delay_8eae80 == 400);
    CHECK(result.called_result_handle_helper == 1U);
    CHECK(result.object_helper_count == 1U);
    CHECK(result.object_helper_globals[0] == UINT32_C(0x008EA5BC));
    CHECK(state.refresh_guard_8ea74c == 1U);
    return 0;
}

static int test_signed_pending_credit_check(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, UINT32_MAX},
        0U, 559, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(result.text == SPINWIN_DOUBLE_PRIZE_TEXT_NO_CREDITS);
    CHECK(state.timer.value_8ead08 == UINT32_MAX);
    return 0;
}

static int test_balance_wraps_as_dword(void)
{
    SpinWinDoublePrizeAnimationState state = {
        {UINT32_MAX, 0, 0, 0U, 1U},
        UINT32_MAX, 560, 0, 1U, 0U
    };
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(&state, 0U, 0U);
    CHECK(state.current_credits_8eac4c == 0U);
    CHECK(state.timer.value_8ead08 == 0U);
    CHECK(result.credits_paid == 1U);
    return 0;
}

static int test_null_state(void)
{
    SpinWinDoublePrizeAnimationResult result;

    result = spinwin_double_prize_animation_step(NULL, 0U, 0U);
    CHECK(result.timer_result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_NO_CHANGE);
    CHECK(result.object_helper_count == 0U);
    CHECK(result.text == SPINWIN_DOUBLE_PRIZE_TEXT_NONE);
    return 0;
}

int main(void)
{
    CHECK(test_initializer_matches_guest_writes() == 0);
    CHECK(test_gate_and_initial_delay_return_early() == 0);
    CHECK(test_embedded_multiplier_timer_and_one_time_double() == 0);
    CHECK(test_periodic_helper_at_frame_125() == 0);
    CHECK(test_frame_559_starts_the_second_multiplier_countdown() == 0);
    CHECK(test_frame_560_counting_message() == 0);
    CHECK(test_frame_560_no_credit_message() == 0);
    CHECK(test_three_pass_credit_payout_and_final_refresh() == 0);
    CHECK(test_context_gate_can_pay_second_credit_per_pass() == 0);
    CHECK(test_periodic_and_final_helpers_can_run_together() == 0);
    CHECK(test_completion_delay_spin_label_and_refresh_gate() == 0);
    CHECK(test_signed_pending_credit_check() == 0);
    CHECK(test_balance_wraps_as_dword() == 0);
    CHECK(test_null_state() == 0);
    puts("SpinWin 2x Prize animation tests: PASS");
    return 0;
}
