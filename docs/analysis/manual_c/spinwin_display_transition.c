#include "spinwin_display_transition.h"

#include <string.h>

SpinWinDisplayTransitionPlan spinwin_plan_display_transition(
    const SpinWinDisplayTransitionInput *input)
{
    SpinWinDisplayTransitionPlan plan;

    memset(&plan, 0, sizeof(plan));
    plan.teardown = SPINWIN_DISPLAY_TRANSITION_TEARDOWN_NONE;
    plan.setup = SPINWIN_DISPLAY_TRANSITION_SETUP_NONE;
    plan.cursor_request = SPINWIN_DISPLAY_CURSOR_UNCHANGED;

    if (input == NULL) {
        return plan;
    }

    plan.valid = 1U;

    plan.pauses_fmod_before_transition = 1U;
    plan.fmod_selector = SPINWIN_DISPLAY_FMOD_SELECTOR;
    plan.fmod_pause_value = SPINWIN_DISPLAY_FMOD_PAUSE_VALUE;

    plan.releases_named_object_surface_references_before_teardown = 1U;
    if (input->previous_mode_flag != 0U) {
        plan.teardown = SPINWIN_DISPLAY_TRANSITION_TEARDOWN_FULLSCREEN;
    } else {
        plan.teardown = SPINWIN_DISPLAY_TRANSITION_TEARDOWN_WINDOWED;
        plan.requests_get_window_rect = 1U;
        plan.writes_saved_window_origin = 1U;
        plan.saved_window_left = input->window_rect_left;
        plan.saved_window_top = input->window_rect_top;
    }

    plan.writes_display_bits_per_pixel = 1U;
    plan.display_bits_per_pixel_global_address =
        SPINWIN_DISPLAY_BITS_PER_PIXEL_GLOBAL_ADDRESS;
    plan.new_display_bits_per_pixel = input->target_bits_per_pixel;

    plan.writes_display_mode_flag = 1U;
    plan.display_mode_flag_global_address =
        SPINWIN_DISPLAY_MODE_FLAG_GLOBAL_ADDRESS;
    plan.new_display_mode_flag = input->target_mode_flag;

    plan.effective_display_mode_flag = input->target_mode_flag;
    plan.effective_display_bits_per_pixel = input->target_bits_per_pixel;
    plan.effective_display_bits_per_pixel_known = 1U;

    if (input->target_mode_flag != 0U) {
        plan.setup = SPINWIN_DISPLAY_TRANSITION_SETUP_FULLSCREEN;
    } else if (input->desktop_bits_per_pixel < 15U) {
        /* sub_0040D750 overrides both globals and delegates to D3A0. */
        plan.setup =
            SPINWIN_DISPLAY_TRANSITION_SETUP_LOW_COLOR_FULLSCREEN_FALLBACK;
        plan.setup_overrides_requested_mode_flag = 1U;
        plan.setup_overrides_requested_bits_per_pixel = 1U;
        plan.effective_display_mode_flag = UINT32_MAX;
        plan.effective_display_bits_per_pixel = 16U;
    } else {
        plan.setup = SPINWIN_DISPLAY_TRANSITION_SETUP_WINDOWED;
        /* D750 copies DDPIXELFORMAT.dwRGBBitCount from the off-screen surface. */
        plan.setup_rewrites_bits_per_pixel_from_offscreen_surface = 1U;
        plan.effective_display_bits_per_pixel = 0U;
        plan.effective_display_bits_per_pixel_known = 0U;
    }

    if (input->previous_mode_flag != plan.effective_display_mode_flag) {
        plan.calls_show_cursor = 1U;
        if (plan.effective_display_mode_flag != 0U) {
            plan.cursor_request = SPINWIN_DISPLAY_CURSOR_HIDE;
            plan.show_cursor_argument = 0;
        } else {
            plan.cursor_request = SPINWIN_DISPLAY_CURSOR_SHOW;
            plan.show_cursor_argument = -1;
        }
    }

    plan.performs_post_setup_named_object_cleanup = 1U;
    plan.resets_keyboard_and_transient_input_state = 1U;
    plan.resumes_fmod_after_transition = 1U;
    plan.fmod_resume_value = SPINWIN_DISPLAY_FMOD_RESUME_VALUE;

    return plan;
}
