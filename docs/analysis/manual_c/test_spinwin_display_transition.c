#include "spinwin_display_transition.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static SpinWinDisplayTransitionInput make_input(void)
{
    SpinWinDisplayTransitionInput input;
    memset(&input, 0, sizeof(input));
    input.previous_mode_flag = UINT32_MAX;
    input.target_bits_per_pixel = 24U;
    input.target_mode_flag = 0U;
    input.desktop_bits_per_pixel = 32U;
    input.window_rect_left = 321;
    input.window_rect_top = 654;
    return input;
}

static void test_fullscreen_to_windowed_transition(void)
{
    SpinWinDisplayTransitionInput input = make_input();
    SpinWinDisplayTransitionPlan plan =
        spinwin_plan_display_transition(&input);

    assert(plan.valid == 1U);
    assert(plan.pauses_fmod_before_transition == 1U);
    assert(plan.fmod_selector == -1000);
    assert(plan.fmod_pause_value == -1);
    assert(plan.releases_named_object_surface_references_before_teardown == 1U);
    assert(plan.teardown == SPINWIN_DISPLAY_TRANSITION_TEARDOWN_FULLSCREEN);
    assert(plan.requests_get_window_rect == 0U);
    assert(plan.writes_saved_window_origin == 0U);
    assert(plan.writes_display_bits_per_pixel == 1U);
    assert(plan.display_bits_per_pixel_global_address == 0x008ECCB0U);
    assert(plan.new_display_bits_per_pixel == 24U);
    assert(plan.writes_display_mode_flag == 1U);
    assert(plan.display_mode_flag_global_address == 0x008ED55CU);
    assert(plan.new_display_mode_flag == 0U);
    assert(plan.setup == SPINWIN_DISPLAY_TRANSITION_SETUP_WINDOWED);
    assert(plan.setup_rewrites_bits_per_pixel_from_offscreen_surface == 1U);
    assert(plan.effective_display_mode_flag == 0U);
    assert(plan.effective_display_bits_per_pixel_known == 0U);
    assert(plan.calls_show_cursor == 1U);
    assert(plan.cursor_request == SPINWIN_DISPLAY_CURSOR_SHOW);
    assert(plan.show_cursor_argument == -1);
    assert(plan.performs_post_setup_named_object_cleanup == 1U);
    assert(plan.resets_keyboard_and_transient_input_state == 1U);
    assert(plan.resumes_fmod_after_transition == 1U);
    assert(plan.fmod_resume_value == 0);
}

static void test_windowed_to_fullscreen_transition_saves_window_origin(void)
{
    SpinWinDisplayTransitionInput input = make_input();
    SpinWinDisplayTransitionPlan plan;

    input.previous_mode_flag = 0U;
    input.target_bits_per_pixel = 16U;
    input.target_mode_flag = UINT32_MAX;
    input.desktop_bits_per_pixel = 32U;
    plan = spinwin_plan_display_transition(&input);

    assert(plan.teardown == SPINWIN_DISPLAY_TRANSITION_TEARDOWN_WINDOWED);
    assert(plan.requests_get_window_rect == 1U);
    assert(plan.writes_saved_window_origin == 1U);
    assert(plan.saved_window_left == 321);
    assert(plan.saved_window_top == 654);
    assert(plan.setup == SPINWIN_DISPLAY_TRANSITION_SETUP_FULLSCREEN);
    assert(plan.effective_display_mode_flag == UINT32_MAX);
    assert(plan.effective_display_bits_per_pixel == 16U);
    assert(plan.effective_display_bits_per_pixel_known == 1U);
    assert(plan.calls_show_cursor == 1U);
    assert(plan.cursor_request == SPINWIN_DISPLAY_CURSOR_HIDE);
    assert(plan.show_cursor_argument == 0);
}

static void test_same_mode_still_recreates_but_does_not_change_cursor(void)
{
    SpinWinDisplayTransitionInput input = make_input();
    SpinWinDisplayTransitionPlan plan;

    input.previous_mode_flag = 0U;
    input.target_mode_flag = 0U;
    input.target_bits_per_pixel = 32U;
    input.desktop_bits_per_pixel = 32U;
    plan = spinwin_plan_display_transition(&input);

    assert(plan.valid == 1U);
    assert(plan.teardown == SPINWIN_DISPLAY_TRANSITION_TEARDOWN_WINDOWED);
    assert(plan.requests_get_window_rect == 1U);
    assert(plan.setup == SPINWIN_DISPLAY_TRANSITION_SETUP_WINDOWED);
    assert(plan.calls_show_cursor == 0U);
    assert(plan.cursor_request == SPINWIN_DISPLAY_CURSOR_UNCHANGED);
    assert(plan.performs_post_setup_named_object_cleanup == 1U);
    assert(plan.resets_keyboard_and_transient_input_state == 1U);
    assert(plan.resumes_fmod_after_transition == 1U);
}

