#ifndef SPINWIN_HORSE_RACE_H
#define SPINWIN_HORSE_RACE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_HORSE_RACE_COUNT 4U
#define SPINWIN_HORSE_RACE_FRAME_STEP 0.4F
#define SPINWIN_HORSE_RACE_ANIMATION_WRAP 148.0F
#define SPINWIN_HORSE_RACE_FINISH_LINE 1242.0
#define SPINWIN_HORSE_RACE_FINISH_OFFSET 64.0
#define SPINWIN_HORSE_RACE_SPEED_RANDOM_SCALE 0.01
#define SPINWIN_HORSE_RACE_SPEED_RANDOM_BIAS 0.005
#define SPINWIN_HORSE_RACE_SPEED_MIN (-0.05F)
#define SPINWIN_HORSE_RACE_SPEED_MAX 0.07F

#define SPINWIN_HORSE_RACE_FIRST_PRIZE 4000U
#define SPINWIN_HORSE_RACE_SECOND_PRIZE 750U
#define SPINWIN_HORSE_RACE_THIRD_PRIZE 250U

typedef enum SpinWinHorseRaceResult {
    SPINWIN_HORSE_RACE_OK = 0,
    SPINWIN_HORSE_RACE_INVALID_ARGUMENT = 1,
    SPINWIN_HORSE_RACE_INVALID_VALUE = 2,
    SPINWIN_HORSE_RACE_OUT_OF_RANGE = 3
} SpinWinHorseRaceResult;

typedef struct SpinWinHorseRaceState {
    float animation_clock; /* Original game object +0xB8. */
    float elapsed_clock;   /* Original game object +0xBC. */
    float horse_progress[SPINWIN_HORSE_RACE_COUNT]; /* +0xC0..+0xCF. */
    float horse_speed[SPINWIN_HORSE_RACE_COUNT];    /* +0xD0..+0xDF. */
    float horse_lane[SPINWIN_HORSE_RACE_COUNT];     /* +0xE0..+0xEF. */
    int32_t selected_horse;                         /* +0xF0; -1 until chosen. */
    int32_t finish_order[SPINWIN_HORSE_RACE_COUNT]; /* +0xF4..+0x100. */
} SpinWinHorseRaceState;

/*
 * Reproduces the explicit writes in Game04 event 0. The original callback
 * writes lane indices, clears the selected-horse field, and clears the four
 * finish slots. It does not itself clear the clocks, progress or speed
 * arrays; callers should zero-initialize a new state object before calling.
 */
SpinWinHorseRaceResult spinwin_horse_race_init(
    SpinWinHorseRaceState *race);

/* Records the player's horse choice (0..3), once per race. */
SpinWinHorseRaceResult spinwin_horse_race_select(
    SpinWinHorseRaceState *race,
    uint32_t horse_index);

/* Returns the prize for a finishing place; fourth place pays zero. */
uint32_t spinwin_horse_race_award_for_place(uint32_t place);

/*
 * Applies one Game04 event-1 update. random_units must contain the four
 * successive outputs of the original 0x0040F2B0 random helper, each in [0,1).
 *
 * Per horse, the original order is:
 *   progress += old speed;
 *   test progress + elapsed_clock + 64 >= 1242;
 *   speed += random * 0.01 - 0.005;
 *   clamp speed to [-0.05, 0.07];
 *   force the current horse's speed to +0.01 below -50 progress;
 *   subtract 0.01 from all four speeds above +100 progress.
 *
 * The all-horse slowdown happens immediately inside the horse loop, so it can
 * affect later horses' progress updates during the same callback.
 * Horses are processed in index order, so simultaneous finish crossings are
 * ranked in that order. selected_place is 0 until the selected horse finishes.
 */
SpinWinHorseRaceResult spinwin_horse_race_step(
    SpinWinHorseRaceState *race,
    const double random_units[SPINWIN_HORSE_RACE_COUNT],
    uint32_t *new_finishers,
    uint32_t *selected_place,
    uint32_t *selected_award);

#ifdef __cplusplus
}
#endif

#endif
