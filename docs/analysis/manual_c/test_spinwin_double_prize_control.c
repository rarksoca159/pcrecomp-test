#include "spinwin_double_prize_control.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static void fill_scores(int32_t scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE],
                        int32_t value)
{
    size_t i;
    for (i = 0U; i < SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE; ++i) {
        scores[i] = value;
    }
}

static void test_modes_zero_through_three_require_strictly_higher_score(void)
{
    int32_t scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE];
    int32_t mode;

    fill_scores(scores, 100);
    for (mode = 0; mode < 4; ++mode) {
        assert(spinwin_double_prize_result_qualifies_as_record(
            mode, 99, scores) == 0);
        assert(spinwin_double_prize_result_qualifies_as_record(
            mode, 100, scores) == 0);
        assert(spinwin_double_prize_result_qualifies_as_record(
            mode, 101, scores) == -1);
    }
}

static void test_mode_four_requires_strictly_lower_score(void)
{
    int32_t scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE];

    fill_scores(scores, 100);
    assert(spinwin_double_prize_result_qualifies_as_record(4, 101, scores) == 0);
    assert(spinwin_double_prize_result_qualifies_as_record(4, 100, scores) == 0);
    assert(spinwin_double_prize_result_qualifies_as_record(4, 99, scores) == -1);
}

static void test_any_of_ten_saved_values_can_qualify(void)
{
    int32_t scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE];

    fill_scores(scores, 100);
    scores[9] = 40;
    assert(spinwin_double_prize_result_qualifies_as_record(0, 41, scores) == -1);

    fill_scores(scores, 100);
    scores[0] = 900;
    assert(spinwin_double_prize_result_qualifies_as_record(4, 899, scores) == -1);
}

static void test_signed_dword_comparisons_and_invalid_modes(void)
{
    int32_t scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE];

    fill_scores(scores, -20);
    assert(spinwin_double_prize_result_qualifies_as_record(2, -19, scores) == -1);
    assert(spinwin_double_prize_result_qualifies_as_record(2, -21, scores) == 0);

    fill_scores(scores, 20);
    assert(spinwin_double_prize_result_qualifies_as_record(4, 19, scores) == -1);
    assert(spinwin_double_prize_result_qualifies_as_record(4, 21, scores) == 0);
    assert(spinwin_double_prize_result_qualifies_as_record(-1, 100, scores) == 0);
    assert(spinwin_double_prize_result_qualifies_as_record(5, 100, scores) == 0);
    assert(spinwin_double_prize_result_qualifies_as_record(0, 100, NULL) == 0);
}

static SpinWinDoublePrizeSpecialInput make_input(void)
{
    SpinWinDoublePrizeSpecialInput input;
    memset(&input, 0, sizeof(input));
    input.wheel_mode = 0;
    input.result_value = 50;
    fill_scores(input.leaderboard_scores, 100);
    return input;
}

static void test_nonzero_status_calls_00404340_first(void)
{
    SpinWinDoublePrizeSpecialInput input = make_input();
    SpinWinDoublePrizeSpecialResult result;

    input.status_41f5a4 = 1;
    input.alternate_path_flag_8eae7c = 1U;
    input.input_reset_active_8ed564 = 1U;

    result = spinwin_double_prize_resolve_special_control(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_SPECIAL_CALL_00404340);
    assert(result.clears_input_state == 0U);
    assert(result.deletes_record_objects == 0U);
}

