#include "spinwin_double_prize.h"

#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_first_time_multiplier_award(void)
{
    SpinWinDoublePrizeState state = {0U, 12, 7};
    SpinWinDoublePrizeResult result;

    result = spinwin_double_prize_step(&state, 0, 0);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_AWARDED);
    CHECK(result.message_address == UINT32_C(0x00423F8C));
    CHECK(result.helper_object_global_address == UINT32_C(0x004259F8));
    CHECK(result.wrote_multiplier_flag == 1U);
    CHECK(result.wrote_marker == 0U);
    CHECK(result.decremented_fortune_spin_count == 0U);
    CHECK(state.multiplier_flag_8ea7c0 == UINT32_MAX);
    CHECK(state.fortune_spin_count_8ead34 == 12);
    CHECK(state.marker_8ead38 == 7);
    return 0;
}

static int test_already_owned_penalty(void)
{
    SpinWinDoublePrizeState state = {UINT32_MAX, 12, 7};
    SpinWinDoublePrizeResult result;

    result = spinwin_double_prize_step(&state, 0, 0);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_ALREADY_OWNED);
    CHECK(result.message_address == UINT32_C(0x00423F3C));
    CHECK(result.helper_object_global_address == UINT32_C(0x004259F8));
    CHECK(result.wrote_multiplier_flag == 0U);
    CHECK(result.wrote_marker == 1U);
    CHECK(result.decremented_fortune_spin_count == 1U);
    CHECK(state.multiplier_flag_8ea7c0 == UINT32_MAX);
    CHECK(state.fortune_spin_count_8ead34 == 11);
    CHECK(state.marker_8ead38 == -1);
    return 0;
}

static int test_nonpositive_fortune_count(void)
{
    SpinWinDoublePrizeState state = {1U, 0, 3};
    SpinWinDoublePrizeResult result;

    result = spinwin_double_prize_step(&state, 0, 0);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_ALREADY_OWNED);
    CHECK(result.wrote_marker == 1U);
    CHECK(result.decremented_fortune_spin_count == 0U);
    CHECK(state.fortune_spin_count_8ead34 == 0);
    CHECK(state.marker_8ead38 == -1);

    state.fortune_spin_count_8ead34 = -5;
    state.marker_8ead38 = 9;
    result = spinwin_double_prize_step(&state, 0, 0);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_ALREADY_OWNED);
    CHECK(result.wrote_marker == 1U);
    CHECK(result.decremented_fortune_spin_count == 0U);
    CHECK(state.fortune_spin_count_8ead34 == -5);
    CHECK(state.marker_8ead38 == -1);
    return 0;
}

static int test_any_nonzero_flag_means_owned(void)
{
    SpinWinDoublePrizeState state = {1U, 2, 0};
    SpinWinDoublePrizeResult result;

    result = spinwin_double_prize_step(&state, 0, 0);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_ALREADY_OWNED);
    CHECK(state.multiplier_flag_8ea7c0 == 1U);
    CHECK(state.fortune_spin_count_8ead34 == 1);
    return 0;
}

static int test_update_spin_label_gate(void)
{
    SpinWinDoublePrizeState state = {0U, 20, 6};
    SpinWinDoublePrizeResult result;

    result = spinwin_double_prize_step(&state, 1, 399);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_NONE);
    CHECK(result.message_address == 0U);
    CHECK(result.helper_object_global_address == 0U);
    CHECK(state.multiplier_flag_8ea7c0 == 0U);
    CHECK(state.fortune_spin_count_8ead34 == 20);
    CHECK(state.marker_8ead38 == 6);

    result = spinwin_double_prize_step(&state, 1, 400);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_SPIN_LABEL);
    CHECK(result.message_address == UINT32_C(0x00423A38));
    CHECK(result.helper_object_global_address == 0U);
    CHECK(state.multiplier_flag_8ea7c0 == 0U);
    CHECK(state.fortune_spin_count_8ead34 == 20);
    CHECK(state.marker_8ead38 == 6);
    return 0;
}

static int test_ignored_event_and_null_state(void)
{
    SpinWinDoublePrizeState state = {1U, 4, 8};
    SpinWinDoublePrizeResult result;

    result = spinwin_double_prize_step(&state, 2, 400);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_NONE);
    CHECK(result.helper_object_global_address == 0U);
    CHECK(state.multiplier_flag_8ea7c0 == 1U);
    CHECK(state.fortune_spin_count_8ead34 == 4);
    CHECK(state.marker_8ead38 == 8);

    result = spinwin_double_prize_step(NULL, 0, 0);
    CHECK(result.message == SPINWIN_DOUBLE_PRIZE_MESSAGE_NONE);
    CHECK(result.message_address == 0U);
    return 0;
}

int main(void)
{
    CHECK(test_first_time_multiplier_award() == 0);
    CHECK(test_already_owned_penalty() == 0);
    CHECK(test_nonpositive_fortune_count() == 0);
    CHECK(test_any_nonzero_flag_means_owned() == 0);
    CHECK(test_update_spin_label_gate() == 0);
    CHECK(test_ignored_event_and_null_state() == 0);
    puts("SpinWin Game11 2x Prize tests: PASS");
    return 0;
}
