#ifndef SPINWIN_DOUBLE_PRIZE_FRAME_CALLBACK_H
#define SPINWIN_DOUBLE_PRIZE_FRAME_CALLBACK_H

#include "spinwin_double_prize_animation.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinDoublePrizeFrameCallbackKind {
    SPINWIN_DOUBLE_PRIZE_CALLBACK_INVALID_ARGUMENT = 0,
    SPINWIN_DOUBLE_PRIZE_CALLBACK_EVENT_IGNORED,
    SPINWIN_DOUBLE_PRIZE_CALLBACK_OBJECT_FIELD_CLEARED,
    SPINWIN_DOUBLE_PRIZE_CALLBACK_UPDATE_TICK,
    SPINWIN_DOUBLE_PRIZE_CALLBACK_RENDER_PATH_UNMODELED
} SpinWinDoublePrizeFrameCallbackKind;

typedef struct SpinWinDoublePrizeFrameCallbackState {
    SpinWinDoublePrizeAnimationState animation;
    float progress_8ea758;
} SpinWinDoublePrizeFrameCallbackState;

typedef struct SpinWinDoublePrizeFrameCallbackResult {
    SpinWinDoublePrizeFrameCallbackKind kind;
    SpinWinDoublePrizeAnimationResult animation_result;
    uint32_t measured_text_width;
    uint32_t wrap_limit_bits;
    float wrap_limit;
    uint32_t measurement_string_address;
    uint32_t measurement_font_address;
    uint32_t measurement_glyph_base;
    uint32_t measurement_extra_argument;
    uint8_t requested_text_measurement;
    uint8_t wrapped_progress;
} SpinWinDoublePrizeFrameCallbackResult;

/*
 * Extracts event 0 and event 1 from sub_004045C0.
 *
 * Event 0 clears the first callback argument's DWORD at offset +4.
 * Event 1 calls sub_004043A0 first, then sub_00402810. The two helper
 * results are explicit inputs so the module does not depend on the guest
 * object system. text_context_8eadd0 is tested only for nonzero, exactly as
 * the original helper does. measured_text_width is the return value of
 * sub_004121B0 for the live text buffer and font context.
 *
 * Event 2 is the callback's rendering branch; it is identified but not
 * reproduced by this state-only module. Other event codes are no-ops.
 */
SpinWinDoublePrizeFrameCallbackResult
spinwin_double_prize_frame_callback_step(
    SpinWinDoublePrizeFrameCallbackState *state,
    uint32_t event_code,
    uint32_t *object_field_4,
    uint32_t context_helper_result,
    uint32_t counting_helper_result,
    uint32_t text_context_8eadd0,
    uint32_t measured_text_width);

#ifdef __cplusplus
}
#endif

#endif