static void test_alternate_flag_resets_input_only_when_gate_is_active(void)
{
    SpinWinDoublePrizeSpecialInput input = make_input();
    SpinWinDoublePrizeSpecialResult result;

    input.alternate_path_flag_8eae7c = 1U;
    result = spinwin_double_prize_resolve_special_control(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_SPECIAL_INPUT_RESET_GATE_CLOSED);
    assert(result.clears_input_state == 0U);

    input.input_reset_active_8ed564 = 1U;
    input.input_reset_callback_present_8ecef4 = 1U;
    result = spinwin_double_prize_resolve_special_control(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_SPECIAL_INPUT_RESET_CALLBACK);
    assert(result.callback_argument == -1);
    assert(result.clears_input_dispatch_gate == 1U);
    assert(result.clears_input_state == 1U);
    assert(result.notifies_input_callback == 1U);

    input.input_reset_callback_present_8ecef4 = 0U;
    result = spinwin_double_prize_resolve_special_control(&input);
    assert(result.clears_input_state == 1U);
    assert(result.notifies_input_callback == 0U);
}

static void test_nonrecord_result_deletes_only_single_pointer(void)
{
    SpinWinDoublePrizeSpecialInput input = make_input();
    SpinWinDoublePrizeSpecialResult result;

    result = spinwin_double_prize_resolve_special_control(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_SPECIAL_DELETE_ONE_OBJECT);
    assert(result.qualifies_as_record == 0U);
    assert(result.deletes_single_object_8ea590 == 1U);
    assert(result.deletes_record_objects == 0U);
    assert(result.released_object_count == 0U);
}

static void test_new_record_releases_four_objects_and_starts_prices_banner(void)
{
    SpinWinDoublePrizeSpecialInput input = make_input();
    SpinWinDoublePrizeSpecialResult result;
    static const uint32_t expected[4] = {
        UINT32_C(0x008EAD24),
        UINT32_C(0x008EACFC),
        UINT32_C(0x008EAD04),
        UINT32_C(0x008EAC40)
    };

    input.result_value = 101;
    result = spinwin_double_prize_resolve_special_control(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_SPECIAL_RECORD_CLEANUP);
    assert(result.qualifies_as_record == 1U);
    assert(result.deletes_record_objects == 1U);
    assert(result.released_object_count == 4U);
    assert(memcmp(result.released_object_global_addresses,
                  expected, sizeof(expected)) == 0);
    assert(result.writes_8ead28_minus_one == 1U);
    assert(result.writes_8ea738_minus_one == 1U);
    assert(result.starts_prices_message == 1U);
    assert(result.prices_message_text_address ==
           SPINWIN_DOUBLE_PRIZE_PRICES_TEXT_ADDRESS);
    assert(result.resets_prices_message_timer == 1U);
    assert(result.writes_8ea7b0_minus_one == 1U);
    assert(result.clears_8eb1b8_and_8eb1bc == 1U);
}

static void test_new_record_cleanup_runs_even_if_prices_banner_is_busy(void)
{
    SpinWinDoublePrizeSpecialInput input = make_input();
    SpinWinDoublePrizeSpecialResult result;

    input.result_value = 101;
    input.prices_message_busy_8ea7b0 = 1U;
    result = spinwin_double_prize_resolve_special_control(&input);

    assert(result.deletes_record_objects == 1U);
    assert(result.writes_8ead28_minus_one == 1U);
    assert(result.writes_8ea738_minus_one == 1U);
    assert(result.starts_prices_message == 0U);
    assert(result.resets_prices_message_timer == 0U);
}

