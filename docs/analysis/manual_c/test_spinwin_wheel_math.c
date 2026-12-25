#include "spinwin_wheel_math.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int nearly_equal(float actual, float expected, float tolerance)
{
    return fabsf(actual - expected) <= tolerance;
}

static int test_advance_calculation(void)
{
    int32_t steps = 0;

    CHECK(spinwin_wheel_compute_advance(0.0F, &steps) == SPINWIN_WHEEL_OK);
    CHECK(steps == 8);
    CHECK(spinwin_wheel_compute_advance(4.9F, &steps) == SPINWIN_WHEEL_OK);
    CHECK(steps == 8);
    CHECK(spinwin_wheel_compute_advance(5.0F, &steps) == SPINWIN_WHEEL_OK);
    CHECK(steps == 9);
    CHECK(spinwin_wheel_compute_advance(99.9F, &steps) == SPINWIN_WHEEL_OK);
    CHECK(steps == 27);
    CHECK(spinwin_wheel_compute_advance(100.0F, &steps) == SPINWIN_WHEEL_OK);
    CHECK(steps == 29);
    CHECK(spinwin_wheel_compute_advance(140.0F, &steps) == SPINWIN_WHEEL_OK);
    CHECK(steps == 36);
    CHECK(spinwin_wheel_compute_advance(-9.9F, &steps) == SPINWIN_WHEEL_OK);
    CHECK(steps == 7);
    CHECK(spinwin_wheel_compute_advance(0.0F, NULL) ==
          SPINWIN_WHEEL_INVALID_ARGUMENT);
    CHECK(spinwin_wheel_compute_advance(NAN, &steps) ==
          SPINWIN_WHEEL_INVALID_VALUE);
    CHECK(spinwin_wheel_compute_advance(INFINITY, &steps) ==
          SPINWIN_WHEEL_INVALID_VALUE);
    CHECK(spinwin_wheel_compute_advance(FLT_MAX, &steps) ==
          SPINWIN_WHEEL_OUT_OF_RANGE);
    return 0;
}

static int test_interpolation_offset(void)
{
    float offset = -1.0F;

    CHECK(spinwin_wheel_compute_interpolation_offset(0.0F, 29, &offset) ==
          SPINWIN_WHEEL_OK);
    CHECK(offset == 0.0F);
    CHECK(spinwin_wheel_compute_interpolation_offset(1.0F, 29, &offset) ==
          SPINWIN_WHEEL_OK);
    CHECK(nearly_equal(offset, 29.0F / 28.0F, 0.000001F));
    CHECK(spinwin_wheel_compute_interpolation_offset(0.5F, 28, &offset) ==
          SPINWIN_WHEEL_OK);
    CHECK(nearly_equal(offset, 0.70710678F, 0.000001F));
    CHECK(spinwin_wheel_compute_interpolation_offset(NAN, 28, &offset) ==
          SPINWIN_WHEEL_INVALID_VALUE);
    CHECK(spinwin_wheel_compute_interpolation_offset(0.5F, 28, NULL) ==
          SPINWIN_WHEEL_INVALID_ARGUMENT);
    return 0;
}

static int test_progress_step(void)
{
    float next = -1.0F;
    bool completed = true;

    CHECK(spinwin_wheel_step_progress(0.0F, &next, &completed) ==
          SPINWIN_WHEEL_OK);
    CHECK(next == 0.001F && !completed);
    CHECK(spinwin_wheel_step_progress(0.9995F, &next, &completed) ==
          SPINWIN_WHEEL_OK);
    CHECK(next == 1.0F && completed);
    CHECK(spinwin_wheel_step_progress(1.0F, &next, &completed) ==
          SPINWIN_WHEEL_OK);
    CHECK(next == 1.0F && completed);
    CHECK(spinwin_wheel_step_progress(NAN, &next, &completed) ==
          SPINWIN_WHEEL_INVALID_VALUE);
    CHECK(spinwin_wheel_step_progress(0.0F, NULL, &completed) ==
          SPINWIN_WHEEL_INVALID_ARGUMENT);
    CHECK(spinwin_wheel_step_progress(0.0F, &next, NULL) ==
          SPINWIN_WHEEL_INVALID_ARGUMENT);
    return 0;
}

static int test_spin_completion(void)
{
    SpinWinWheelState state = {
        13,
        29,
        0.25F,
        0.75F,
        0.0625F
    };

    CHECK(spinwin_wheel_finish_spin(&state) == SPINWIN_WHEEL_OK);
    CHECK(state.sector_index == 12);
    CHECK(state.rotation_fraction == 0.1875F);
    CHECK(state.progress == 1.0F);
    CHECK(state.interpolation_offset == 0.0F);

    state.sector_index = 1;
    state.advance_distance = 36;
    state.rotation_fraction = 0.0F;
    state.progress = 1.0F;
    state.interpolation_offset = 0.0F;
    CHECK(spinwin_wheel_finish_spin(&state) == SPINWIN_WHEEL_OK);
    CHECK(state.sector_index == 21);
    return 0;
}

static int test_oscillator_bounces_at_endpoints(void)
{
    SpinWinWheelOscillator oscillator = {
        0.0F,
        SPINWIN_WHEEL_OSCILLATOR_RISING
    };
    unsigned i;

    for (i = 0U; i < 200U &&
                 oscillator.direction == SPINWIN_WHEEL_OSCILLATOR_RISING;
         ++i) {
        CHECK(spinwin_wheel_update_oscillator(&oscillator) ==
              SPINWIN_WHEEL_OK);
    }
    CHECK(i < 200U);
    CHECK(oscillator.value == 140.0F);
    CHECK(oscillator.direction == SPINWIN_WHEEL_OSCILLATOR_FALLING);

    for (i = 0U; i < 200U &&
                 oscillator.direction == SPINWIN_WHEEL_OSCILLATOR_FALLING;
         ++i) {
        CHECK(spinwin_wheel_update_oscillator(&oscillator) ==
              SPINWIN_WHEEL_OK);
    }
    CHECK(i < 200U);
    CHECK(oscillator.value == 0.0F);
    CHECK(oscillator.direction == SPINWIN_WHEEL_OSCILLATOR_RISING);

    oscillator.direction = (SpinWinWheelOscillatorDirection)99;
    CHECK(spinwin_wheel_update_oscillator(&oscillator) ==
          SPINWIN_WHEEL_INVALID_VALUE);
    CHECK(spinwin_wheel_update_oscillator(NULL) ==
          SPINWIN_WHEEL_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_advance_calculation() == 0);
    CHECK(test_interpolation_offset() == 0);
    CHECK(test_progress_step() == 0);
    CHECK(test_spin_completion() == 0);
    CHECK(test_oscillator_bounces_at_endpoints() == 0);
    puts("SpinWin wheel-math tests: PASS");
    return 0;
}
