#include "spinwin_info_panel.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static int32_t rect_contains(int32_t origin_x,
                             int32_t origin_y,
                             int32_t cursor_x,
                             int32_t cursor_y,
                             SpinWinInfoPanelRect rect)
{
    const int64_t left = (int64_t)origin_x + (int64_t)rect.x;
    const int64_t top = (int64_t)origin_y + (int64_t)rect.y;
    const int64_t right = left + (int64_t)rect.width;
    const int64_t bottom = top + (int64_t)rect.height;

    return (int32_t)((int64_t)cursor_x >= left &&
                     (int64_t)cursor_x < right &&
                     (int64_t)cursor_y >= top &&
                     (int64_t)cursor_y < bottom);
}

SpinWinInfoPanelRect spinwin_info_panel_control_rect(
    SpinWinInfoPanelControl control)
{
    static const SpinWinInfoPanelRect rects[SPINWIN_INFO_PANEL_CONTROL_COUNT] = {
        {280, 12, 18, 17},  /* close */
        {120, 45, 169, 16}, /* slider A */
        {120, 80, 169, 16}, /* slider B */
        {120, 110, 19, 19}, /* display-mode toggle */
        {102, 139, 93, 20}  /* accept/close */
    };

    if (control < SPINWIN_INFO_PANEL_CONTROL_CLOSE ||
        control >= SPINWIN_INFO_PANEL_CONTROL_COUNT) {
        return (SpinWinInfoPanelRect){0, 0, 0, 0};
    }

    return rects[(size_t)control];
}

int32_t spinwin_info_panel_hit_test(
    int32_t object_x,
    int32_t object_y,
    int32_t cursor_x,
    int32_t cursor_y,
    SpinWinInfoPanelControl control,
    uint32_t object_is_current)
{
    if (object_is_current == 0U ||
        control < SPINWIN_INFO_PANEL_CONTROL_CLOSE ||
        control >= SPINWIN_INFO_PANEL_CONTROL_COUNT) {
        return 0;
    }

    return rect_contains(object_x, object_y, cursor_x, cursor_y,
                         spinwin_info_panel_control_rect(control));
}

static int32_t inside_full_panel(const SpinWinInfoPanelInput *input)
{
    const SpinWinInfoPanelRect panel = {
        0, 0, input->object_width, input->object_height
    };

    return rect_contains(input->object_x, input->object_y,
                         input->cursor_x, input->cursor_y, panel);
}

static float slider_fraction_from_cursor(int32_t cursor_x, int32_t object_x)
{
    float normalized = ((float)cursor_x - ((float)object_x - 1.0F) -
                        (float)SPINWIN_INFO_PANEL_SLIDER_MIN_X) *
                       0.006451613F;

    if (!(normalized >= 0.0F)) {
        normalized = 0.0F;
    } else if (normalized > 1.0F) {
        normalized = 1.0F;
    }

    return normalized;
}

static int32_t slider_value_from_fraction(float fraction)
{
    return (int32_t)(fraction *
                     (float)SPINWIN_INFO_PANEL_SLIDER_MAX_VALUE);
}

static int32_t finite_truncate_to_int(float value)
{
    if (!(value > (float)INT_MIN && value < (float)INT_MAX)) {
        return 0;
    }
    return (int32_t)value;
}

static int32_t add_coordinate_offset(int32_t coordinate, int32_t offset)
{
    const int64_t sum = (int64_t)coordinate + (int64_t)offset;

    if (sum < (int64_t)INT_MIN) {
        return INT_MIN;
    }
    if (sum > (int64_t)INT_MAX) {
        return INT_MAX;
    }
    return (int32_t)sum;
}

static int32_t slider_marker_x(int32_t object_x, float fraction)
{
    const float local = (float)object_x - 1.0F + 128.0F +
                        fraction * (float)SPINWIN_INFO_PANEL_SLIDER_WIDTH;
    return finite_truncate_to_int(local);
}