static void test_popup_open_requests_preserve_object_slots_and_bounds(void)
{
    SpinWinDoublePrizePopupRequest request;

    request = spinwin_double_prize_popup_open_request(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL, 0U);
    assert(request.creation_requested == 1U);
    assert(request.object_storage_global_address == UINT32_C(0x008EAD88));
    assert(request.occupied_slot_global_address == UINT32_C(0x008EAD8C));
    assert(request.opener_function_address == UINT32_C(0x00403D60));
    assert(request.callback_entry_address == UINT32_C(0x004038D0));
    assert(request.x == 166 && request.y == 153);
    assert(request.width == 309 && request.height == 174);

    request = spinwin_double_prize_popup_open_request(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL, 1U);
    assert(request.creation_requested == 0U);
    assert(request.kind == SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);

    request = spinwin_double_prize_popup_open_request(
        SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL, 0U);
    assert(request.creation_requested == 1U);
    assert(request.object_storage_global_address == UINT32_C(0x008EAC58));
    assert(request.occupied_slot_global_address == UINT32_C(0x008EAC5C));
    assert(request.opener_function_address == UINT32_C(0x00403F30));
    assert(request.callback_entry_address == UINT32_C(0x00403DF0));
    assert(request.x == 166 && request.y == 149);
    assert(request.width == 309 && request.height == 182);

    request = spinwin_double_prize_popup_open_request(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL, 0U);
    assert(request.creation_requested == 1U);
    assert(request.object_storage_global_address == UINT32_C(0x008EADD8));
    assert(request.occupied_slot_global_address == UINT32_C(0x008EADDC));
    assert(request.opener_function_address == UINT32_C(0x00404340));
    assert(request.callback_entry_address == UINT32_C(0x00403FC0));
    assert(request.x == 166 && request.y == 165);
    assert(request.width == 309 && request.height == 151);

    request = spinwin_double_prize_popup_open_request(
        SPINWIN_DOUBLE_PRIZE_POPUP_NONE, 0U);
    assert(request.kind == SPINWIN_DOUBLE_PRIZE_POPUP_NONE);
    assert(request.creation_requested == 0U);
}
static void test_null_input_is_rejected(void)
{
    SpinWinDoublePrizeSpecialResult result =
        spinwin_double_prize_resolve_special_control(NULL);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_SPECIAL_INVALID_INPUT);
}


static void test_information_popup_draw_and_close_paths(void)
{
    SpinWinDoublePrizePopupCallbackInput input;
    SpinWinDoublePrizePopupCallbackResult result;

    memset(&input, 0, sizeof(input));
    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_DRAW_ONLY);
    assert(result.base_glyph == 0x51);
    assert(result.close_glyph == 0x4F);

    input.close_region_hovered = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.close_glyph == 0x50);

    input.close_region_clicked = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE);
    assert(result.calls_fade_close_00403830 == 1U);

    input.close_region_clicked = 0U;
    input.left_click_event = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.calls_fade_close_00403830 == 1U);

    input.left_click_event = 0U;
    input.escape_pressed = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.calls_fade_close_00403830 == 1U);
}

static void test_title_popup_hover_and_close_paths(void)
{
    SpinWinDoublePrizePopupCallbackInput input;
    SpinWinDoublePrizePopupCallbackResult result;

    memset(&input, 0, sizeof(input));
    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.base_glyph == 0x47);
    assert(result.optional_state_glyph == 0);
    assert(result.close_glyph == 0x4F);

    input.selection_state_8ead30 = 1;
    input.close_region_hovered = 1U;
    input.row2_hovered = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.optional_state_glyph == 0x4D);
    assert(result.close_glyph == 0x50);
    assert(result.hovered_row_glyph == 0x4B);

    input.close_region_clicked = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE);
    assert(result.calls_fade_close_00403830 == 1U);
    assert(result.writes_8ead30 == 1U && result.value_8ead30 == 0);
}

