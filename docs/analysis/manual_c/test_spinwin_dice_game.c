#include "spinwin_dice_game.h"

#include <math.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_initial_speed(void)
{
    float speed = 0.0F;

    CHECK(spinwin_dice_start_speed(0.0, &speed) == SPINWIN_DICE_OK);
    CHECK(speed == 0.05F);
    CHECK(spinwin_dice_start_speed(0.5, &speed) == SPINWIN_DICE_OK);
    CHECK(fabsf(speed - 0.065F) < 0.000001F);
    CHECK(spinwin_dice_start_speed(0.999999, &speed) == SPINWIN_DICE_OK);
    CHECK(speed > 0.079F && speed < 0.08F);
    CHECK(spinwin_dice_start_speed(1.0, &speed) ==
          SPINWIN_DICE_INVALID_VALUE);
    CHECK(spinwin_dice_start_speed(0.5, NULL) ==
          SPINWIN_DICE_INVALID_ARGUMENT);
    return 0;
}

static int test_weighted_face_rewards(void)
{
    uint32_t award = 0U;

    CHECK(spinwin_dice_face_award(0U, 6U, &award) == SPINWIN_DICE_OK);
    CHECK(award == 600U);
    CHECK(spinwin_dice_face_award(1U, 6U, &award) == SPINWIN_DICE_OK);
    CHECK(award == 1200U);
    CHECK(spinwin_dice_face_award(2U, 6U, &award) == SPINWIN_DICE_OK);
    CHECK(award == 1800U);
    CHECK(600U + 1200U + 1800U == SPINWIN_DICE_MAX_TOTAL_REWARD);
    CHECK(spinwin_dice_face_award(3U, 6U, &award) ==
          SPINWIN_DICE_OUT_OF_RANGE);
    CHECK(spinwin_dice_face_award(0U, 0U, &award) ==
          SPINWIN_DICE_OUT_OF_RANGE);
    CHECK(spinwin_dice_face_award(0U, 7U, &award) ==
          SPINWIN_DICE_OUT_OF_RANGE);
    return 0;
}

static int test_phase_wrap_and_face_award(void)
{
    SpinWinDieState die = {5.8F, 0.4F, 0U, false};
    uint32_t award = 99U;

    CHECK(spinwin_dice_step(&die, 2U, &award) == SPINWIN_DICE_OK);
    CHECK(fabsf(die.phase - 0.2F) < 0.00001F);
    CHECK(fabsf(die.speed - 0.398F) < 0.00001F);
    CHECK(!die.stopped);
    CHECK(award == 0U);
    return 0;
}

static int test_stop_threshold_and_award(void)
{
    SpinWinDieState die = {5.0F, 0.009F, 0U, false};
    uint32_t award = 0U;

    CHECK(spinwin_dice_step(&die, 0U, &award) == SPINWIN_DICE_OK);
    CHECK(die.stopped);
    CHECK(die.speed == 0.0F);
    CHECK(die.face == 6U);
    CHECK(award == 600U);

    /* A stopped die cannot award the same face again. */
    CHECK(spinwin_dice_step(&die, 0U, &award) == SPINWIN_DICE_OK);
    CHECK(award == 0U);
    return 0;
}

static int test_zero_speed_does_not_trigger_stop_branch(void)
{
    SpinWinDieState die = {2.5F, 0.0F, 0U, false};
    uint32_t award = 123U;

    CHECK(spinwin_dice_step(&die, 1U, &award) == SPINWIN_DICE_OK);
    CHECK(die.phase == 2.5F);
    CHECK(die.speed == 0.0F);
    CHECK(!die.stopped);
    CHECK(award == 0U);
    return 0;
}

static int test_invalid_state(void)
{
    SpinWinDieState die = {6.0F, 0.1F, 0U, false};
    uint32_t award = 0U;

    CHECK(spinwin_dice_step(&die, 0U, &award) ==
          SPINWIN_DICE_INVALID_VALUE);
    CHECK(spinwin_dice_step(&die, 3U, &award) ==
          SPINWIN_DICE_OUT_OF_RANGE);
    CHECK(spinwin_dice_step(NULL, 0U, &award) ==
          SPINWIN_DICE_INVALID_ARGUMENT);
    CHECK(spinwin_dice_step(&die, 0U, NULL) ==
          SPINWIN_DICE_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_initial_speed() == 0);
    CHECK(test_weighted_face_rewards() == 0);
    CHECK(test_phase_wrap_and_face_award() == 0);
    CHECK(test_stop_threshold_and_award() == 0);
    CHECK(test_zero_speed_does_not_trigger_stop_branch() == 0);
    CHECK(test_invalid_state() == 0);
    puts("SpinWin dice-game tests: PASS");
    return 0;
}
