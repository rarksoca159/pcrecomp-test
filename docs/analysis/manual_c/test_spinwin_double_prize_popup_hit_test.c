#include "spinwin_double_prize_popup_hit_test.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static SpinWinDoublePrizePopupHitTestInput make_hit_input(
    SpinWinDoublePrizePopupKind kind)
{
    SpinWinDoublePrizePopupHitTestInput input;
    memset(&input, 0, sizeof(input));
    input.kind = kind;
    input.object_is_active = 1U;
    input.object_x = 100;
    input.object_y = 200;
    input.object_width = 309;
    input.object_height = kind == SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL
                              ? 182 : 151;
    input.input_state_8ec410 = 1U;
    return input;
}

static SpinWinDoublePrizePopupCallbackInput make_state_input(
    SpinWinDoublePrizePopupKind kind)
{
    SpinWinDoublePrizePopupCallbackInput input;
    memset(&input, 0, sizeof(input));
    input.kind = kind;
    return input;
}

static void test_close_rectangle_and_half_open_edges(void)
{
    SpinWinDoublePrizePopupHitTestInput input = make_hit_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL);
    SpinWinDoublePrizePopupHitTestResult result;

    input.cursor_x = 379;
    input.cursor_y = 212;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.valid == 1U);
    assert(result.close_region_hovered == 0U);

    input.cursor_x = 380;
    input.cursor_y = 212;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_hovered == 1U);
    assert(result.close_region_clicked == 1U);

    input.cursor_x = 397;
    input.cursor_y = 228;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_hovered == 1U);

    input.cursor_x = 398;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_hovered == 0U);

    input.cursor_x = 380;
    input.cursor_y = 229;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_hovered == 0U);
}

static void test_click_gate_matches_input_helper_conditions(void)
{
    SpinWinDoublePrizePopupHitTestInput input = make_hit_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupHitTestResult result;

    input.cursor_x = input.object_x + SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_X;
    input.cursor_y = input.object_y + SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_Y;
    input.input_gate_8ec758 = 1U;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_hovered == 1U);
    assert(result.close_region_clicked == 0U);

    input.input_gate_8ec758 = 0U;
    input.input_state_8ec410 = 0U;
    input.input_state_8ec768 = 0U;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_clicked == 0U);

    input.input_state_8ec410 = 1U;
    input.input_state_8ec768 = 1U;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_clicked == 0U);

    input.input_state_8ec768 = 0U;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_clicked == 1U);
}

static void test_inactive_object_suppresses_all_hover_tests(void)
{
    SpinWinDoublePrizePopupHitTestInput input = make_hit_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupHitTestResult result;

    input.object_is_active = 0U;
    input.cursor_x = input.object_x + SPINWIN_DOUBLE_PRIZE_TITLE_ROW_X;
    input.cursor_y = input.object_y + SPINWIN_DOUBLE_PRIZE_TITLE_ROW1_Y;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.close_region_hovered == 0U);
    assert(result.row1_hovered == 0U);
    assert(result.row2_hovered == 0U);
    assert(result.row3_hovered == 0U);
    assert(result.panel_contains_cursor == 0U);
}

static void test_all_three_title_rows_use_original_rectangles(void)
{
    SpinWinDoublePrizePopupHitTestInput input = make_hit_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupHitTestResult result;

    input.cursor_x = input.object_x + 62;
    input.cursor_y = input.object_y + 45;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.row1_hovered == 1U && result.row1_clicked == 1U);
    assert(result.row2_hovered == 0U && result.row3_hovered == 0U);

    input.cursor_x = input.object_x + 246; /* 62 + 185 - 1 */
    input.cursor_y = input.object_y + 64;  /* 45 + 20 - 1 */
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.row1_hovered == 1U);

    input.cursor_x = input.object_x + 247; /* right edge is exclusive */
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.row1_hovered == 0U);

    input.cursor_x = input.object_x + 62;
    input.cursor_y = input.object_y + 73;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.row2_hovered == 1U && result.row2_clicked == 1U);

    input.cursor_y = input.object_y + 101;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.row3_hovered == 1U && result.row3_clicked == 1U);
}