static void test_title_row_one_selects_between_single_release_and_title_result(void)
{
    SpinWinDoublePrizePopupCallbackInput input;
    SpinWinDoublePrizePopupCallbackResult result;
    static const uint32_t expected[4] = {
        UINT32_C(0x008EAD24),
        UINT32_C(0x008EACFC),
        UINT32_C(0x008EAD04),
        UINT32_C(0x008EAC40)
    };

    memset(&input, 0, sizeof(input));
    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL;
    input.row1_hovered = 1U;
    input.row1_clicked = 1U;
    input.selection_state_8ead30 = 1;
    input.mode_8eac50 = 1;
    input.title_float_gate_41f5bc = 255.0F;

    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.hovered_row_glyph == 0x4A);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_RELEASE_SINGLE_RESULT);
    assert(result.releases_single_object_8ea590 == 1U);
    assert(result.writes_8ead30 == 1U && result.value_8ead30 == -1);
    assert(result.releases_four_result_objects == 0U);

    input.mode_8eac50 = 2;
    input.title_float_gate_41f5bc = 1.0F;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_RELEASE_SINGLE_RESULT);

    input.title_float_gate_41f5bc = 255.0F;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_TITLE_RESULT);
    assert(result.releases_four_result_objects == 1U);
    assert(result.released_object_count == 4U);
    assert(memcmp(result.released_object_global_addresses,
                  expected, sizeof(expected)) == 0);
    assert(result.writes_8ead28_minus_one == 1U);
    assert(result.writes_8ead10_minus_one == 1U);
    assert(result.starts_title_message == 1U);
    assert(result.title_message_text_address ==
           SPINWIN_DOUBLE_PRIZE_TITLE_MESSAGE_TEXT_ADDRESS);
    assert(result.calls_fade_close_00403830 == 1U);

    input.title_message_busy_8ea7b0 = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.releases_four_result_objects == 1U);
    assert(result.starts_title_message == 0U);
    assert(result.title_message_slot_busy == 1U);
}

static void test_title_row_two_releases_results_and_requests_title_message(void)
{
    SpinWinDoublePrizePopupCallbackInput input;
    SpinWinDoublePrizePopupCallbackResult result;

    memset(&input, 0, sizeof(input));
    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL;
    input.row2_hovered = 1U;
    input.row2_clicked = 1U;
    input.selection_state_8ead30 = 1;
    input.title_message_busy_8ea7b0 = 1U;

    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.hovered_row_glyph == 0x4B);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_TITLE_RESULT);
    assert(result.releases_four_result_objects == 1U);
    assert(result.writes_8ead28_minus_one == 1U);
    assert(result.writes_8ead10_zero == 1U);
    assert(result.writes_8ead30 == 1U && result.value_8ead30 == 0);
    assert(result.starts_title_message == 0U);
    assert(result.title_message_slot_busy == 1U);
    assert(result.calls_fade_close_00403830 == 1U);
}

static void test_title_row_three_and_outside_click_close(void)
{
    SpinWinDoublePrizePopupCallbackInput input;
    SpinWinDoublePrizePopupCallbackResult result;

    memset(&input, 0, sizeof(input));
    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL;
    input.row3_hovered = 1U;
    input.row3_clicked = 1U;
    input.selection_state_8ead30 = 1;

    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.hovered_row_glyph == 0x4C);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE);
    assert(result.calls_fade_close_00403830 == 1U);
    assert(result.writes_8ead30 == 1U && result.value_8ead30 == 0);
    assert(result.releases_four_result_objects == 0U);

    input.row3_clicked = 0U;
    input.outside_panel_left_click = 1U;
    result = spinwin_double_prize_popup_callback_step(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE);
    assert(result.writes_8ead30 == 1U && result.value_8ead30 == 0);
}


int main(void)
{
    test_modes_zero_through_three_require_strictly_higher_score();
    test_mode_four_requires_strictly_lower_score();
    test_any_of_ten_saved_values_can_qualify();
    test_signed_dword_comparisons_and_invalid_modes();
    test_nonzero_status_calls_00404340_first();
    test_alternate_flag_resets_input_only_when_gate_is_active();
    test_nonrecord_result_deletes_only_single_pointer();
    test_new_record_releases_four_objects_and_starts_prices_banner();
    test_new_record_cleanup_runs_even_if_prices_banner_is_busy();
    test_popup_open_requests_preserve_object_slots_and_bounds();
    test_information_popup_draw_and_close_paths();
    test_title_popup_hover_and_close_paths();
    test_title_row_one_selects_between_single_release_and_title_result();
    test_title_row_two_releases_results_and_requests_title_message();
    test_title_row_three_and_outside_click_close();
    test_null_input_is_rejected();

    puts("SpinWin 2x Prize special-control tests: PASS");
    return 0;
}
