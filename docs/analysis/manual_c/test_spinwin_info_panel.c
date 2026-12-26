#include "spinwin_info_panel.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static SpinWinInfoPanelInput make_input(void)
{
    SpinWinInfoPanelInput input;
    memset(&input, 0, sizeof(input));
    input.object_x = 100;
    input.object_y = 200;
    input.object_width = SPINWIN_INFO_PANEL_WIDTH;
    input.object_height = SPINWIN_INFO_PANEL_HEIGHT;
    input.object_is_current_8ec48c = 1U;
    input.slider_a_fraction_41f5b4 = 0.25F;
    input.slider_b_fraction_41f5b8 = 0.75F;
    return input;
}

static void test_control_rect_catalog_and_invalid_kind(void)
{
    SpinWinInfoPanelRect rect;

    rect = spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_CLOSE);
    assert(rect.x == 280 && rect.y == 12 && rect.width == 18 && rect.height == 17);
    rect = spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_SLIDER_A);
    assert(rect.x == 120 && rect.y == 45 && rect.width == 169 && rect.height == 16);
    rect = spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_SLIDER_B);
    assert(rect.x == 120 && rect.y == 80 && rect.width == 169 && rect.height == 16);
    rect = spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_DISPLAY_MODE);
    assert(rect.x == 120 && rect.y == 110 && rect.width == 19 && rect.height == 19);
    rect = spinwin_info_panel_control_rect(SPINWIN_INFO_PANEL_CONTROL_ACCEPT);
    assert(rect.x == 102 && rect.y == 139 && rect.width == 93 && rect.height == 20);

    rect = spinwin_info_panel_control_rect((SpinWinInfoPanelControl)99);
    assert(rect.width == 0 && rect.height == 0);
}

static void test_half_open_boundaries_and_active_object_gate(void)
{
    assert(spinwin_info_panel_hit_test(100, 200, 380, 212,
        SPINWIN_INFO_PANEL_CONTROL_CLOSE, 1U) == 1);
    assert(spinwin_info_panel_hit_test(100, 200, 298, 212,
        SPINWIN_INFO_PANEL_CONTROL_CLOSE, 1U) == 0);
    assert(spinwin_info_panel_hit_test(100, 200, 380, 229,
        SPINWIN_INFO_PANEL_CONTROL_CLOSE, 1U) == 0);
    assert(spinwin_info_panel_hit_test(100, 200, 220, 245,
        SPINWIN_INFO_PANEL_CONTROL_SLIDER_A, 1U) == 1);
    assert(spinwin_info_panel_hit_test(100, 200, 389, 245,
        SPINWIN_INFO_PANEL_CONTROL_SLIDER_A, 1U) == 0);
    assert(spinwin_info_panel_hit_test(100, 200, 220, 261,
        SPINWIN_INFO_PANEL_CONTROL_SLIDER_A, 1U) == 0);
    assert(spinwin_info_panel_hit_test(100, 200, 220, 245,
        SPINWIN_INFO_PANEL_CONTROL_SLIDER_A, 0U) == 0);
}

static void test_static_draw_plan_and_marker_positions(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result = spinwin_info_panel_callback_step(&input);

    assert(result.valid == 1U);
    assert(result.base_glyph == 0x46);
    assert(result.base_glyph_x == 99);
    assert(result.base_glyph_y == 199);
    assert(result.close_glyph == 0x4F);
    assert(result.close_glyph_x == 379);
    assert(result.close_glyph_y == 211);
    assert(result.display_mode_glyph_x == 219);
    assert(result.display_mode_glyph_y == 309);
    assert(result.accept_glyph_x == 201);
    assert(result.accept_glyph_y == 338);
    assert(result.draw_display_mode_glyph_48 == 0U);
    assert(result.draw_slider_marker_a == 1U);
    assert(result.draw_slider_marker_b == 1U);
    assert(result.slider_marker_a_x == 265);
    assert(result.slider_marker_a_y == 252);
    assert(result.slider_marker_b_x == 343);
    assert(result.slider_marker_b_y == 287);

    input.display_mode_state_8ed55c = 1U;
    input.cursor_x = 380;
    input.cursor_y = 212;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.draw_display_mode_glyph_48 == 1U);
    assert(result.display_mode_glyph_x == 219);
    assert(result.display_mode_glyph_y == 309);
    assert(result.close_glyph == 0x50);
}

static void test_null_and_inactive_object_behavior(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    result = spinwin_info_panel_callback_step(NULL);
    assert(result.valid == 0U);

    input.object_is_current_8ec48c = 0U;
    input.cursor_x = 380;
    input.cursor_y = 212;
    input.escape_pressed = 0U;
    input.mouse_state_8ec768 = 1U;
    input.input_state_8ec410 = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.hovered[SPINWIN_INFO_PANEL_CONTROL_CLOSE] == 0U);
    assert(result.requests_fade_close_403830 == 0U);
}

static void test_distinct_slider_start_and_release_gates(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    input.cursor_x = 382;
    input.cursor_y = 250;
    input.mouse_state_8ec768 = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.hovered[SPINWIN_INFO_PANEL_CONTROL_SLIDER_A] == 1U);
    assert(result.next_slider_a_state_3c == -1);
    assert(result.calls_fmod_sfx_master_volume == 1U);
    assert(result.writes_sfx_master_volume_global_41f070 == 1U);
    assert(result.sfx_master_volume_0_to_255 == 255);
    assert(result.writes_slider_a_fraction_41f5b4 == 1U);
    assert(result.next_slider_a_fraction_41f5b4 == 1.0F);
    assert(result.slider_marker_a_x == 382);
    assert(result.plays_slider_a_sound_8ea5e4 == 0U);

    input.slider_a_state_3c = -1;
    input.input_state_8ec410 = 1U;
    input.mouse_state_8ec768 = 0U;
    input.cursor_x = 700;
    input.cursor_y = 500;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.next_slider_a_state_3c == 0);
    assert(result.plays_slider_a_sound_8ea5e4 == 1U);
    assert(result.calls_fmod_sfx_master_volume == 0U);
}

