#ifndef SPINWIN_DICE_GAME_H
#define SPINWIN_DICE_GAME_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DICE_COUNT 3U
#define SPINWIN_DICE_FACE_COUNT 6U
#define SPINWIN_DICE_INITIAL_SPEED_MIN 0.05F
#define SPINWIN_DICE_INITIAL_SPEED_RANGE 0.03F
#define SPINWIN_DICE_SPEED_DAMPING 0.995F
#define SPINWIN_DICE_STOP_SPEED 0.01F
#define SPINWIN_DICE_REWARD_PER_FACE 100U
#define SPINWIN_DICE_MAX_TOTAL_REWARD 3600U

typedef enum SpinWinDiceResult {
    SPINWIN_DICE_OK = 0,
    SPINWIN_DICE_INVALID_ARGUMENT = 1,
    SPINWIN_DICE_INVALID_VALUE = 2,
    SPINWIN_DICE_OUT_OF_RANGE = 3
} SpinWinDiceResult;

typedef struct SpinWinDieState {
    float phase;       /* Original object fields: +0xC4, +0xC8, +0xCC. */
    float speed;       /* Original object fields: +0xD0, +0xD4, +0xD8. */
    uint8_t face;
    bool stopped;
} SpinWinDieState;

/* Starts a die with the original random * 0.03 + 0.05 speed. */
SpinWinDiceResult spinwin_dice_start_speed(
    double random_unit,
    float *speed);

/*
 * Advances one die by one callback update:
 *   phase += speed; wrap once at 6.0;
 *   speed *= 0.995;
 *   stop when 0 <= speed < 0.01;
 *   face = trunc(phase + 1.0).
 *
 * When the die first stops, returns its weighted credit award:
 * 100 * face * (die_index + 1).
 */
SpinWinDiceResult spinwin_dice_step(
    SpinWinDieState *die,
    uint32_t die_index,
    uint32_t *award);

/* Calculates the original per-die prize formula for a known face. */
SpinWinDiceResult spinwin_dice_face_award(
    uint32_t die_index,
    uint32_t face,
    uint32_t *award);

#ifdef __cplusplus
}
#endif

#endif
