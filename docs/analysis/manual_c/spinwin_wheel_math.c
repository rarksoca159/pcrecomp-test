#include "spinwin_wheel_math.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define SPINWIN_WHEEL_SECTOR_COUNT 28
#define SPINWIN_WHEEL_PROGRESS_STEP 0.001F
#define SPINWIN_WHEEL_OSCILLATOR_STEP 1.4F
#define SPINWIN_WHEEL_OSCILLATOR_MAX 140.0F
#define SPINWIN_WHEEL_HALF_PI 1.57079637050628662109375F
#define SPINWIN_WHEEL_ONE_OVER_28 0.0357142873108386993408203125F

static int32_t wrap_sector(int64_t value)
{
    int64_t wrapped = value % SPINWIN_WHEEL_SECTOR_COUNT;

    if (wrapped < 0) {
        wrapped += SPINWIN_WHEEL_SECTOR_COUNT;
    }
    return (int32_t)wrapped;
}

SpinWinWheelResult spinwin_wheel_compute_advance(
    float oscillator_value,
    int32_t *advance_distance)
{
    double truncated;
    int64_t whole;
    int64_t steps;

    if (advance_distance == NULL) {
        return SPINWIN_WHEEL_INVALID_ARGUMENT;
    }
    if (!isfinite(oscillator_value)) {
        return SPINWIN_WHEEL_INVALID_VALUE;
    }

    /*
     * The original conversion helper changes the x87 rounding mode to
     * truncate toward zero for FISTP, then restores the prior control word.
     */
    truncated = trunc((double)oscillator_value);
    if (truncated < (double)INT32_MIN ||
        truncated > (double)INT32_MAX) {
        return SPINWIN_WHEEL_OUT_OF_RANGE;
    }

    whole = (int64_t)truncated;
    steps = (whole / 5) + 8;
    if (steps == 28) {
        steps = 29;
    }
    if (steps < INT32_MIN || steps > INT32_MAX) {
        return SPINWIN_WHEEL_OUT_OF_RANGE;
    }

    *advance_distance = (int32_t)steps;
    return SPINWIN_WHEEL_OK;
}

SpinWinWheelResult spinwin_wheel_compute_interpolation_offset(
    float progress,
    int32_t advance_distance,
    float *interpolation_offset)
{
    double eased;
    double offset;

    if (interpolation_offset == NULL) {
        return SPINWIN_WHEEL_INVALID_ARGUMENT;
    }
    if (!isfinite(progress)) {
        return SPINWIN_WHEEL_INVALID_VALUE;
    }

    /*
     * sub_004029B0 computes:
     *   sin(progress * pi / 2) * advance_distance * (1 / 28)
     * using the original single-precision constants loaded from the PE.
     */
    eased = sin((double)progress * (double)SPINWIN_WHEEL_HALF_PI);
    offset = eased * (double)advance_distance *
             (double)SPINWIN_WHEEL_ONE_OVER_28;
    *interpolation_offset = (float)offset;
    return SPINWIN_WHEEL_OK;
}

SpinWinWheelResult spinwin_wheel_step_progress(
    float current_progress,
    float *next_progress,
    bool *completed)
{
    float candidate;

    if (next_progress == NULL || completed == NULL) {
        return SPINWIN_WHEEL_INVALID_ARGUMENT;
    }
    if (!isfinite(current_progress)) {
        return SPINWIN_WHEEL_INVALID_VALUE;
    }

    if (current_progress >= 1.0F) {
        *next_progress = 1.0F;
        *completed = true;
        return SPINWIN_WHEEL_OK;
    }

    candidate = current_progress + SPINWIN_WHEEL_PROGRESS_STEP;
    if (candidate >= 1.0F) {
        *next_progress = 1.0F;
        *completed = true;
    } else {
        *next_progress = candidate;
        *completed = false;
    }
    return SPINWIN_WHEEL_OK;
}

SpinWinWheelResult spinwin_wheel_finish_spin(SpinWinWheelState *state)
{
    int64_t final_sector;

    if (state == NULL) {
        return SPINWIN_WHEEL_INVALID_ARGUMENT;
    }
    if (!isfinite(state->rotation_fraction) ||
        !isfinite(state->progress) ||
        !isfinite(state->interpolation_offset)) {
        return SPINWIN_WHEEL_INVALID_VALUE;
    }

    final_sector = (int64_t)state->sector_index -
                   (int64_t)state->advance_distance;
    state->sector_index = wrap_sector(final_sector);
    state->rotation_fraction -= state->interpolation_offset;
    state->interpolation_offset = 0.0F;
    state->progress = 1.0F;
    return SPINWIN_WHEEL_OK;
}

SpinWinWheelResult spinwin_wheel_update_oscillator(
    SpinWinWheelOscillator *oscillator)
{
    float next_value;

    if (oscillator == NULL) {
        return SPINWIN_WHEEL_INVALID_ARGUMENT;
    }
    if (!isfinite(oscillator->value)) {
        return SPINWIN_WHEEL_INVALID_VALUE;
    }

    switch (oscillator->direction) {
    case SPINWIN_WHEEL_OSCILLATOR_RISING:
        next_value = oscillator->value + SPINWIN_WHEEL_OSCILLATOR_STEP;
        if (next_value >= SPINWIN_WHEEL_OSCILLATOR_MAX) {
            oscillator->value = SPINWIN_WHEEL_OSCILLATOR_MAX;
            oscillator->direction = SPINWIN_WHEEL_OSCILLATOR_FALLING;
        } else {
            oscillator->value = next_value;
        }
        break;

    case SPINWIN_WHEEL_OSCILLATOR_FALLING:
        next_value = oscillator->value - SPINWIN_WHEEL_OSCILLATOR_STEP;
        if (next_value <= 0.0F) {
            oscillator->value = 0.0F;
            oscillator->direction = SPINWIN_WHEEL_OSCILLATOR_RISING;
        } else {
            oscillator->value = next_value;
        }
        break;

    default:
        return SPINWIN_WHEEL_INVALID_VALUE;
    }

    return SPINWIN_WHEEL_OK;
}
