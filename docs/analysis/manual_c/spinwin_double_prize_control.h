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
    SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL,
    SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL
} SpinWinDoublePrizePopupKind;

typedef struct SpinWinDoublePrizePopupRequest {
    SpinWinDoublePrizePopupKind kind;
    uint8_t creation_requested;
    uint32_t object_storage_global_address;
    uint32_t occupied_slot_global_address;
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

/* Describes the object creation performed by sub_00403D60 or sub_00403F30. */
SpinWinDoublePrizePopupRequest spinwin_double_prize_popup_open_request(
    SpinWinDoublePrizePopupKind kind,
    uint8_t object_slot_already_occupied);

#ifdef __cplusplus
}
#endif

#endif
