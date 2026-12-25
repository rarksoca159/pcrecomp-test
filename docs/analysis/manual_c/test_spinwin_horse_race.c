#include "spinwin_horse_race.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void prepare_race(SpinWinHorseRaceState *race, uint32_t selected)
{
    memset(race, 0, sizeof(*race));
    (void)spinwin_horse_race_init(race);
    (void)spinwin_horse_race_select(race, selected);
}

static int test_init_and_selection(void)
{
    SpinWinHorseRaceState race;
    uint32_t i;

    memset(&race, 0, sizeof(race));
    CHECK(spinwin_horse_race_init(&race) == SPINWIN_HORSE_RACE_OK);
    CHECK(race.selected_horse == -1);
    for (i = 0U; i < SPINWIN_HORSE_RACE_COUNT; ++i) {
        CHECK(race.horse_lane[i] == (float)i);
        CHECK(race.finish_order[i] == -1);
        CHECK(race.horse_progress[i] == 0.0F);
        CHECK(race.horse_speed[i] == 0.0F);
    }
    CHECK(spinwin_horse_race_select(&race, 2U) == SPINWIN_HORSE_RACE_OK);
    CHECK(race.selected_horse == 2);
    CHECK(spinwin_horse_race_select(&race, 1U) ==
          SPINWIN_HORSE_RACE_INVALID_VALUE);
    CHECK(spinwin_horse_race_select(&race, 4U) ==
          SPINWIN_HORSE_RACE_OUT_OF_RANGE);
    CHECK(spinwin_horse_race_init(NULL) ==
          SPINWIN_HORSE_RACE_INVALID_ARGUMENT);
    return 0;
}

static int test_unselected_race_does_not_advance(void)
{
    SpinWinHorseRaceState race;
    const double randoms[SPINWIN_HORSE_RACE_COUNT] = {0.5, 0.5, 0.5, 0.5};
    uint32_t finishers = 99U;
    uint32_t place = 99U;
    uint32_t award = 99U;

    memset(&race, 0, sizeof(race));
    CHECK(spinwin_horse_race_init(&race) == SPINWIN_HORSE_RACE_OK);
    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_OK);
    CHECK(race.elapsed_clock == 0.0F);
    CHECK(race.animation_clock == 0.0F);
    CHECK(finishers == 0U && place == 0U && award == 0U);
    return 0;
}

static int test_clock_wrap_and_motion_order(void)
{
    SpinWinHorseRaceState race;
    const double randoms[SPINWIN_HORSE_RACE_COUNT] = {0.5, 0.5, 0.5, 0.5};
    uint32_t finishers = 0U;
    uint32_t place = 0U;
    uint32_t award = 0U;

    prepare_race(&race, 0U);
    race.animation_clock = 147.8F;
    race.horse_progress[0] = 5.0F;
    race.horse_speed[0] = 0.02F;
    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_OK);
    CHECK(fabsf(race.elapsed_clock - 0.4F) < 0.000001F);
    CHECK(fabsf(race.animation_clock - 0.2F) < 0.0001F);
    CHECK(fabsf(race.horse_progress[0] - 5.02F) < 0.00001F);
    CHECK(fabsf(race.horse_speed[0] - 0.02F) < 0.000001F);
    CHECK(finishers == 0U && place == 0U && award == 0U);
    return 0;
}

static int test_speed_random_walk_and_clamps(void)
{
    SpinWinHorseRaceState race;
    const double random_low[SPINWIN_HORSE_RACE_COUNT] = {0.0, 0.0, 0.0, 0.0};
    const double random_high[SPINWIN_HORSE_RACE_COUNT] = {
        0.999999, 0.999999, 0.999999, 0.999999
    };
    uint32_t finishers = 0U;
    uint32_t place = 0U;
    uint32_t award = 0U;

    prepare_race(&race, 0U);
    race.horse_speed[0] = 0.02F;
    CHECK(spinwin_horse_race_step(&race, random_low, &finishers, &place,
                                  &award) == SPINWIN_HORSE_RACE_OK);
    CHECK(fabsf(race.horse_speed[0] - 0.015F) < 0.000001F);

    race.horse_speed[0] = 0.069F;
    CHECK(spinwin_horse_race_step(&race, random_high, &finishers, &place,
                                  &award) == SPINWIN_HORSE_RACE_OK);
    CHECK(race.horse_speed[0] == SPINWIN_HORSE_RACE_SPEED_MAX);

    race.horse_speed[0] = -0.049F;
    CHECK(spinwin_horse_race_step(&race, random_low, &finishers, &place,
                                  &award) == SPINWIN_HORSE_RACE_OK);
    CHECK(race.horse_speed[0] == SPINWIN_HORSE_RACE_SPEED_MIN);

    race.horse_progress[0] = -51.0F;
    CHECK(spinwin_horse_race_step(&race, random_low, &finishers, &place,
                                  &award) == SPINWIN_HORSE_RACE_OK);
    CHECK(fabsf(race.horse_speed[0] - 0.01F) < 0.000001F);

    prepare_race(&race, 0U);
    race.horse_progress[0] = 101.0F;
    race.horse_speed[0] = 0.02F;
    race.horse_speed[1] = 0.02F;
    race.horse_speed[2] = 0.02F;
    race.horse_speed[3] = 0.02F;
    CHECK(spinwin_horse_race_step(&race, random_low, &finishers, &place,
                                  &award) == SPINWIN_HORSE_RACE_OK);
    CHECK(fabsf(race.horse_speed[0] - 0.005F) < 0.000001F);
    CHECK(fabsf(race.horse_speed[1] - 0.005F) < 0.000001F);
    CHECK(fabsf(race.horse_speed[2] - 0.005F) < 0.000001F);
    CHECK(fabsf(race.horse_speed[3] - 0.005F) < 0.000001F);
    CHECK(fabsf(race.horse_progress[1] - 0.01F) < 0.000001F);
    return 0;
}