static void test_slider_b_clamps_and_updates_both_indicator_objects(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    input.cursor_x = 220;
    input.cursor_y = 281;
    input.mouse_state_8ec768 = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.hovered[SPINWIN_INFO_PANEL_CONTROL_SLIDER_B] == 1U);
    assert(result.next_slider_b_state_38 == -1);
    assert(result.calls_fmod_volume_for_both_music_handles == 1U);
    assert(result.music_volume_0_to_255 == 0);
    assert(result.writes_slider_b_fraction_41f5b8 == 1U);
    assert(result.next_slider_b_fraction_41f5b8 == 0.0F);
    assert(result.slider_marker_b_x == 227);

    input.slider_b_state_38 = -1;
    input.input_state_8ec410 = 1U;
    input.mouse_state_8ec768 = 0U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.next_slider_b_state_38 == 0);
    assert(result.calls_fmod_volume_for_both_music_handles == 0U);
    assert(result.plays_slider_a_sound_8ea5e4 == 0U);
}

static void test_display_mode_toggle_bits_per_pixel_gate_and_arguments(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    input.cursor_x = 225;
    input.cursor_y = 312;
    input.mouse_state_8ec768 = 1U;
    input.desktop_bits_per_pixel = 15;
    input.display_mode_state_8ed55c = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.hovered[SPINWIN_INFO_PANEL_CONTROL_DISPLAY_MODE] == 1U);
    assert(result.requests_display_mode_toggle_40f520 == 0U);

    input.desktop_bits_per_pixel = -1;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_display_mode_toggle_40f520 == 0U);

    input.desktop_bits_per_pixel = 16;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_display_mode_toggle_40f520 == 1U);
    assert(result.display_mode_argument_1 == 24);
    assert(result.display_mode_argument_2 == 0);

    input.display_mode_state_8ed55c = 0U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.display_mode_argument_1 == 16);
    assert(result.display_mode_argument_2 == -1);
}

static void test_close_and_accept_use_release_gate(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    input.cursor_x = 380;
    input.cursor_y = 212;
    input.input_state_8ec410 = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_fade_close_403830 == 1U);
    assert(result.plays_accept_sound_8ea5b0 == 0U);

    input.cursor_x = 220;
    input.cursor_y = 342;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.hovered[SPINWIN_INFO_PANEL_CONTROL_ACCEPT] == 1U);
    assert(result.draw_accept_glyph_4e == 1U);
    assert(result.plays_accept_sound_8ea5b0 == 1U);
    assert(result.requests_fade_close_403830 == 1U);

    input.input_state_8ec410 = 0U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.plays_accept_sound_8ea5b0 == 0U);
    assert(result.requests_fade_close_403830 == 0U);
}

static void test_outside_click_and_escape_dismissal(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    input.cursor_x = 500;
    input.cursor_y = 500;
    input.mouse_state_8ec768 = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_fade_close_403830 == 1U);

    input.cursor_x = 250;
    input.cursor_y = 250;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_fade_close_403830 == 0U);

    input.input_dispatch_gate_8ec758 = 1U;
    input.cursor_x = 500;
    input.cursor_y = 500;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_fade_close_403830 == 1U);

    input.mouse_state_8ec768 = 0U;
    input.escape_pressed = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_fade_close_403830 == 1U);
}


static void test_inactive_object_uses_not_inside_dismissal_path(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    /* sub_0040B6F0 returns false for an inactive object even when the cursor
       is geometrically inside the panel. The callback then tests the same
       outside-dismissal input edge without another active-object check. */
    input.object_is_current_8ec48c = 0U;
    input.cursor_x = input.object_x + 150;
    input.cursor_y = input.object_y + 80;
    input.mouse_state_8ec768 = 1U;

    result = spinwin_info_panel_callback_step(&input);
    assert(result.requests_fade_close_403830 == 1U);
}

static void test_intro_sound_play_and_progress_reset(void)
{
    SpinWinInfoPanelInput input = make_input();
    SpinWinInfoPanelResult result;

    input.object_flag_08 = 1U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.plays_intro_sound_8ea5dc == 1U);
    assert(result.writes_progress_40_zero == 1U);

    input.object_flag_08 = 0U;
    result = spinwin_info_panel_callback_step(&input);
    assert(result.plays_intro_sound_8ea5dc == 0U);
    assert(result.writes_progress_40_zero == 0U);
}

int main(void)
{
    test_control_rect_catalog_and_invalid_kind();
    test_half_open_boundaries_and_active_object_gate();
    test_static_draw_plan_and_marker_positions();
    test_null_and_inactive_object_behavior();
    test_distinct_slider_start_and_release_gates();
    test_slider_b_clamps_and_updates_both_indicator_objects();
    test_display_mode_toggle_bits_per_pixel_gate_and_arguments();
    test_close_and_accept_use_release_gate();
    test_outside_click_and_escape_dismissal();
    test_inactive_object_uses_not_inside_dismissal_path();
    test_intro_sound_play_and_progress_reset();
    puts("Spin & Win glyph-0x46 info-panel callback tests: PASS");
    return 0;
}
