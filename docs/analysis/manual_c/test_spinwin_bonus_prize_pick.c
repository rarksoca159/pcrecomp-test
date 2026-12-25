#include "spinwin_bonus_prize_pick.h"

#include <limits.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_prize_choices(void)
{
    static const uint32_t awards[] = {100U, 250U, 500U, 750U};
    static const uint32_t text_addresses[] = {
        UINT32_C(0x00423F20), UINT32_C(0x00423F04),
        UINT32_C(0x00423EE8), UINT32_C(0x00423ECC)
    };
    static const uint32_t refresh_addresses[] = {
        UINT32_C(0x008EA5D0), UINT32_C(0x008EA5D0),
        UINT32_C(0x008EA5F0), UINT32_C(0x008EA5E0)
    };
    static const SpinWinBonusPrizeMessage messages[] = {
        SPINWIN_BONUS_PRIZE_MESSAGE_100_CREDITS,
        SPINWIN_BONUS_PRIZE_MESSAGE_250_CREDITS,
        SPINWIN_BONUS_PRIZE_MESSAGE_500_CREDITS,
        SPINWIN_BONUS_PRIZE_MESSAGE_750_CREDITS
    };
    unsigned i;

    for (i = 0U; i < 4U; ++i) {
        SpinWinBonusPrizeState state = {1000U, -1.0f};
        SpinWinBonusPrizeResult result;

        result = spinwin_bonus_prize_pick_step(
            &state, SPINWIN_BONUS_PRIZE_EVENT_INITIALIZE,
            (int32_t)i, 0);

        CHECK(result.message == messages[i]);
        CHECK(result.message_address == text_addresses[i]);
        CHECK(result.refresh_global_address == refresh_addresses[i]);
        CHECK(result.credits_awarded == awards[i]);
        CHECK(result.wrote_object_value_7c == 1U);
        CHECK(state.object_value_7c == (float)i);
        CHECK(state.value_8eac4c == 1000U + awards[i]);
    }

    return 0;
}

static int test_unknown_selector(void)
{
    SpinWinBonusPrizeState state = {42U, -1.0f};
    SpinWinBonusPrizeResult result;

    result = spinwin_bonus_prize_pick_step(&state, 0, 4, 0);
    CHECK(result.message == SPINWIN_BONUS_PRIZE_MESSAGE_NONE);
    CHECK(result.message_address == 0U);
    CHECK(result.refresh_global_address == 0U);
    CHECK(result.credits_awarded == 0U);
    CHECK(result.wrote_object_value_7c == 1U);
    CHECK(state.object_value_7c == 4.0f);
    CHECK(state.value_8eac4c == 42U);
    return 0;
}

static int test_spin_label_event(void)
{
    SpinWinBonusPrizeState state = {1234U, 8.0f};
    SpinWinBonusPrizeResult result;

    result = spinwin_bonus_prize_pick_step(&state, 1, 3, 499);
    CHECK(result.message == SPINWIN_BONUS_PRIZE_MESSAGE_NONE);
    CHECK(result.message_address == 0U);
    CHECK(result.wrote_object_value_7c == 0U);
    CHECK(state.value_8eac4c == 1234U);
    CHECK(state.object_value_7c == 8.0f);

    result = spinwin_bonus_prize_pick_step(&state, 1, 3, 500);
    CHECK(result.message == SPINWIN_BONUS_PRIZE_MESSAGE_SPIN_LABEL);
    CHECK(result.message_address == UINT32_C(0x00423A38));
    CHECK(result.refresh_global_address == 0U);
    CHECK(result.credits_awarded == 0U);
    CHECK(result.wrote_object_value_7c == 0U);
    CHECK(state.value_8eac4c == 1234U);
    CHECK(state.object_value_7c == 8.0f);
    return 0;
}

static int test_ignored_event(void)
{
    SpinWinBonusPrizeState state = {90U, 6.0f};
    SpinWinBonusPrizeResult result;

    result = spinwin_bonus_prize_pick_step(&state, 2, 0, 500);
    CHECK(result.message == SPINWIN_BONUS_PRIZE_MESSAGE_NONE);
    CHECK(result.wrote_object_value_7c == 0U);
    CHECK(state.value_8eac4c == 90U);
    CHECK(state.object_value_7c == 6.0f);
    return 0;
}

static int test_unsigned_32_bit_wrap(void)
{
    SpinWinBonusPrizeState state = {UINT32_MAX - 49U, 0.0f};
    SpinWinBonusPrizeResult result;

    result = spinwin_bonus_prize_pick_step(&state, 0, 0, 0);
    CHECK(result.credits_awarded == 100U);
    CHECK(state.value_8eac4c == 50U);
    return 0;
}

static int test_null_state(void)
{
    SpinWinBonusPrizeResult result;

    result = spinwin_bonus_prize_pick_step(NULL, 0, 0, 0);
    CHECK(result.message == SPINWIN_BONUS_PRIZE_MESSAGE_NONE);
    CHECK(result.message_address == 0U);
    CHECK(result.credits_awarded == 0U);
    return 0;
}

int main(void)
{
    CHECK(test_prize_choices() == 0);
    CHECK(test_unknown_selector() == 0);
    CHECK(test_spin_label_event() == 0);
    CHECK(test_ignored_event() == 0);
    CHECK(test_unsigned_32_bit_wrap() == 0);
    CHECK(test_null_state() == 0);
    puts("SpinWin Game10 Bonus Prize Pick tests: PASS");
    return 0;
}