SpinWinInfoPanelResult spinwin_info_panel_callback_step(
    const SpinWinInfoPanelInput *input)
{
    SpinWinInfoPanelResult result;
    uint8_t start_gate;
    uint8_t release_gate;
    uint8_t mouse_is_down;
    size_t i;

    memset(&result, 0, sizeof(result));
    if (input == NULL) {
        return result;
    }

    result.valid = 1U;
    result.base_glyph = 0x46;
    result.base_glyph_x = add_coordinate_offset(input->object_x, -1);
    result.base_glyph_y = add_coordinate_offset(input->object_y, -1);
    result.close_glyph = 0x4F;
    result.close_glyph_x = add_coordinate_offset(
        result.base_glyph_x,
        spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_CLOSE).x);
    result.close_glyph_y = add_coordinate_offset(
        result.base_glyph_y,
        spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_CLOSE).y);
    result.display_mode_glyph_x = add_coordinate_offset(
        result.base_glyph_x,
        spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_DISPLAY_MODE).x);
    result.display_mode_glyph_y = add_coordinate_offset(
        result.base_glyph_y,
        spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_DISPLAY_MODE).y);
    result.accept_glyph_x = add_coordinate_offset(
        result.base_glyph_x,
        spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_ACCEPT).x);
    result.accept_glyph_y = add_coordinate_offset(
        result.base_glyph_y,
        spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_ACCEPT).y);
    result.draw_display_mode_glyph_48 =
        (uint8_t)(input->display_mode_state_8ed55c != 0U);
    result.draw_slider_marker_a = 1U;
    result.draw_slider_marker_b = 1U;

    result.next_slider_a_state_3c = input->slider_a_state_3c;
    result.next_slider_b_state_38 = input->slider_b_state_38;
    result.next_slider_a_fraction_41f5b4 =
        input->slider_a_fraction_41f5b4;
    result.next_slider_b_fraction_41f5b8 =
        input->slider_b_fraction_41f5b8;

    for (i = 0U; i < (size_t)SPINWIN_INFO_PANEL_CONTROL_COUNT; ++i) {
        result.hovered[i] = (uint8_t)spinwin_info_panel_hit_test(
            input->object_x,
            input->object_y,
            input->cursor_x,
            input->cursor_y,
            (SpinWinInfoPanelControl)i,
            input->object_is_current_8ec48c);
    }

    result.close_glyph =
        result.hovered[SPINWIN_INFO_PANEL_CONTROL_CLOSE] != 0U ? 0x50 : 0x4F;
    result.draw_accept_glyph_4e =
        result.hovered[SPINWIN_INFO_PANEL_CONTROL_ACCEPT];

    /* Object +0x08 is the pending-show flag; sub_00403810 plays intro audio
       and clears the +0x40 animation progress field when it is nonzero. */
    if (input->object_flag_08 != 0U) {
        result.plays_intro_sound_8ea5dc = 1U;
        result.writes_progress_40_zero = 1U;
    }

    /* sub_0040AC10: press edge; sub_0040AC80: release edge. */
    start_gate = (uint8_t)(
        input->object_is_current_8ec48c != 0U &&
        input->input_dispatch_gate_8ec758 == 0U &&
        input->input_state_8ec410 == 0U &&
        input->mouse_state_8ec768 != 0U);
    release_gate = (uint8_t)(
        input->object_is_current_8ec48c != 0U &&
        input->input_dispatch_gate_8ec758 == 0U &&
        input->input_state_8ec410 != 0U &&
        input->mouse_state_8ec768 == 0U);
    mouse_is_down = (uint8_t)(
        input->object_is_current_8ec48c != 0U &&
        input->mouse_state_8ec768 != 0U);

    if (result.hovered[SPINWIN_INFO_PANEL_CONTROL_CLOSE] != 0U &&
        release_gate != 0U) {
        result.requests_fade_close_403830 = 1U;
    }

    if (result.hovered[SPINWIN_INFO_PANEL_CONTROL_SLIDER_A] != 0U &&
        start_gate != 0U) {
        result.next_slider_a_state_3c = -1;
    }
    if (result.next_slider_a_state_3c != 0) {
        if (release_gate != 0U) {
            result.next_slider_a_state_3c = 0;
            result.plays_slider_a_sound_8ea5e4 = 1U;
        }
        if (result.next_slider_a_state_3c != 0 && mouse_is_down != 0U) {
            result.next_slider_a_fraction_41f5b4 =
                slider_fraction_from_cursor(input->cursor_x, input->object_x);
            result.writes_slider_a_fraction_41f5b4 = 1U;
            result.calls_fmod_sfx_master_volume = 1U;
            result.writes_sfx_master_volume_global_41f070 = 1U;
            result.sfx_master_volume_0_to_255 = slider_value_from_fraction(
                result.next_slider_a_fraction_41f5b4);
        }
    }

    if (result.hovered[SPINWIN_INFO_PANEL_CONTROL_SLIDER_B] != 0U &&
        start_gate != 0U) {
        result.next_slider_b_state_38 = -1;
    }
    if (result.next_slider_b_state_38 != 0) {
        if (release_gate != 0U) {
            result.next_slider_b_state_38 = 0;
        }
        if (result.next_slider_b_state_38 != 0 && mouse_is_down != 0U) {
            result.next_slider_b_fraction_41f5b8 =
                slider_fraction_from_cursor(input->cursor_x, input->object_x);
            result.writes_slider_b_fraction_41f5b8 = 1U;
            result.calls_fmod_volume_for_both_music_handles = 1U;
            result.music_volume_0_to_255 = slider_value_from_fraction(
                result.next_slider_b_fraction_41f5b8);
        }
    }

    /* GetDeviceCaps(NULL, BITSPIXEL) is compared as a signed int (> 15). */
    if (result.hovered[SPINWIN_INFO_PANEL_CONTROL_DISPLAY_MODE] != 0U &&
        start_gate != 0U &&
        input->desktop_bits_per_pixel > 15) {
        result.requests_display_mode_toggle_40f520 = 1U;
        if (input->display_mode_state_8ed55c != 0U) {
            result.display_mode_argument_1 = 24;
            result.display_mode_argument_2 = 0;
        } else {
            result.display_mode_argument_1 = 16;
            result.display_mode_argument_2 = -1;
        }
    }

    if (result.hovered[SPINWIN_INFO_PANEL_CONTROL_ACCEPT] != 0U &&
        release_gate != 0U) {
        result.plays_accept_sound_8ea5b0 = 1U;
        result.requests_fade_close_403830 = 1U;
    }

    /* sub_0040B6F0 returns false when this object is inactive OR when the
       cursor is outside its full-panel rectangle. The caller then applies
       the mouse-down dismissal edge without a separate active-object test;
       it also does not test the dispatch gate at +0x758. */
    if ((input->object_is_current_8ec48c == 0U ||
         inside_full_panel(input) == 0) &&
        input->input_state_8ec410 == 0U &&
        input->mouse_state_8ec768 != 0U) {
        result.requests_fade_close_403830 = 1U;
    }

    if (input->escape_pressed != 0U) {
        result.requests_fade_close_403830 = 1U;
    }

    /* Markers are drawn after the slider interaction code in the PE. */
    result.slider_marker_a_x = slider_marker_x(
        input->object_x, result.next_slider_a_fraction_41f5b4);
    result.slider_marker_a_y = input->object_y - 1 + 53;
    result.slider_marker_b_x = slider_marker_x(
        input->object_x, result.next_slider_b_fraction_41f5b8);
    result.slider_marker_b_y = input->object_y - 1 + 88;

    return result;
}
