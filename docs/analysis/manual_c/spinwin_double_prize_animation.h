#ifndef SPINWIN_DOUBLE_PRIZE_ANIMATION_H
#define SPINWIN_DOUBLE_PRIZE_ANIMATION_H

#include "spinwin_double_prize_timer.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DOUBLE_PRIZE_MAX_OBJECT_HELPERS 2U

typedef enum SpinWinDoublePrizeAnimationText {
    SPINWIN_DOUBLE_PRIZE_TEXT_NONE = 0,
    SPINWIN_DOUBLE_PRIZE_TEXT_SPIN,
    SPINWIN_DOUBLE_PRIZE_TEXT_COUNTING,
    SPINWIN_DOUBLE_PRIZE_TEXT_NO_CREDITS
} SpinWinDoublePrizeAnimationText;

typedef struct SpinWinDoublePrizeAnimationState {
    SpinWinDoublePrizeTimerState timer;
    uint32_t current_credits_8eac4c;
    int32_t frame_counter_8eaf54;
    int32_t completion_delay_8eae80;
    uint32_t refresh_guard_8ea74c;
    uint32_t result_handle_8ead24;
} SpinWinDoublePrizeAnimationState;

typedef struct SpinWinDoublePrizeAnimationResult {
    SpinWinDoublePrizeTimerResult timer_result;
    SpinWinDoublePrizeAnimationText text;
    uint32_t text_address;
    uint32_t object_helper_globals[SPINWIN_DOUBLE_PRIZE_MAX_OBJECT_HELPERS];
    uint8_t object_helper_count;
    uint8_t stored_result_handle;
    uint8_t called_result_handle_helper;
    uint32_t result_handle_argument;
    uint8_t started_multiplier_countdown;
    uint8_t context_helper_calls;
    uint8_t credits_paid;
} SpinWinDoublePrizeAnimationResult;

/*
 * Reconstructs the initialization writes made by sub_00404370.
 * Fields not written by the original initializer (the multiplier flag,
 * pending credits, current credits, and result handle) are preserved.
 */
void spinwin_double_prize_animation_init(
    SpinWinDoublePrizeAnimationState *state,
    int32_t initial_delay);

/*
 * Reconstructs the state machine in sub_004043A0, including its leading
 * multiplier timer (via spinwin_double_prize_timer_step) and the later
 * payout/message branches.
 *
 * context_helper_result is the return value of sub_0040B690 when called
 * with ECX = global pointer 0x00917F84. A nonzero value permits a second
 * one-credit payout in each of the three payout passes, while pending
 * credits remain positive.
 *
 * counting_helper_result is the return value of sub_00401010 when called
 * with the object pointer from global 0x008EA5C4 at frame 560. The result
 * is stored in state->result_handle_8ead24.
 *
 * Original object-helper calls are returned as their source-global
 * addresses. Text is returned as a PE string address. No UI helpers,
 * renderers, or audio functions are invoked by this module.
 */
SpinWinDoublePrizeAnimationResult spinwin_double_prize_animation_step(
    SpinWinDoublePrizeAnimationState *state,
    uint32_t context_helper_result,
    uint32_t counting_helper_result);

#ifdef __cplusplus
}
#endif

#endif
