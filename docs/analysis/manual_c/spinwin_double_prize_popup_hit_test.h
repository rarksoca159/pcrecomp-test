#ifndef SPINWIN_DOUBLE_PRIZE_POPUP_HIT_TEST_H
#define SPINWIN_DOUBLE_PRIZE_POPUP_HIT_TEST_H

#include "spinwin_double_prize_control.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_X INT32_C(280)
#define SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_Y INT32_C(12)
#define SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_WIDTH INT32_C(18)
#define SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_HEIGHT INT32_C(17)
#define SPINWIN_DOUBLE_PRIZE_TITLE_ROW_X INT32_C(62)
#define SPINWIN_DOUBLE_PRIZE_TITLE_ROW_WIDTH INT32_C(185)
#define SPINWIN_DOUBLE_PRIZE_TITLE_ROW_HEIGHT INT32_C(20)
#define SPINWIN_DOUBLE_PRIZE_TITLE_ROW1_Y INT32_C(45)
#define SPINWIN_DOUBLE_PRIZE_TITLE_ROW2_Y INT32_C(73)
#define SPINWIN_DOUBLE_PRIZE_TITLE_ROW3_Y INT32_C(101)

typedef struct SpinWinDoublePrizePopupHitTestInput {
    SpinWinDoublePrizePopupKind kind;
    uint8_t object_is_active; /* object == global 0x008EC48C */
    int32_t object_x;          /* object + 0x10 */
    int32_t object_y;          /* object + 0x14 */
    int32_t object_width;      /* object + 0x18 */
    int32_t object_height;     /* object + 0x1C */
    int32_t cursor_x;          /* global 0x008ECB88 */
    int32_t cursor_y;          /* global 0x008ECB8C */

    /* Inputs consumed by sub_0040AC80, the click-edge gate. */
    uint32_t input_gate_8ec758;
    uint32_t input_state_8ec410;
    uint32_t input_state_8ec768;
} SpinWinDoublePrizePopupHitTestInput;

typedef struct SpinWinDoublePrizePopupHitTestResult {
    uint8_t valid;
    uint8_t close_region_hovered;
    uint8_t close_region_clicked;
    uint8_t left_click_event;
    uint8_t panel_contains_cursor;
    uint8_t outside_panel_left_click;
    uint8_t row1_hovered;
    uint8_t row1_clicked;
    uint8_t row2_hovered;
    uint8_t row2_clicked;
    uint8_t row3_hovered;
    uint8_t row3_clicked;
} SpinWinDoublePrizePopupHitTestResult;

/*
 * Reconstructs sub_0040B6B0 / sub_0040B6F0 / sub_0040B6A0 for the two
 * Double Prize popup callbacks. All popup rectangles are object-relative
 * and use the original half-open edges: left <= x < right, top <= y < bottom.
 *
 * The object-active check is required for hover rectangles and the full-panel
 * containment helper. The click gate is true only when 0x008EC758 == 0,
 * 0x008EC410 != 0, and 0x008EC768 == 0. The separate dismiss edge is true
 * when 0x008EC410 == 0 and 0x008EC768 != 0; this drives the info panel's
 * global left-click dismissal and the title panel's outside-panel dismissal.
 *
 * No guest memory is accessed or changed. The input carries snapshots of the
 * guest fields and cursor values. Rectangle edge additions use widened host
 * arithmetic; normal popup dimensions match the original x86 behavior.
 */
SpinWinDoublePrizePopupHitTestResult spinwin_double_prize_popup_hit_test(
    const SpinWinDoublePrizePopupHitTestInput *input);

/*
 * Runs the existing popup callback state model using hit flags derived from
 * the original rectangles and global input gates. State values such as Escape,
 * selection, mode, float gate and message occupancy remain explicit inputs.
 */
SpinWinDoublePrizePopupCallbackResult
spinwin_double_prize_popup_callback_step_from_hit_test(
    const SpinWinDoublePrizePopupHitTestInput *hit_input,
    const SpinWinDoublePrizePopupCallbackInput *state_input);

#ifdef __cplusplus
}
#endif

#endif
