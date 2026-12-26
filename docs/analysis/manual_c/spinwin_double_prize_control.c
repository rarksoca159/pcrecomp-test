#include "spinwin_double_prize_control.h"

#include <stddef.h>
#include <string.h>

int32_t spinwin_double_prize_result_qualifies_as_record(
    int32_t wheel_mode,
    int32_t result_value,
    const int32_t leaderboard_scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE])
{
    size_t i;

    if (leaderboard_scores == NULL || wheel_mode < 0 || wheel_mode > 4) {
        return 0;
    }

    for (i = 0U; i < SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE; ++i) {
        if (wheel_mode == 4) {
            if (result_value < leaderboard_scores[i]) {
                return -1;
            }
        } else if (result_value > leaderboard_scores[i]) {
            return -1;
        }
    }

    return 0;
}

SpinWinDoublePrizeSpecialResult spinwin_double_prize_resolve_special_control(
    const SpinWinDoublePrizeSpecialInput *input)
{
    SpinWinDoublePrizeSpecialResult result;
    static const uint32_t released_globals[
        SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT
    ] = {
        UINT32_C(0x008EAD24),
        UINT32_C(0x008EACFC),
        UINT32_C(0x008EAD04),
        UINT32_C(0x008EAC40)
    };

    memset(&result, 0, sizeof(result));
    result.action = SPINWIN_DOUBLE_PRIZE_SPECIAL_INVALID_INPUT;

    if (input == NULL || input->wheel_mode < 0 || input->wheel_mode > 4) {
        return result;
    }

    if (input->status_41f5a4 != 0) {
        result.action = SPINWIN_DOUBLE_PRIZE_SPECIAL_CALL_00404340;
        return result;
    }

    if (input->alternate_path_flag_8eae7c != 0U) {
        if (input->input_reset_active_8ed564 == 0U) {
            result.action = SPINWIN_DOUBLE_PRIZE_SPECIAL_INPUT_RESET_GATE_CLOSED;
            return result;
        }

        result.action = SPINWIN_DOUBLE_PRIZE_SPECIAL_INPUT_RESET_CALLBACK;
        result.callback_argument = -1;
        result.clears_input_dispatch_gate = 1U;
        result.clears_input_state = 1U;
        result.notifies_input_callback =
            (uint8_t)(input->input_reset_callback_present_8ecef4 != 0U);
        return result;
    }

    result.qualifies_as_record =
        (uint8_t)(spinwin_double_prize_result_qualifies_as_record(
            input->wheel_mode,
            input->result_value,
            input->leaderboard_scores) != 0);

    if (result.qualifies_as_record == 0U) {
        result.action = SPINWIN_DOUBLE_PRIZE_SPECIAL_DELETE_ONE_OBJECT;
        result.deletes_single_object_8ea590 = 1U;
        return result;
    }

    result.action = SPINWIN_DOUBLE_PRIZE_SPECIAL_RECORD_CLEANUP;
    result.deletes_record_objects = 1U;
    result.released_object_count =
        SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT;
    memcpy(result.released_object_global_addresses,
           released_globals, sizeof(released_globals));
    result.writes_8ead28_minus_one = 1U;
    result.writes_8ea738_minus_one = 1U;

    if (input->prices_message_busy_8ea7b0 == 0U) {
        result.starts_prices_message = 1U;
        result.prices_message_text_address =
            SPINWIN_DOUBLE_PRIZE_PRICES_TEXT_ADDRESS;
        result.resets_prices_message_timer = 1U;
        result.writes_8ea7b0_minus_one = 1U;
        result.clears_8eb1b8_and_8eb1bc = 1U;
    }

    return result;
}


SpinWinDoublePrizePopupRequest spinwin_double_prize_popup_open_request(
    SpinWinDoublePrizePopupKind kind,
    uint8_t object_slot_already_occupied)
{
    SpinWinDoublePrizePopupRequest request;

    memset(&request, 0, sizeof(request));
    request.kind = kind;

    if (kind == SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL) {
        request.object_storage_global_address = UINT32_C(0x008EAD88);
        request.occupied_slot_global_address = UINT32_C(0x008EAD8C);
        request.opener_function_address = UINT32_C(0x00403D60);
        request.callback_entry_address = UINT32_C(0x004038D0);
        request.x = 166;
        request.y = 153;
        request.width = 309;
        request.height = 174;
    } else if (kind == SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL) {
        request.object_storage_global_address = UINT32_C(0x008EAC58);
        request.occupied_slot_global_address = UINT32_C(0x008EAC5C);
        request.opener_function_address = UINT32_C(0x00403F30);
        request.callback_entry_address = UINT32_C(0x00403DF0);
        request.x = 166;
        request.y = 149;
        request.width = 309;
        request.height = 182;
    } else if (kind == SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL) {
        request.object_storage_global_address = UINT32_C(0x008EADD8);
        request.occupied_slot_global_address = UINT32_C(0x008EADDC);
        request.opener_function_address = UINT32_C(0x00404340);
        request.callback_entry_address = UINT32_C(0x00403FC0);
        request.x = 166;
        request.y = 165;
        request.width = 309;
        request.height = 151;
    } else {
        request.kind = SPINWIN_DOUBLE_PRIZE_POPUP_NONE;
        return request;
    }

    request.creation_requested =
        (uint8_t)(object_slot_already_occupied == 0U);
    return request;
}


