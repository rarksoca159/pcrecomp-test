#ifndef SPINWIN_DOUBLE_PRIZE_CONTROL_H
#define SPINWIN_DOUBLE_PRIZE_CONTROL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE 10U
#define SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT 4U
#define SPINWIN_DOUBLE_PRIZE_PRICES_TEXT_ADDRESS UINT32_C(0x004237F4)

typedef enum SpinWinDoublePrizePopupKind {
    SPINWIN_DOUBLE_PRIZE_POPUP_NONE = 0,
    SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL,   /* 0x008EAD88, glyph 0x46 */
    SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL, /* 0x008EAC58, glyph 0x51 */
    SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL  /* 0x008EADD8, glyph 0x47 */
} SpinWinDoublePrizePopupKind;

typedef struct SpinWinDoublePrizePopupRequest {
    SpinWinDoublePrizePopupKind kind;
    uint8_t creation_requested;
    uint32_t object_storage_global_address;
    uint32_t occupied_slot_global_address;
    uint32_t opener_function_address;
    uint32_t callback_entry_address;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} SpinWinDoublePrizePopupRequest;

typedef enum SpinWinDoublePrizeSpecialAction {
    SPINWIN_DOUBLE_PRIZE_SPECIAL_INVALID_INPUT = 0,
    SPINWIN_DOUBLE_PRIZE_SPECIAL_NO_ACTION,
    SPINWIN_DOUBLE_PRIZE_SPECIAL_CALL_00404340,
    SPINWIN_DOUBLE_PRIZE_SPECIAL_INPUT_RESET_GATE_CLOSED,
    SPINWIN_DOUBLE_PRIZE_SPECIAL_INPUT_RESET_CALLBACK,
    SPINWIN_DOUBLE_PRIZE_SPECIAL_DELETE_ONE_OBJECT,
    SPINWIN_DOUBLE_PRIZE_SPECIAL_RECORD_CLEANUP
} SpinWinDoublePrizeSpecialAction;

typedef struct SpinWinDoublePrizeSpecialInput {
    int32_t wheel_mode;
    int32_t result_value;
    int32_t leaderboard_scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE];

    int32_t status_41f5a4;
    uint32_t alternate_path_flag_8eae7c;
    uint32_t input_reset_active_8ed564;
    uint32_t input_reset_callback_present_8ecef4;
    uint32_t prices_message_busy_8ea7b0;
} SpinWinDoublePrizeSpecialInput;

typedef struct SpinWinDoublePrizeSpecialResult {
    SpinWinDoublePrizeSpecialAction action;
    int32_t callback_argument;
    uint8_t qualifies_as_record;
    uint8_t clears_input_dispatch_gate;
    uint8_t clears_input_state;
    uint8_t notifies_input_callback;
    uint8_t deletes_single_object_8ea590;
    uint8_t deletes_record_objects;
    uint32_t released_object_global_addresses[
        SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT
    ];
    uint8_t released_object_count;
    uint8_t writes_8ead28_minus_one;
    uint8_t writes_8ea738_minus_one;
    uint8_t starts_prices_message;
    uint32_t prices_message_text_address;
    uint8_t resets_prices_message_timer;
    uint8_t writes_8ea7b0_minus_one;
    uint8_t clears_8eb1b8_and_8eb1bc;
} SpinWinDoublePrizeSpecialResult;

/*
 * Reconstructs sub_004020B0.
 *
 * Modes 0..3 qualify when result_value is strictly greater than at least
 * one of the ten saved values. Mode 4 qualifies when it is strictly less
 * than at least one saved value. Comparisons are signed x86 DWORD compares.
 *
 * Returns -1 for a qualifying result and 0 otherwise. Invalid modes return 0.
 */
int32_t spinwin_double_prize_result_qualifies_as_record(
    int32_t wheel_mode,
    int32_t result_value,
    const int32_t leaderboard_scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE]);

/*
 * Reconstructs the state/action branch reached after the fourth event-2
 * control has passed both hit-test and left-click gates.
 *
 * It describes frees, global writes, and callback/banner requests without
 * calling guest functions or freeing host memory.
 */