static int test_finish_order_and_prizes(void)
{
    static const uint32_t expected_awards[SPINWIN_HORSE_RACE_COUNT] = {
        SPINWIN_HORSE_RACE_FIRST_PRIZE,
        SPINWIN_HORSE_RACE_SECOND_PRIZE,
        SPINWIN_HORSE_RACE_THIRD_PRIZE,
        0U
    };
    const double randoms[SPINWIN_HORSE_RACE_COUNT] = {0.5, 0.5, 0.5, 0.5};
    uint32_t selected;

    for (selected = 0U; selected < SPINWIN_HORSE_RACE_COUNT; ++selected) {
        SpinWinHorseRaceState race;
        uint32_t finishers = 0U;
        uint32_t place = 0U;
        uint32_t award = 0U;
        uint32_t i;

        prepare_race(&race, selected);
        race.elapsed_clock = 1178.0F;
        CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place,
                                      &award) == SPINWIN_HORSE_RACE_OK);
        CHECK(finishers == 4U);
        CHECK(place == selected + 1U);
        CHECK(award == expected_awards[selected]);
        for (i = 0U; i < SPINWIN_HORSE_RACE_COUNT; ++i) {
            CHECK(race.finish_order[i] == (int32_t)i);
        }
        CHECK(spinwin_horse_race_award_for_place(selected + 1U) ==
              expected_awards[selected]);
    }
    CHECK(spinwin_horse_race_award_for_place(0U) == 0U);
    CHECK(spinwin_horse_race_award_for_place(5U) == 0U);
    return 0;
}

static int test_finish_line_boundary_and_no_duplicate_finishes(void)
{
    SpinWinHorseRaceState race;
    const double randoms[SPINWIN_HORSE_RACE_COUNT] = {0.5, 0.5, 0.5, 0.5};
    uint32_t finishers = 0U;
    uint32_t place = 0U;
    uint32_t award = 0U;

    prepare_race(&race, 0U);
    race.elapsed_clock = 1177.5F;
    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_OK);
    CHECK(finishers == 0U);

    race.elapsed_clock = 1178.0F;
    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_OK);
    CHECK(finishers == 4U);
    CHECK(place == 1U && award == SPINWIN_HORSE_RACE_FIRST_PRIZE);

    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_OK);
    CHECK(finishers == 0U && place == 0U && award == 0U);
    return 0;
}

static int test_invalid_inputs(void)
{
    SpinWinHorseRaceState race;
    double randoms[SPINWIN_HORSE_RACE_COUNT] = {0.5, 0.5, 0.5, 0.5};
    uint32_t finishers = 0U;
    uint32_t place = 0U;
    uint32_t award = 0U;

    prepare_race(&race, 0U);
    randoms[2] = 1.0;
    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_INVALID_VALUE);
    randoms[2] = 0.5;
    CHECK(spinwin_horse_race_step(NULL, randoms, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_INVALID_ARGUMENT);
    CHECK(spinwin_horse_race_step(&race, NULL, &finishers, &place, &award)
          == SPINWIN_HORSE_RACE_INVALID_ARGUMENT);
    CHECK(spinwin_horse_race_step(&race, randoms, NULL, &place, &award)
          == SPINWIN_HORSE_RACE_INVALID_ARGUMENT);
    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, NULL, &award)
          == SPINWIN_HORSE_RACE_INVALID_ARGUMENT);
    CHECK(spinwin_horse_race_step(&race, randoms, &finishers, &place, NULL)
          == SPINWIN_HORSE_RACE_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_init_and_selection() == 0);
    CHECK(test_unselected_race_does_not_advance() == 0);
    CHECK(test_clock_wrap_and_motion_order() == 0);
    CHECK(test_speed_random_walk_and_clamps() == 0);
    CHECK(test_finish_order_and_prizes() == 0);
    CHECK(test_finish_line_boundary_and_no_duplicate_finishes() == 0);
    CHECK(test_invalid_inputs() == 0);
    puts("SpinWin horse-race tests: PASS");
    return 0;
}
