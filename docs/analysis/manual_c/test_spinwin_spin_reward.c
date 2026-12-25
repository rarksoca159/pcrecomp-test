#include "spinwin_spin_reward.h"

#include <limits.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_one_extra_spin(void)
{
    SpinWinSpinRewardState state = {10, 5, 77, -1.0f};
    SpinWinSpinRewardResult result;

    result = spinwin_spin_reward_step(&state, 0, 0, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_EXTRA_SPIN);
    CHECK(result.wrote_object_value_7c == 1U);
    CHECK(result.wrote_value_8ead38 == 0U);
    CHECK(state.object_value_7c == 0.0f);
    CHECK(state.value_41f5a4 == 11);
    CHECK(state.value_8ead34 == 4);
    CHECK(state.value_8ead38 == 77);
    return 0;
}

static int test_two_extra_spins(void)
{
    SpinWinSpinRewardState state = {10, 5, 77, -1.0f};
    SpinWinSpinRewardResult result;

    result = spinwin_spin_reward_step(&state, 0, 1, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_TWO_EXTRA_SPINS);
    CHECK(result.wrote_object_value_7c == 1U);
    CHECK(state.object_value_7c == 1.0f);
    CHECK(state.value_41f5a4 == 12);
    CHECK(state.value_8ead34 == 3);
    CHECK(state.value_8ead38 == 77);
    return 0;
}

static int test_lost_spin(void)
{
    SpinWinSpinRewardState state = {10, 5, 77, -1.0f};
    SpinWinSpinRewardResult result;

    result = spinwin_spin_reward_step(&state, 0, 2, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_LOST_SPIN);
    CHECK(state.object_value_7c == 2.0f);
    CHECK(state.value_41f5a4 == 9);
    CHECK(state.value_8ead34 == 5);
    return 0;
}

static int test_negative_counter_clamp(void)
{
    SpinWinSpinRewardState state = {10, 0, 77, 0.0f};
    SpinWinSpinRewardResult result;

    result = spinwin_spin_reward_step(&state, 0, 0, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_EXTRA_SPIN);
    CHECK(state.value_41f5a4 == 11);
    CHECK(state.value_8ead34 == 0);

    state.value_8ead34 = 1;
    result = spinwin_spin_reward_step(&state, 0, 1, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_TWO_EXTRA_SPINS);
    CHECK(state.value_41f5a4 == 13);
    CHECK(state.value_8ead34 == 0);

    state.value_8ead34 = -8;
    result = spinwin_spin_reward_step(&state, 0, 9, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_NONE);
    CHECK(state.value_8ead34 == 0);
    CHECK(state.value_41f5a4 == 13);
    CHECK(state.object_value_7c == 9.0f);
    return 0;
}

static int test_update_completion_gate(void)
{
    SpinWinSpinRewardState state = {10, 5, 77, 3.0f};
    SpinWinSpinRewardResult result;

    result = spinwin_spin_reward_step(&state, 1, 2, 399);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_NONE);
    CHECK(result.wrote_value_8ead38 == 0U);
    CHECK(state.value_8ead38 == 77);
    CHECK(state.value_41f5a4 == 10);
    CHECK(state.value_8ead34 == 5);
    CHECK(state.object_value_7c == 3.0f);

    result = spinwin_spin_reward_step(&state, 1, 2, 400);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_SPIN_LABEL);
    CHECK(result.wrote_value_8ead38 == 1U);
    CHECK(state.value_8ead38 == -1);
    CHECK(state.value_41f5a4 == 10);
    CHECK(state.value_8ead34 == 5);
    CHECK(state.object_value_7c == 3.0f);
    return 0;
}

static int test_ignored_events_and_null_state(void)
{
    SpinWinSpinRewardState state = {4, 6, 8, 2.0f};
    SpinWinSpinRewardResult result;

    result = spinwin_spin_reward_step(&state, 2, 0, 400);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_NONE);
    CHECK(result.wrote_object_value_7c == 0U);
    CHECK(result.wrote_value_8ead38 == 0U);
    CHECK(state.value_41f5a4 == 4);
    CHECK(state.value_8ead34 == 6);
    CHECK(state.value_8ead38 == 8);
    CHECK(state.object_value_7c == 2.0f);

    result = spinwin_spin_reward_step(NULL, 0, 0, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_NONE);
    CHECK(result.wrote_object_value_7c == 0U);
    return 0;
}

static int test_32_bit_wrap(void)
{
    SpinWinSpinRewardState state = {INT32_MAX, 0, 0, 0.0f};
    SpinWinSpinRewardResult result;

    result = spinwin_spin_reward_step(&state, 0, 0, 0);
    CHECK(result.message == SPINWIN_SPIN_REWARD_MESSAGE_EXTRA_SPIN);
    CHECK(state.value_41f5a4 == INT32_MIN);
    CHECK(state.value_8ead34 == 0);
    return 0;
}

int main(void)
{
    CHECK(test_one_extra_spin() == 0);
    CHECK(test_two_extra_spins() == 0);
    CHECK(test_lost_spin() == 0);
    CHECK(test_negative_counter_clamp() == 0);
    CHECK(test_update_completion_gate() == 0);
    CHECK(test_ignored_events_and_null_state() == 0);
    CHECK(test_32_bit_wrap() == 0);
    puts("SpinWin Game09 Spin Reward tests: PASS");
    return 0;
}
