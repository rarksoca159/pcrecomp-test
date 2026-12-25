#include "spinwin_golden_star.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_target_selection(void)
{
    SpinWinGoldenStarState state;

    assert(spinwin_golden_star_init(&state, 0.0, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(state.target_index == 0U);

    assert(spinwin_golden_star_init(&state, 0.0625, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(state.target_index == 1U);

    assert(spinwin_golden_star_init(&state, 0.999999, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(state.target_index == 15U);

    assert(spinwin_golden_star_init(&state, -0.01, 16.0) ==
           SPINWIN_GOLDEN_STAR_INVALID_RANDOM);
    assert(spinwin_golden_star_init(&state, 1.0, 16.0) ==
           SPINWIN_GOLDEN_STAR_INVALID_RANDOM);
    assert(spinwin_golden_star_init(&state, 0.5, 0.0) ==
           SPINWIN_GOLDEN_STAR_INVALID_RANDOM);
    assert(spinwin_golden_star_init(&state, 0.5, 17.0) ==
           SPINWIN_GOLDEN_STAR_INVALID_RANDOM);
    assert(spinwin_golden_star_init(NULL, 0.5, 16.0) ==
           SPINWIN_GOLDEN_STAR_INVALID_ARGUMENT);
}

static void test_first_pick_maximum_prize(void)
{
    SpinWinGoldenStarState state;
    uint32_t bonus_credits = 0U;
    uint32_t awarded = 0U;
    uint32_t i;

    assert(spinwin_golden_star_init(&state, 0.0, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(spinwin_golden_star_remaining_covered(&state) == 16U);
    assert(spinwin_golden_star_pick(&state, 0U) ==
           SPINWIN_GOLDEN_STAR_PICK_FOUND);
    assert(spinwin_golden_star_remaining_covered(&state) == 15U);

    for (i = 0U; i < 15U; ++i) {
        assert(spinwin_golden_star_update(
                   &state, &bonus_credits, &awarded) ==
               SPINWIN_GOLDEN_STAR_UPDATE_DOOR_REVEALED);
        assert(awarded == 100U);
        assert(state.bonus_revealed[i + 1U] == 1U);
        assert(bonus_credits == (i + 1U) * 100U);
        assert(spinwin_golden_star_remaining_covered(&state) ==
               14U - i);
    }

    assert(spinwin_golden_star_update(
               &state, &bonus_credits, &awarded) ==
           SPINWIN_GOLDEN_STAR_UPDATE_COMPLETED);
    assert(awarded == 0U);
    assert(state.finished == 1U);
    assert(bonus_credits == 1500U);
    assert(spinwin_golden_star_update(
               &state, &bonus_credits, &awarded) ==
           SPINWIN_GOLDEN_STAR_UPDATE_ALREADY_COMPLETED);
    assert(spinwin_golden_star_pick(&state, 1U) ==
           SPINWIN_GOLDEN_STAR_PICK_ALREADY_RESOLVED);
}

static void test_wrong_pick_reduces_reward(void)
{
    SpinWinGoldenStarState state;
    uint32_t bonus_credits = 25U;
    uint32_t awarded = 0U;
    uint32_t i;

    assert(spinwin_golden_star_init(&state, 0.5, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(state.target_index == 8U);
    assert(spinwin_golden_star_pick(&state, 0U) ==
           SPINWIN_GOLDEN_STAR_PICK_WRONG);
    assert(spinwin_golden_star_pick(&state, 0U) ==
           SPINWIN_GOLDEN_STAR_PICK_ALREADY_REVEALED);
    assert(spinwin_golden_star_remaining_covered(&state) == 15U);

    assert(spinwin_golden_star_pick(&state, 8U) ==
           SPINWIN_GOLDEN_STAR_PICK_FOUND);
    assert(spinwin_golden_star_remaining_covered(&state) == 14U);

    for (i = 0U; i < 14U; ++i) {
        assert(spinwin_golden_star_update(
                   &state, &bonus_credits, &awarded) ==
               SPINWIN_GOLDEN_STAR_UPDATE_DOOR_REVEALED);
        assert(awarded == 100U);
    }

    assert(spinwin_golden_star_update(
               &state, &bonus_credits, &awarded) ==
           SPINWIN_GOLDEN_STAR_UPDATE_COMPLETED);
    assert(bonus_credits == 1425U);
}

static void test_last_pick_has_no_remaining_door_prize(void)
{
    SpinWinGoldenStarState state;
    uint32_t bonus_credits = 0U;
    uint32_t awarded = 99U;
    uint32_t i;

    assert(spinwin_golden_star_init(&state, 0.999, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(state.target_index == 15U);

    for (i = 0U; i < 15U; ++i) {
        assert(spinwin_golden_star_pick(&state, i) ==
               SPINWIN_GOLDEN_STAR_PICK_WRONG);
    }
    assert(spinwin_golden_star_remaining_covered(&state) == 1U);
    assert(spinwin_golden_star_pick(&state, 15U) ==
           SPINWIN_GOLDEN_STAR_PICK_FOUND);
    assert(spinwin_golden_star_remaining_covered(&state) == 0U);

    assert(spinwin_golden_star_update(
               &state, &bonus_credits, &awarded) ==
           SPINWIN_GOLDEN_STAR_UPDATE_COMPLETED);
    assert(awarded == 0U);
    assert(bonus_credits == 0U);
}

static void test_credit_accumulator_wraps_as_uint32(void)
{
    SpinWinGoldenStarState state;
    uint32_t bonus_credits = UINT32_MAX - 50U;
    uint32_t awarded = 0U;

    assert(spinwin_golden_star_init(&state, 0.0, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(spinwin_golden_star_pick(&state, 0U) ==
           SPINWIN_GOLDEN_STAR_PICK_FOUND);
    assert(spinwin_golden_star_update(
               &state, &bonus_credits, &awarded) ==
           SPINWIN_GOLDEN_STAR_UPDATE_DOOR_REVEALED);
    assert(awarded == 100U);
    assert(bonus_credits == 49U);
}

static void test_invalid_arguments(void)
{
    SpinWinGoldenStarState state;
    uint32_t credits = 0U;
    uint32_t awarded = 0U;

    assert(spinwin_golden_star_init(&state, 0.25, 16.0) ==
           SPINWIN_GOLDEN_STAR_OK);
    assert(spinwin_golden_star_pick(NULL, 0U) ==
           SPINWIN_GOLDEN_STAR_PICK_INVALID_ARGUMENT);
    assert(spinwin_golden_star_pick(&state, 16U) ==
           SPINWIN_GOLDEN_STAR_PICK_OUT_OF_RANGE);
    assert(spinwin_golden_star_update(NULL, &credits, &awarded) ==
           SPINWIN_GOLDEN_STAR_UPDATE_INVALID);
    assert(spinwin_golden_star_update(&state, NULL, &awarded) ==
           SPINWIN_GOLDEN_STAR_UPDATE_INVALID);
    assert(spinwin_golden_star_update(&state, &credits, NULL) ==
           SPINWIN_GOLDEN_STAR_UPDATE_INVALID);
    assert(spinwin_golden_star_remaining_covered(NULL) == 0U);
}

int main(void)
{
    test_target_selection();
    test_first_pick_maximum_prize();
    test_wrong_pick_reduces_reward();
    test_last_pick_has_no_remaining_door_prize();
    test_credit_accumulator_wraps_as_uint32();
    test_invalid_arguments();

    puts("SpinWin Golden Star tests: PASS");
    return 0;
}