SpinWinDoublePrizeSpecialResult spinwin_double_prize_resolve_special_control(
    const SpinWinDoublePrizeSpecialInput *input);

/* Describes the three static popup openers sub_00403D60, sub_00403F30, and sub_00404340. */
SpinWinDoublePrizePopupRequest spinwin_double_prize_popup_open_request(
    SpinWinDoublePrizePopupKind kind,
    uint8_t object_slot_already_occupied);


#define SPINWIN_DOUBLE_PRIZE_TITLE_MESSAGE_TEXT_ADDRESS UINT32_C(0x00423A0C)
#define SPINWIN_DOUBLE_PRIZE_TITLE_MODE_VALUE INT32_C(2)
#define SPINWIN_DOUBLE_PRIZE_TITLE_FLOAT_GATE 255.0F

typedef struct SpinWinDoublePrizePopupCallbackInput {
    SpinWinDoublePrizePopupKind kind;
    uint8_t close_region_hovered;
    uint8_t close_region_clicked;
    uint8_t escape_pressed;
    uint8_t left_click_event;
    uint8_t outside_panel_left_click;
    uint8_t row1_hovered;
    uint8_t row1_clicked;
    uint8_t row2_hovered;
    uint8_t row2_clicked;
    uint8_t row3_hovered;
    uint8_t row3_clicked;
    int32_t selection_state_8ead30;
    int32_t mode_8eac50;
    float title_float_gate_41f5bc;
    uint32_t title_message_busy_8ea7b0;
} SpinWinDoublePrizePopupCallbackInput;

typedef enum SpinWinDoublePrizePopupCallbackAction {
    SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_INVALID = 0,
    SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_DRAW_ONLY,
    SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_CLOSE,
    SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_RELEASE_SINGLE_RESULT,
    SPINWIN_DOUBLE_PRIZE_POPUP_CALLBACK_TITLE_RESULT
} SpinWinDoublePrizePopupCallbackAction;

typedef struct SpinWinDoublePrizePopupCallbackResult {
    SpinWinDoublePrizePopupCallbackAction action;
    int32_t base_glyph;
    int32_t close_glyph;
    int32_t optional_state_glyph;
    int32_t hovered_row_glyph;
    uint8_t calls_fade_close_00403830;
    uint8_t writes_8ead30;
    int32_t value_8ead30;
    uint8_t releases_single_object_8ea590;
    uint8_t releases_four_result_objects;
    uint32_t released_object_global_addresses[
        SPINWIN_DOUBLE_PRIZE_RELEASED_OBJECT_COUNT
    ];
    uint8_t released_object_count;
    uint8_t writes_8ead28_minus_one;
    uint8_t writes_8ead10_minus_one;
    uint8_t writes_8ead10_zero;
    uint8_t starts_title_message;
    uint8_t title_message_slot_busy;
    uint32_t title_message_text_address;
} SpinWinDoublePrizePopupCallbackResult;

/*
 * Produces the draw and state-action requests for popup callbacks
 * sub_00403DF0 (notice panel) and sub_00403FC0 (title-row panel).
 *
 * The glyph-0x46 info panel callback sub_004038D0 is not modeled here.
 * Hit-test results are explicit inputs; the caller must use the original
 * active-object test, half-open rectangles, and mouse edge conditions.
 * No object is freed and no guest global or callback is executed here.
 *
 * For the title panel, row 1 enters the four-object Title-message path only
 * when mode 0x008EAC50 equals 2 and float 0x0041F5BC equals 255.0f.
 * Other row-1 clicks release 0x008EA590 and write -1 to 0x008EAD30.
 * Row 2 always performs the four-object Title path; row 3 closes the panel
 * and clears 0x008EAD30.
 */
SpinWinDoublePrizePopupCallbackResult
spinwin_double_prize_popup_callback_step(
    const SpinWinDoublePrizePopupCallbackInput *input);

#ifdef __cplusplus
}
#endif

#endif
