#include "spinwin_horse_race.h"

#include <math.h>
#include <stddef.h>

static int horse_is_ranked(
    const SpinWinHorseRaceState *race,
    uint32_t horse_index)
{
    uint32_t place;

    for (place = 0U; place < SPINWIN_HORSE_RACE_COUNT; ++place) {
        if (race->finish_order[place] == (int32_t)horse_index) {
            return 1;
        }
    }
    return 0;
}

SpinWinHorseRaceResult spinwin_horse_race_init(
    SpinWinHorseRaceState *race)
{
    uint32_t i;

    if (race == NULL) {
        return SPINWIN_HORSE_RACE_INVALID_ARGUMENT;
    }

    for (i = 0U; i < SPINWIN_HORSE_RACE_COUNT; ++i) {
        race->horse_lane[i] = (float)i;
        race->finish_order[i] = -1;
    }
    race->selected_horse = -1;
    return SPINWIN_HORSE_RACE_OK;
}

SpinWinHorseRaceResult spinwin_horse_race_select(
    SpinWinHorseRaceState *race,
    uint32_t horse_index)
{
    if (race == NULL) {
        return SPINWIN_HORSE_RACE_INVALID_ARGUMENT;
    }
    if (horse_index >= SPINWIN_HORSE_RACE_COUNT) {
        return SPINWIN_HORSE_RACE_OUT_OF_RANGE;
    }
    if (race->selected_horse != -1) {
        return SPINWIN_HORSE_RACE_INVALID_VALUE;
    }

    race->selected_horse = (int32_t)horse_index;
    return SPINWIN_HORSE_RACE_OK;
}

uint32_t spinwin_horse_race_award_for_place(uint32_t place)
{
    switch (place) {
    case 1U:
        return SPINWIN_HORSE_RACE_FIRST_PRIZE;
    case 2U:
        return SPINWIN_HORSE_RACE_SECOND_PRIZE;
    case 3U:
        return SPINWIN_HORSE_RACE_THIRD_PRIZE;
    default:
        return 0U;
    }
}

SpinWinHorseRaceResult spinwin_horse_race_step(
    SpinWinHorseRaceState *race,
    const double random_units[SPINWIN_HORSE_RACE_COUNT],
    uint32_t *new_finishers,
    uint32_t *selected_place,
    uint32_t *selected_award)
{
    uint32_t i;
    uint32_t finish_count = 0U;
    uint32_t player_place = 0U;
    uint32_t player_award = 0U;

    if (race == NULL || random_units == NULL || new_finishers == NULL ||
        selected_place == NULL || selected_award == NULL) {
        return SPINWIN_HORSE_RACE_INVALID_ARGUMENT;
    }
    if (race->selected_horse < 0 ||
        race->selected_horse >= (int32_t)SPINWIN_HORSE_RACE_COUNT) {
        *new_finishers = 0U;
        *selected_place = 0U;
        *selected_award = 0U;
        return race->selected_horse == -1 ? SPINWIN_HORSE_RACE_OK
                                          : SPINWIN_HORSE_RACE_INVALID_VALUE;
    }
    if (!isfinite(race->animation_clock) ||
        !isfinite(race->elapsed_clock) ||
        race->animation_clock < 0.0F ||
        race->elapsed_clock < 0.0F) {
        return SPINWIN_HORSE_RACE_INVALID_VALUE;
    }

    for (i = 0U; i < SPINWIN_HORSE_RACE_COUNT; ++i) {
        if (!isfinite(race->horse_progress[i]) ||
            !isfinite(race->horse_speed[i]) ||
            !isfinite(random_units[i]) || random_units[i] < 0.0 ||
            random_units[i] >= 1.0) {
            return SPINWIN_HORSE_RACE_INVALID_VALUE;
        }
    }

    race->elapsed_clock += SPINWIN_HORSE_RACE_FRAME_STEP;
    race->animation_clock += SPINWIN_HORSE_RACE_FRAME_STEP;
    if (race->animation_clock >= SPINWIN_HORSE_RACE_ANIMATION_WRAP) {
        race->animation_clock -= SPINWIN_HORSE_RACE_ANIMATION_WRAP;
    }

    for (i = 0U; i < SPINWIN_HORSE_RACE_COUNT; ++i) {
        const double exact_progress =
            (double)race->horse_progress[i] + (double)race->horse_speed[i];
        const double finish_measure =
            exact_progress + (double)race->elapsed_clock +
            SPINWIN_HORSE_RACE_FINISH_OFFSET;
        double next_speed;
        uint32_t place;

        race->horse_progress[i] = (float)exact_progress;

        if (!horse_is_ranked(race, i) &&
            finish_measure >= SPINWIN_HORSE_RACE_FINISH_LINE) {
            for (place = 0U; place < SPINWIN_HORSE_RACE_COUNT; ++place) {
                if (race->finish_order[place] < 0) {
                    race->finish_order[place] = (int32_t)i;
                    ++finish_count;
                    if ((int32_t)i == race->selected_horse) {
                        player_place = place + 1U;
                        player_award =
                            spinwin_horse_race_award_for_place(player_place);
                    }
                    break;
                }
            }
        }

        next_speed = (double)race->horse_speed[i] +
                     random_units[i] * SPINWIN_HORSE_RACE_SPEED_RANDOM_SCALE -
                     SPINWIN_HORSE_RACE_SPEED_RANDOM_BIAS;
        if (next_speed > (double)SPINWIN_HORSE_RACE_SPEED_MAX) {
            next_speed = (double)SPINWIN_HORSE_RACE_SPEED_MAX;
        }
        if (next_speed < (double)SPINWIN_HORSE_RACE_SPEED_MIN) {
            next_speed = (double)SPINWIN_HORSE_RACE_SPEED_MIN;
        }

        race->horse_speed[i] = (float)next_speed;
        if (race->horse_progress[i] < -50.0F) {
            race->horse_speed[i] = 0.01F;
        }
        if (race->horse_progress[i] > 100.0F) {
            uint32_t j;

            /* The original loop subtracts 0.01 from every horse's speed. */
            for (j = 0U; j < SPINWIN_HORSE_RACE_COUNT; ++j) {
                race->horse_speed[j] =
                    (float)((double)race->horse_speed[j] - 0.01);
            }
        }
    }

    *new_finishers = finish_count;
    *selected_place = player_place;
    *selected_award = player_award;
    return SPINWIN_HORSE_RACE_OK;
}
