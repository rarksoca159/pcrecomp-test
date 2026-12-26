#include "spinwin_double_prize_popup_hit_test.h"

#include <string.h>

static int rectangle_contains(int32_t cursor_x,
                              int32_t cursor_y,
                              int64_t left,
                              int64_t top,
                              int32_t width,
                              int32_t height)
{
    const int64_t right = left + (int64_t)width;
    const int64_t bottom = top + (int64_t)height;

    return (int64_t)cursor_x >= left && (int64_t)cursor_x < right &&
           (int64_t)cursor_y >= top && (int64_t)cursor_y < bottom;
}

static int object_rectangle_contains(
    const SpinWinDoublePrizePopupHitTestInput *input,
    int32_t offset_x,
    int32_t offset_y,
    int32_t width,
    int32_t height)
{
    if (input->object_is_active == 0U) {
        return 0;
    }

    return rectangle_contains(input->cursor_x,
                              input->cursor_y,
                              (int64_t)input->object_x + offset_x,
                              (int64_t)input->object_y + offset_y,
                              width,
                              height);
}

static int click_gate_open(const SpinWinDoublePrizePopupHitTestInput *input)
{
    return input->input_gate_8ec758 == 0U &&
           input->input_state_8ec410 != 0U &&
           input->input_state_8ec768 == 0U;
}

static int dismiss_edge_active(const SpinWinDoublePrizePopupHitTestInput *input)
{
    return input->input_state_8ec410 == 0U &&
           input->input_state_8ec768 != 0U;
}

SpinWinDoublePrizePopupHitTestResult spinwin_double_prize_popup_hit_test(
    const SpinWinDoublePrizePopupHitTestInput *input)
{
    SpinWinDoublePrizePopupHitTestResult result;
    int can_click;
    int dismiss_edge;

    memset(&result, 0, sizeof(result));
    if (input == NULL ||
        (input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL &&
         input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL)) {
        return result;
    }

    result.valid = 1U;
    can_click = click_gate_open(input);
    dismiss_edge = dismiss_edge_active(input);

    result.close_region_hovered = (uint8_t)object_rectangle_contains(
        input,
        SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_X,
        SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_Y,
        SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_WIDTH,
        SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_HEIGHT);
    result.close_region_clicked = (uint8_t)(
        result.close_region_hovered != 0U && can_click);

    if (input->kind == SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL) {
        result.left_click_event = (uint8_t)dismiss_edge;
        return result;
    }

    result.panel_contains_cursor = (uint8_t)(
        input->object_is_active != 0U &&
        rectangle_contains(input->cursor_x,
                           input->cursor_y,
                           (int64_t)input->object_x,
                           (int64_t)input->object_y,
                           input->object_width,
                           input->object_height));
    result.outside_panel_left_click = (uint8_t)(
        result.panel_contains_cursor == 0U && dismiss_edge);

    result.row1_hovered = (uint8_t)object_rectangle_contains(
        input,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_X,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW1_Y,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_WIDTH,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_HEIGHT);
    result.row1_clicked = (uint8_t)(result.row1_hovered != 0U && can_click);

    result.row2_hovered = (uint8_t)object_rectangle_contains(
        input,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_X,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW2_Y,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_WIDTH,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_HEIGHT);
    result.row2_clicked = (uint8_t)(result.row2_hovered != 0U && can_click);

    result.row3_hovered = (uint8_t)object_rectangle_contains(
        input,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_X,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW3_Y,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_WIDTH,
        SPINWIN_DOUBLE_PRIZE_TITLE_ROW_HEIGHT);
    result.row3_clicked = (uint8_t)(result.row3_hovered != 0U && can_click);

    return result;
}

SpinWinDoublePrizePopupCallbackResult
spinwin_double_prize_popup_callback_step_from_hit_test(
    const SpinWinDoublePrizePopupHitTestInput *hit_input,
    const SpinWinDoublePrizePopupCallbackInput *state_input)
{
    SpinWinDoublePrizePopupCallbackInput combined;
    SpinWinDoublePrizePopupHitTestResult hit;

    if (hit_input == NULL || state_input == NULL ||
        hit_input->kind != state_input->kind) {
        return spinwin_double_prize_popup_callback_step(NULL);
    }

    hit = spinwin_double_prize_popup_hit_test(hit_input);
    if (hit.valid == 0U) {
        return spinwin_double_prize_popup_callback_step(NULL);
    }

    combined = *state_input;
    combined.close_region_hovered = hit.close_region_hovered;
    combined.close_region_clicked = hit.close_region_clicked;
    combined.left_click_event = hit.left_click_event;
    combined.outside_panel_left_click = hit.outside_panel_left_click;
    combined.row1_hovered = hit.row1_hovered;
    combined.row1_clicked = hit.row1_clicked;
    combined.row2_hovered = hit.row2_hovered;
    combined.row2_clicked = hit.row2_clicked;
    combined.row3_hovered = hit.row3_hovered;
    combined.row3_clicked = hit.row3_clicked;

    return spinwin_double_prize_popup_callback_step(&combined);
}