static void test_full_panel_bounds_and_outside_dismiss_edge(void)
{
    SpinWinDoublePrizePopupHitTestInput input = make_hit_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupHitTestResult result;

    input.object_x = 166;
    input.object_y = 165;
    input.object_width = 309;
    input.object_height = 151;
    input.input_state_8ec410 = 0U;
    input.input_state_8ec768 = 1U;

    input.cursor_x = 166;
    input.cursor_y = 165;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.panel_contains_cursor == 1U);
    assert(result.outside_panel_left_click == 0U);

    input.cursor_x = 475; /* x + width is exclusive */
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.panel_contains_cursor == 0U);
    assert(result.outside_panel_left_click == 1U);

    input.cursor_x = 166;
    input.cursor_y = 316; /* y + height is exclusive */
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.panel_contains_cursor == 0U);
    assert(result.outside_panel_left_click == 1U);

    input.input_state_8ec768 = 0U;
    result = spinwin_double_prize_popup_hit_test(&input);
    assert(result.outside_panel_left_click == 0U);
}

static void test_notice_global_dismiss_event_and_composed_callback(void)
{
    SpinWinDoublePrizePopupHitTestInput hit = make_hit_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL);
    SpinWinDoublePrizePopupCallbackInput state = make_state_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL);
    SpinWinDoublePrizePopupCallbackResult result;

    hit.cursor_x = hit.object_x + 20;
    hit.cursor_y = hit.object_y + 20;
    hit.input_state_8ec410 = 0U;
    hit.input_state_8ec768 = 1U;
    result = spinwin_double_prize_popup_callback_step_from_hit_test(
        &hit, &state);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE);
    assert(result.calls_fade_close_00403830 == 1U);

    hit.kind = SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL;
    hit.cursor_x = hit.object_x + SPINWIN_DOUBLE_PRIZE_TITLE_ROW_X;
    hit.cursor_y = hit.object_y + SPINWIN_DOUBLE_PRIZE_TITLE_ROW1_Y;
    hit.input_state_8ec410 = 1U;
    hit.input_state_8ec768 = 0U;
    state = make_state_input(SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    state.mode_8eac50 = SPINWIN_DOUBLE_PRIZE_TITLE_MODE_VALUE;
    state.title_float_gate_41f5bc = SPINWIN_DOUBLE_PRIZE_TITLE_FLOAT_GATE;
    result = spinwin_double_prize_popup_callback_step_from_hit_test(
        &hit, &state);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_TITLE_RESULT);
    assert(result.releases_four_result_objects == 1U);
    assert(result.starts_title_message == 1U);
}

static void test_invalid_and_mismatched_inputs_are_rejected(void)
{
    SpinWinDoublePrizePopupHitTestInput hit = make_hit_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupCallbackInput state = make_state_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupHitTestResult hit_result;
    SpinWinDoublePrizePopupCallbackResult callback_result;

    hit.kind = SPINWIN_DOUBLE_PRIZE_POPUP_NONE;
    hit_result = spinwin_double_prize_popup_hit_test(&hit);
    assert(hit_result.valid == 0U);

    callback_result = spinwin_double_prize_popup_callback_step_from_hit_test(
        &hit, &state);
    assert(callback_result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_INVALID);
}

int main(void)
{
    test_close_rectangle_and_half_open_edges();
    test_click_gate_matches_input_helper_conditions();
    test_inactive_object_suppresses_all_hover_tests();
    test_all_three_title_rows_use_original_rectangles();
    test_full_panel_bounds_and_outside_dismiss_edge();
    test_notice_global_dismiss_event_and_composed_callback();
    test_invalid_and_mismatched_inputs_are_rejected();
    puts("Spin & Win Double Prize popup hit-test tests: PASS");
    return 0;
}
