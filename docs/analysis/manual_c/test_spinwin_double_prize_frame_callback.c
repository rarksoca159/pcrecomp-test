#include "spinwin_double_prize_frame_callback.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_event_zero_clears_only_object_plus_four(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;
    uint32_t object_field_4 = UINT32_C(0x12345678);

    memset(&state, 0, sizeof(state));
    state.progress_8ea758 = 12.5F;
    state.animation.frame_counter_8eaf54 = 88;

    result = spinwin_double_prize_frame_callback_step(
        &state, 0U, &object_field_4, 0U, 0U, 0U, 0U);

    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_CALLBACK_OBJECT_FIELD_CLEARED);
    CHECK(object_field_4 == 0U);
    CHECK(state.progress_8ea758 == 12.5F);
    CHECK(state.animation.frame_counter_8eaf54 == 88);
    return 0;
}

static int test_event_zero_requires_an_object_field_pointer(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    result = spinwin_double_prize_frame_callback_step(
        &state, 0U, NULL, 0U, 0U, 0U, 0U);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_CALLBACK_INVALID_ARGUMENT);
    return 0;
}

static int test_update_ticks_progress_even_when_animation_gate_is_closed(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    state.animation.timer.active_gate_8eace0 = 0U;
    state.animation.frame_counter_8eaf54 = 90;

    result = spinwin_double_prize_frame_callback_step(
        &state, 1U, NULL, 0U, 0U, 0U, 0U);

    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_CALLBACK_UPDATE_TICK);
    CHECK(result.animation_result.timer_result.kind ==
          SPINWIN_DOUBLE_PRIZE_TIMER_GATE_CLOSED);
    CHECK(state.animation.frame_counter_8eaf54 == 90);
    CHECK(state.progress_8ea758 == 0.4F);
    CHECK(result.requested_text_measurement == 0U);
    return 0;
}

static int test_update_runs_animation_before_returning_and_ticks_progress(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    state.animation.timer.active_gate_8eace0 = UINT32_MAX;
    state.animation.frame_counter_8eaf54 = 124;

    result = spinwin_double_prize_frame_callback_step(
        &state, 1U, NULL, 0U, 0U, 0U, 0U);

    CHECK(result.animation_result.timer_result.kind ==
          SPINWIN_DOUBLE_PRIZE_TIMER_OTHER_PATH);
    CHECK(state.animation.frame_counter_8eaf54 == 125);
    CHECK(state.progress_8ea758 == 0.4F);
    return 0;
}

static int test_text_measurement_and_progress_wrap(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    state.animation.timer.active_gate_8eace0 = 0U;
    state.progress_8ea758 = 280.0F;

    result = spinwin_double_prize_frame_callback_step(
        &state, 1U, NULL, 0U, 0U, UINT32_C(0x1000), 0U);

    CHECK(result.requested_text_measurement == 1U);
    CHECK(result.measured_text_width == 0U);
    CHECK(result.measurement_string_address == UINT32_C(0x008EA82C));
    CHECK(result.measurement_font_address == UINT32_C(0x008EA600));
    CHECK(result.measurement_glyph_base == UINT32_C(0x57));
    CHECK(result.measurement_extra_argument == 0U);
    CHECK(result.wrap_limit_bits == 280U);
    CHECK(result.wrap_limit == 280.0F);
    CHECK(result.wrapped_progress == 1U);
    CHECK(state.progress_8ea758 == 0.0F);
    return 0;
}

static int test_measurement_gate_off_never_wraps_progress(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    state.animation.timer.active_gate_8eace0 = 0U;
    state.progress_8ea758 = 500.0F;

    result = spinwin_double_prize_frame_callback_step(
        &state, 1U, NULL, 0U, 0U, 0U, 0U);

    CHECK(result.requested_text_measurement == 0U);
    CHECK(result.wrapped_progress == 0U);
    CHECK(state.progress_8ea758 == 500.4F);
    return 0;
}

static int test_wrap_limit_uses_guest_dword_addition_and_signed_fild(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    state.animation.timer.active_gate_8eace0 = 0U;
    state.progress_8ea758 = 279.0F;

    result = spinwin_double_prize_frame_callback_step(
        &state, 1U, NULL, 0U, 0U, 1U, UINT32_MAX);

    CHECK(result.wrap_limit_bits == UINT32_C(0x00000117));
    CHECK(result.wrap_limit == 279.0F);
    CHECK(result.wrapped_progress == 1U);
    CHECK(state.progress_8ea758 == 0.0F);
    return 0;
}

static int test_render_event_is_identified_without_mutating_state(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    state.progress_8ea758 = 33.0F;
    state.animation.frame_counter_8eaf54 = 42;

    result = spinwin_double_prize_frame_callback_step(
        &state, 2U, NULL, 0U, 0U, 1U, 100U);

    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_CALLBACK_RENDER_PATH_UNMODELED);
    CHECK(state.progress_8ea758 == 33.0F);
    CHECK(state.animation.frame_counter_8eaf54 == 42);
    return 0;
}

static int test_unknown_event_and_null_state(void)
{
    SpinWinDoublePrizeFrameCallbackState state;
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&state, 0, sizeof(state));
    result = spinwin_double_prize_frame_callback_step(
        &state, 99U, NULL, 0U, 0U, 0U, 0U);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_CALLBACK_EVENT_IGNORED);

    result = spinwin_double_prize_frame_callback_step(
        NULL, 1U, NULL, 0U, 0U, 0U, 0U);
    CHECK(result.kind == SPINWIN_DOUBLE_PRIZE_CALLBACK_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_event_zero_clears_only_object_plus_four() == 0);
    CHECK(test_event_zero_requires_an_object_field_pointer() == 0);
    CHECK(test_update_ticks_progress_even_when_animation_gate_is_closed() == 0);
    CHECK(test_update_runs_animation_before_returning_and_ticks_progress() == 0);
    CHECK(test_text_measurement_and_progress_wrap() == 0);
    CHECK(test_measurement_gate_off_never_wraps_progress() == 0);
    CHECK(test_wrap_limit_uses_guest_dword_addition_and_signed_fild() == 0);
    CHECK(test_render_event_is_identified_without_mutating_state() == 0);
    CHECK(test_unknown_event_and_null_state() == 0);
    puts("SpinWin 2x Prize frame callback tests: PASS");
    return 0;
}
