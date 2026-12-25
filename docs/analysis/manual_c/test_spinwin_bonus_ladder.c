#include "spinwin_bonus_ladder.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_initial_state_and_prizes(void)
{
    static const uint32_t prizes[SPINWIN_BONUS_LADDER_RUNGS] = {
        100U, 250U, 500U, 750U, 1500U
    };
    SpinWinBonusLadderState ladder;
    uint32_t i;
    uint32_t total = 0U;

    memset(&ladder, 0xA5, sizeof(ladder));
    spinwin_bonus_ladder_init(&ladder);
    CHECK(ladder.rung == 0U);
    CHECK(ladder.phase == 0.99F);
    CHECK(ladder.frame_step == 0.004F);
    CHECK(ladder.completed == 0U);

    for (i = 0U; i < SPINWIN_BONUS_LADDER_RUNGS; ++i) {
        CHECK(spinwin_bonus_ladder_prize_for_rung(i) == prizes[i]);
        total += prizes[i];
    }
    CHECK(total == 3100U);
    CHECK(spinwin_bonus_ladder_prize_for_rung(5U) == 0U);
    spinwin_bonus_ladder_init(NULL);
    return 0;
}

static int test_phase_wrap_and_green_window(void)
{
    SpinWinBonusLadderState ladder;

    spinwin_bonus_ladder_init(&ladder);
    CHECK(spinwin_bonus_ladder_advance_frame(&ladder, 1.0F) ==
          SPINWIN_BONUS_LADDER_CLOCK_ADVANCED);
    CHECK(fabsf(ladder.phase - 0.994F) < 0.000001F);
    CHECK(spinwin_bonus_ladder_is_lamp_green(&ladder, 1.0F) == 1);
    CHECK(spinwin_bonus_ladder_is_lamp_green(&ladder, 0.994F) == 0);

    ladder.phase = 0.998F;
    CHECK(spinwin_bonus_ladder_advance_frame(&ladder, 1.0F) ==
          SPINWIN_BONUS_LADDER_CLOCK_WRAPPED);
    CHECK(fabsf(ladder.phase - 0.002F) < 0.000001F);
    CHECK(spinwin_bonus_ladder_advance_frame(NULL, 1.0F) ==
          SPINWIN_BONUS_LADDER_CLOCK_INVALID);
    CHECK(spinwin_bonus_ladder_advance_frame(&ladder, 0.0F) ==
          SPINWIN_BONUS_LADDER_CLOCK_INVALID);
    return 0;
}

static int test_no_hit_and_lamp_off_do_not_award(void)
{
    SpinWinBonusLadderState ladder;
    uint32_t credits = 77U;
    uint32_t award = 99U;

    spinwin_bonus_ladder_init(&ladder);
    CHECK(spinwin_bonus_ladder_click(&ladder, 0, 0.2F, 0.001F,
                                     &credits, &award) ==
          SPINWIN_BONUS_LADDER_NO_CLICK);
    CHECK(credits == 77U && award == 0U && ladder.rung == 0U);

    ladder.phase = 0.5F;
    CHECK(spinwin_bonus_ladder_click(&ladder, 1, 0.2F, 0.001F,
                                     &credits, &award) ==
          SPINWIN_BONUS_LADDER_LAMP_OFF);
    CHECK(credits == 77U && award == 0U && ladder.rung == 0U);
    return 0;
}

static int test_five_rung_progression(void)
{
    static const uint32_t expected[SPINWIN_BONUS_LADDER_RUNGS] = {
        100U, 250U, 500U, 750U, 1500U
    };
    SpinWinBonusLadderState ladder;
    uint32_t credits = 0U;
    uint32_t award = 0U;
    uint32_t i;

    spinwin_bonus_ladder_init(&ladder);
    ladder.phase = 0.1F;

    for (i = 0U; i < SPINWIN_BONUS_LADDER_RUNGS; ++i) {
        const SpinWinBonusLadderResult expected_result =
            (i + 1U == SPINWIN_BONUS_LADDER_RUNGS)
                ? SPINWIN_BONUS_LADDER_COMPLETED
                : SPINWIN_BONUS_LADDER_PRIZE_AWARDED;

        CHECK(ladder.rung == i);
        CHECK(spinwin_bonus_ladder_click(&ladder, 1, 0.2F, 0.001F,
                                         &credits, &award) ==
              expected_result);
        CHECK(award == expected[i]);
        CHECK(credits == (i == 0U ? 100U :
                          i == 1U ? 350U :
                          i == 2U ? 850U :
                          i == 3U ? 1600U : 3100U));
        if (i < 4U) {
            CHECK(ladder.rung == i + 1U);
            CHECK(fabsf(ladder.frame_step -
                        (0.004F + 0.001F * (float)(i + 1U))) < 0.000001F);
        }
    }

    CHECK(ladder.completed == 1U);
    CHECK(spinwin_bonus_ladder_click(&ladder, 1, 0.2F, 0.001F,
                                     &credits, &award) ==
          SPINWIN_BONUS_LADDER_INVALID_ARGUMENT);
    CHECK(credits == 3100U);
    return 0;
}

static int test_invalid_arguments(void)
{
    SpinWinBonusLadderState ladder;
    uint32_t credits = 0U;
    uint32_t award = 0U;

    spinwin_bonus_ladder_init(&ladder);
    CHECK(spinwin_bonus_ladder_click(NULL, 1, 0.2F, 0.001F,
                                     &credits, &award) ==
          SPINWIN_BONUS_LADDER_INVALID_ARGUMENT);
    CHECK(spinwin_bonus_ladder_click(&ladder, 1, 0.2F, 0.001F,
                                     NULL, &award) ==
          SPINWIN_BONUS_LADDER_INVALID_ARGUMENT);
    CHECK(spinwin_bonus_ladder_click(&ladder, 1, 0.2F, 0.001F,
                                     &credits, NULL) ==
          SPINWIN_BONUS_LADDER_INVALID_ARGUMENT);
    CHECK(spinwin_bonus_ladder_click(&ladder, 1, NAN, 0.001F,
                                     &credits, &award) ==
          SPINWIN_BONUS_LADDER_INVALID_ARGUMENT);
    CHECK(spinwin_bonus_ladder_click(&ladder, 1, 0.2F, INFINITY,
                                     &credits, &award) ==
          SPINWIN_BONUS_LADDER_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_initial_state_and_prizes() == 0);
    CHECK(test_phase_wrap_and_green_window() == 0);
    CHECK(test_no_hit_and_lamp_off_do_not_award() == 0);
    CHECK(test_five_rung_progression() == 0);
    CHECK(test_invalid_arguments() == 0);
    puts("SpinWin bonus-ladder tests: PASS");
    return 0;
}
