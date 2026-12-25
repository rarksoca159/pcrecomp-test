#ifndef SPINWIN_WHEEL_MATH_H
#define SPINWIN_WHEEL_MATH_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinWheelResult {
    SPINWIN_WHEEL_OK = 0,
    SPINWIN_WHEEL_INVALID_ARGUMENT = 1,
    SPINWIN_WHEEL_INVALID_VALUE = 2,
    SPINWIN_WHEEL_OUT_OF_RANGE = 3
} SpinWinWheelResult;

typedef enum SpinWinWheelOscillatorDirection {
    SPINWIN_WHEEL_OSCILLATOR_RISING = 0,
    SPINWIN_WHEEL_OSCILLATOR_FALLING = 1
} SpinWinWheelOscillatorDirection;

typedef struct SpinWinWheelOscillator {
    float value; /* Original global: 0x008EAD44. */
    SpinWinWheelOscillatorDirection direction;
} SpinWinWheelOscillator;

typedef struct SpinWinWheelState {
    int32_t sector_index;          /* Original global: 0x0041F5B0. */
    int32_t advance_distance;      /* Original global: 0x008EA740. */
    float rotation_fraction;       /* Original global: 0x008EAF58. */
    float progress;                /* Original global: 0x0041F5BC. */
    float interpolation_offset;    /* Original global: 0x008EACE8. */
} SpinWinWheelState;

/*
 * Mirrors the value calculation in sub_004029B0:
 *   truncated = x87_fistp_toward_zero(oscillator_value)
 *   steps = truncated / 5 + 8
 *   if steps == 28, replace it with 29
 *
 * The original oscillator is normally in [0, 140]. The conversion and signed
 * division are retained for other finite in-range inputs too.
 */
SpinWinWheelResult spinwin_wheel_compute_advance(
    float oscillator_value,
    int32_t *advance_distance);

/* Eased offset used for drawing the moving wheel during the spin. */
SpinWinWheelResult spinwin_wheel_compute_interpolation_offset(
    float progress,
    int32_t advance_distance,
    float *interpolation_offset);

/*
 * Advances the original 0.001-per-update progress value. When it reaches or
 * passes 1.0, the returned progress is snapped to exactly 1.0 and completed
 * is set true, matching the completion path in sub_004029B0.
 */
SpinWinWheelResult spinwin_wheel_step_progress(
    float current_progress,
    float *next_progress,
    bool *completed);

/* Applies the completed spin's final rotation and 28-sector wrap. */
SpinWinWheelResult spinwin_wheel_finish_spin(SpinWinWheelState *state);

/* Advances the separate 0..140 oscillator by the original 1.4 step. */
SpinWinWheelResult spinwin_wheel_update_oscillator(
    SpinWinWheelOscillator *oscillator);

#ifdef __cplusplus
}
#endif

#endif