static void test_cursor_change_compares_raw_mode_flags(void)
{
    SpinWinDisplayTransitionInput input = make_input();
    SpinWinDisplayTransitionPlan plan;

    /* Both values select fullscreen, but the PE compares the DWORD values. */
    input.previous_mode_flag = UINT32_MAX;
    input.target_mode_flag = 1U;
    input.desktop_bits_per_pixel = 32U;
    plan = spinwin_plan_display_transition(&input);

    assert(plan.teardown == SPINWIN_DISPLAY_TRANSITION_TEARDOWN_FULLSCREEN);
    assert(plan.setup == SPINWIN_DISPLAY_TRANSITION_SETUP_FULLSCREEN);
    assert(plan.calls_show_cursor == 1U);
    assert(plan.cursor_request == SPINWIN_DISPLAY_CURSOR_HIDE);
    assert(plan.show_cursor_argument == 0);
}

static void test_windowed_initializer_low_color_fallback(void)
{
    SpinWinDisplayTransitionInput input = make_input();
    SpinWinDisplayTransitionPlan plan;

    input.previous_mode_flag = 0U;
    input.target_mode_flag = 0U;
    input.target_bits_per_pixel = 24U;
    input.desktop_bits_per_pixel = 14U;
    plan = spinwin_plan_display_transition(&input);

    assert(plan.teardown == SPINWIN_DISPLAY_TRANSITION_TEARDOWN_WINDOWED);
    assert(plan.setup ==
           SPINWIN_DISPLAY_TRANSITION_SETUP_LOW_COLOR_FULLSCREEN_FALLBACK);
    assert(plan.setup_overrides_requested_mode_flag == 1U);
    assert(plan.setup_overrides_requested_bits_per_pixel == 1U);
    assert(plan.effective_display_mode_flag == UINT32_MAX);
    assert(plan.effective_display_bits_per_pixel == 16U);
    assert(plan.effective_display_bits_per_pixel_known == 1U);
    assert(plan.setup_rewrites_bits_per_pixel_from_offscreen_surface == 0U);
    assert(plan.calls_show_cursor == 1U);
    assert(plan.cursor_request == SPINWIN_DISPLAY_CURSOR_HIDE);
    assert(plan.show_cursor_argument == 0);
}

static void test_low_color_fallback_can_leave_cursor_mode_unchanged(void)
{
    SpinWinDisplayTransitionInput input = make_input();
    SpinWinDisplayTransitionPlan plan;

    input.previous_mode_flag = UINT32_MAX;
    input.target_mode_flag = 0U;
    input.desktop_bits_per_pixel = 14U;
    plan = spinwin_plan_display_transition(&input);

    assert(plan.setup ==
           SPINWIN_DISPLAY_TRANSITION_SETUP_LOW_COLOR_FULLSCREEN_FALLBACK);
    assert(plan.effective_display_mode_flag == UINT32_MAX);
    assert(plan.calls_show_cursor == 0U);
    assert(plan.cursor_request == SPINWIN_DISPLAY_CURSOR_UNCHANGED);
}

static void test_windowed_path_threshold_is_15(void)
{
    SpinWinDisplayTransitionInput input = make_input();
    SpinWinDisplayTransitionPlan plan;

    input.previous_mode_flag = UINT32_MAX;
    input.target_mode_flag = 0U;
    input.desktop_bits_per_pixel = 15U;
    plan = spinwin_plan_display_transition(&input);

    assert(plan.setup == SPINWIN_DISPLAY_TRANSITION_SETUP_WINDOWED);
    assert(plan.effective_display_mode_flag == 0U);
    assert(plan.setup_overrides_requested_mode_flag == 0U);
    assert(plan.setup_overrides_requested_bits_per_pixel == 0U);
    assert(plan.setup_rewrites_bits_per_pixel_from_offscreen_surface == 1U);
    assert(plan.effective_display_bits_per_pixel_known == 0U);
    assert(plan.calls_show_cursor == 1U);
    assert(plan.cursor_request == SPINWIN_DISPLAY_CURSOR_SHOW);
}

static void test_null_input_is_invalid(void)
{
    SpinWinDisplayTransitionPlan plan = spinwin_plan_display_transition(NULL);

    assert(plan.valid == 0U);
    assert(plan.teardown == SPINWIN_DISPLAY_TRANSITION_TEARDOWN_NONE);
    assert(plan.setup == SPINWIN_DISPLAY_TRANSITION_SETUP_NONE);
    assert(plan.pauses_fmod_before_transition == 0U);
}

int main(void)
{
    test_fullscreen_to_windowed_transition();
    test_windowed_to_fullscreen_transition_saves_window_origin();
    test_same_mode_still_recreates_but_does_not_change_cursor();
    test_cursor_change_compares_raw_mode_flags();
    test_windowed_initializer_low_color_fallback();
    test_low_color_fallback_can_leave_cursor_mode_unchanged();
    test_windowed_path_threshold_is_15();
    test_null_input_is_invalid();
    puts("SpinWin display-transition tests: PASS");
    return 0;
}