SpinWinDoublePrizePopupCallbackResult
spinwin_double_prize_popup_callback_step(
    const SpinWinDoublePrizePopupCallbackInput *input)
{
    SpinWinDoublePrizePopupCallbackResult result;
    static const uint32_t released_globals[
        SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT
    ] = {
        UINT32_C(0x008EAD24),
        UINT32_C(0x008EACFC),
        UINT32_C(0x008EAD04),
        UINT32_C(0x008EAC40)
    };

    memset(&result, 0, sizeof(result));
    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_INVALID;

    if (input == NULL ||
        (input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL &&
         input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL)) {
        return result;
    }

    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_DRAW_ONLY;
    result.base_glyph =
        input->kind == SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL ? 0x51 : 0x47;
    result.close_glyph =
        input->close_region_hovered != 0U ? 0x50 : 0x4F;

    if (input->kind == SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL) {
        if (input->close_region_clicked != 0U ||
            input->left_click_event != 0U ||
            input->escape_pressed != 0U) {
            result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE;
            result.calls_fade_close_00403830 = 1U;
        }
        return result;
    }

    if (input->selection_state_8ead30 != 0) {
        result.optional_state_glyph = 0x4D;
    }

    if (input->close_region_clicked != 0U ||
        input->outside_panel_left_click != 0U ||
        input->escape_pressed != 0U) {
        result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE;
        result.calls_fade_close_00403830 = 1U;
        result.writes_8ead30 = 1U;
        result.value_8ead30 = 0;
        return result;
    }

    if (input->row1_hovered != 0U) {
        result.hovered_row_glyph = 0x4A;
    } else if (input->row2_hovered != 0U) {
        result.hovered_row_glyph = 0x4B;
    } else if (input->row3_hovered != 0U) {
        result.hovered_row_glyph = 0x4C;
    }

    if (input->row1_clicked != 0U) {
        if (input->mode_8eac50 == SPINWIN_DOUBLE_PRIZE_TITLE_MODE_VALUE &&
            input->title_float_gate_41f5bc ==
                SPINWIN_DOUBLE_PRIZE_TITLE_FLOAT_GATE) {
            result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_TITLE_RESULT;
            result.releases_four_result_objects = 1U;
            result.released_object_count =
                SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT;
            memcpy(result.released_object_global_addresses,
                   released_globals, sizeof(released_globals));
            result.writes_8ead28_minus_one = 1U;
            result.writes_8ead10_minus_one = 1U;
            result.title_message_slot_busy =
                (uint8_t)(input->title_message_busy_8ea7b0 != 0U);
            if (input->title_message_busy_8ea7b0 == 0U) {
                result.starts_title_message = 1U;
                result.title_message_text_address =
                    SPINWIN_DOUBLE_PRIZE_TITLE_MESSAGE_TEXT_ADDRESS;
            }
            result.calls_fade_close_00403830 = 1U;
        } else {
            result.action =
                SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_RELEASE_SINGLE_RESULT;
            result.releases_single_object_8ea590 = 1U;
            result.writes_8ead30 = 1U;
            result.value_8ead30 = -1;
        }
        return result;
    }

    if (input->row2_clicked != 0U) {
        result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_TITLE_RESULT;
        result.releases_four_result_objects = 1U;
        result.released_object_count =
            SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT;
        memcpy(result.released_object_global_addresses,
               released_globals, sizeof(released_globals));
        result.writes_8ead28_minus_one = 1U;
        result.writes_8ead10_zero = 1U;
        result.writes_8ead30 = 1U;
        result.value_8ead30 = 0;
        result.title_message_slot_busy =
            (uint8_t)(input->title_message_busy_8ea7b0 != 0U);
        if (input->title_message_busy_8ea7b0 == 0U) {
            result.starts_title_message = 1U;
            result.title_message_text_address =
                SPINWIN_DOUBLE_PRIZE_TITLE_MESSAGE_TEXT_ADDRESS;
        }
        result.calls_fade_close_00403830 = 1U;
        return result;
    }

    if (input->row3_clicked != 0U) {
        result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE;
        result.calls_fade_close_00403830 = 1U;
        result.writes_8ead30 = 1U;
        result.value_8ead30 = 0;
    }

    return result;
}
