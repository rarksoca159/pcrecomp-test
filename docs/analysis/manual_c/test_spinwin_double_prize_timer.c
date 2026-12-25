#include "spinwin_double_prize_timer.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_gate_closed(void)
{
    SpinWinDoublePrizeTimerState state = {0U, 4, 354, 9U, 100U};
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_GATE_CLOSED);
    CHECK(result.wrote_multiplier_flag == 0U);
    CHECK(state.delay_8eac38 == 4);
    CHECK(state.countdown_8ea7a8 == 354);
    CHECK(state.multiplier_flag_8ea7c0 == 9U);
    CHECK(state.value_8ead08 == 100U);
    return 0;
}

static int test_delay_has_priority(void)
{
    SpinWinDoublePrizeTimerState state = {1U, 2, 354, 9U, 100U};
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_DELAY_TICK);
    CHECK(state.delay_8eac38 == 1);
    CHECK(state.countdown_8ea7a8 == 354);
    CHECK(state.multiplier_flag_8ea7c0 == 9U);
    CHECK(state.value_8ead08 == 100U);
    return 0;
}

static int test_multiplier_flag_phase(void)
{
    SpinWinDoublePrizeTimerState state = {1U, 0, 354, 0U, 100U};
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_COUNTDOWN_TICK);
    CHECK(state.countdown_8ea7a8 == 353);
    CHECK(state.multiplier_flag_8ea7c0 == UINT32_MAX);
    CHECK(result.wrote_multiplier_flag == 1U);
    CHECK(result.doubled_value_8ead08 == 0U);

    state.countdown_8ea7a8 = 353;
    state.multiplier_flag_8ea7c0 = UINT32_MAX;
    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_COUNTDOWN_TICK);
    CHECK(state.countdown_8ea7a8 == 352);
    CHECK(state.multiplier_flag_8ea7c0 == 0U);

    state.countdown_8ea7a8 = 384;
    state.multiplier_flag_8ea7c0 = 0U;
    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_COUNTDOWN_TICK);
    CHECK(state.countdown_8ea7a8 == 383);
    CHECK(state.multiplier_flag_8ea7c0 == UINT32_MAX);
    return 0;
}

static int test_threshold_clears_flag(void)
{
    SpinWinDoublePrizeTimerState state = {1U, 0, 321, UINT32_MAX, 70U};
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_BONUS_DOUBLED);
    CHECK(state.countdown_8ea7a8 == 320);
    CHECK(state.multiplier_flag_8ea7c0 == 0U);
    CHECK(state.value_8ead08 == 140U);
    CHECK(result.helper_object_global_address == UINT32_C(0x004259B4));
    CHECK(result.wrote_multiplier_flag == 1U);
    CHECK(result.doubled_value_8ead08 == 1U);
    return 0;
}

static int test_no_double_before_threshold(void)
{
    SpinWinDoublePrizeTimerState state = {1U, 0, 322, 3U, 70U};
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_COUNTDOWN_TICK);
    CHECK(state.countdown_8ea7a8 == 321);
    CHECK(state.multiplier_flag_8ea7c0 == 0U);
    CHECK(state.value_8ead08 == 70U);
    CHECK(result.doubled_value_8ead08 == 0U);
    return 0;
}

static int test_other_animation_path_is_not_modeled(void)
{
    SpinWinDoublePrizeTimerState state = {1U, 0, 0, 7U, 90U};
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_OTHER_PATH);
    CHECK(result.wrote_multiplier_flag == 0U);
    CHECK(state.countdown_8ea7a8 == 0);
    CHECK(state.multiplier_flag_8ea7c0 == 7U);
    CHECK(state.value_8ead08 == 90U);

    state.countdown_8ea7a8 = -4;
    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_OTHER_PATH);
    CHECK(state.countdown_8ea7a8 == -4);
    return 0;
}

static int test_32_bit_bonus_wrap(void)
{
    SpinWinDoublePrizeTimerState state = {
        1U, 0, 321, 9U, UINT32_C(0x80000001)
    };
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(&state);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_BONUS_DOUBLED);
    CHECK(state.value_8ead08 == UINT32_C(2));
    return 0;
}

static int test_null_state(void)
{
    SpinWinDoublePrizeTimerResult result;

    result = spinwin_double_prize_timer_step(NULL);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_TIMER_NO_CHANGE);
    CHECK(result.helper_object_global_address == 0U);
    return 0;
}

int main(void)
{
    CHECK(test_gate_closed() == 0);
    CHECK(test_delay_has_priority() == 0);
    CHECK(test_multiplier_flag_phase() == 0);
    CHECK(test_threshold_clears_flag() == 0);
    CHECK(test_no_double_before_threshold() == 0);
    CHECK(test_other_animation_path_is_not_modeled() == 0);
    CHECK(test_32_bit_bonus_wrap() == 0);
    CHECK(test_null_state() == 0);
    puts("SpinWin 2x Prize timer tests: PASS");
    return 0;
}
