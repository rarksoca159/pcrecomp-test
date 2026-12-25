#ifndef SPINWIN_GOLDEN_STAR_H
#define SPINWIN_GOLDEN_STAR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_GOLDEN_STAR_DOORS 16U
#define SPINWIN_GOLDEN_STAR_CREDITS_PER_DOOR 100U

typedef enum SpinWinGoldenStarStatus {
    SPINWIN_GOLDEN_STAR_INVALID_ARGUMENT = -1,
    SPINWIN_GOLDEN_STAR_OK = 0,
    SPINWIN_GOLDEN_STAR_INVALID_RANDOM = 1
} SpinWinGoldenStarStatus;

typedef enum SpinWinGoldenStarPickResult {
    SPINWIN_GOLDEN_STAR_PICK_INVALID_ARGUMENT = -1,
    SPINWIN_GOLDEN_STAR_PICK_WRONG = 0,
    SPINWIN_GOLDEN_STAR_PICK_FOUND = 1,
    SPINWIN_GOLDEN_STAR_PICK_OUT_OF_RANGE = 2,
    SPINWIN_GOLDEN_STAR_PICK_ALREADY_REVEALED = 3,
    SPINWIN_GOLDEN_STAR_PICK_ALREADY_RESOLVED = 4
} SpinWinGoldenStarPickResult;

typedef enum SpinWinGoldenStarUpdateResult {
    SPINWIN_GOLDEN_STAR_UPDATE_INVALID = -1,
    SPINWIN_GOLDEN_STAR_UPDATE_IDLE = 0,
    SPINWIN_GOLDEN_STAR_UPDATE_DOOR_REVEALED = 1,
    SPINWIN_GOLDEN_STAR_UPDATE_COMPLETED = 2,
    SPINWIN_GOLDEN_STAR_UPDATE_ALREADY_COMPLETED = 3
} SpinWinGoldenStarUpdateResult;

typedef struct SpinWinGoldenStarState {
    /* Original object offsets +0xB8..+0xC7: manually picked doors. */
    uint8_t picked[SPINWIN_GOLDEN_STAR_DOORS];

    /* Original object offsets +0xC8..+0xD7: post-win automatic reveals. */
    uint8_t bonus_revealed[SPINWIN_GOLDEN_STAR_DOORS];

    /* Original object offset +0xD8: zero-based target door. */
    uint32_t target_index;

    /* The original +0xDC flag is nonzero during the post-win reveal phase. */
    uint8_t won;
    uint8_t finished;
} SpinWinGoldenStarState;

/*
 * Initializes a fresh board and reproduces trunc(random_unit * target_scale).
 * The original scale is the double at 0x0041D2D8; its exact binary value has
 * not yet been decoded. The 16-position instruction/board implies 16.0.
 * random_unit must be in [0, 1), and target_scale must produce index 0..15.
 */
SpinWinGoldenStarStatus spinwin_golden_star_init(
    SpinWinGoldenStarState *state,
    double random_unit,
    double target_scale);

/*
 * Applies a click after the original 4x4 board hit-test has selected an index.
 * Wrong picks are remembered; the target pick starts the reward phase.
 */
SpinWinGoldenStarPickResult spinwin_golden_star_pick(
    SpinWinGoldenStarState *state,
    uint32_t door_index);

/*
 * Runs one event-1 post-win step. Exactly one previously covered door is
 * marked as automatically revealed and 100 credits are added per call.
 * bonus_credits is the original accumulator at 0x008EAD08.
 */
SpinWinGoldenStarUpdateResult spinwin_golden_star_update(
    SpinWinGoldenStarState *state,
    uint32_t *bonus_credits,
    uint32_t *awarded_credits);

/* Counts doors not yet picked or automatically revealed. */
uint32_t spinwin_golden_star_remaining_covered(
    const SpinWinGoldenStarState *state);

#ifdef __cplusplus
}
#endif

#endif
