#ifndef SPINWIN_DOUBLE_PRIZE_TRANSITION_RENDER_H
#define SPINWIN_DOUBLE_PRIZE_TRANSITION_RENDER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DOUBLE_PRIZE_TRANSITION_BORDER_COUNT 6U

typedef enum SpinWinDoublePrizeTransitionRenderStatus {
    SPINWIN_DOUBLE_PRIZE_TRANSITION_INVALID = 0,
    SPINWIN_DOUBLE_PRIZE_TRANSITION_NO_DRAW,
    SPINWIN_DOUBLE_PRIZE_TRANSITION_DRAW
} SpinWinDoublePrizeTransitionRenderStatus;

typedef struct SpinWinDoublePrizeTransitionRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} SpinWinDoublePrizeTransitionRect;

typedef struct SpinWinDoublePrizeTransitionBorder {
    SpinWinDoublePrizeTransitionRect rect;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint32_t packed_color;
} SpinWinDoublePrizeTransitionBorder;

typedef struct SpinWinDoublePrizeTransitionInput {
    uint8_t object_pointer_nonnull;
    uint8_t progress_pointer_nonnull;
    int32_t object_x;
    int32_t object_y;
    int32_t object_width;
    int32_t object_height;
    float progress;
    uint32_t bits_per_pixel_8eccb0;
} SpinWinDoublePrizeTransitionInput;

typedef struct SpinWinDoublePrizeTransitionResult {
    SpinWinDoublePrizeTransitionRenderStatus status;
    float normalized_progress;
    float scale;
    int32_t scaled_width;
    int32_t scaled_height;
    int32_t center_x;
    int32_t center_y;
    uint8_t outline_count;
    SpinWinDoublePrizeTransitionBorder borders[
        SPINWIN_DOUBLE_PRIZE_TRANSITION_BORDER_COUNT
    ];
} SpinWinDoublePrizeTransitionResult;

/*
 * Reconstructs sub_004035E0, the shared popup-opening/closing transition
 * outline renderer. The progress pointer is passed separately because the
 * three popup classes store it at different object offsets (+0x40 or +0x38).
 *
 * Progress >= 1.0 returns without drawing. Negative progress is advanced by
 * 1.0, then clamped to [0,1]; unordered/NaN progress follows the original x87
 * comparison path and becomes zero. Scale is
 * 0.5 * (sin(progress * pi + pi/2) + 1).
 *
 * Six calls to sub_0040DF50 are returned in their exact order. Each call
 * draws a four-edge one-pixel outline through sub_0040DE30; clipping and
 * DirectDraw surface restoration remain outside this request model.
 */
SpinWinDoublePrizeTransitionResult spinwin_double_prize_transition_render(
    const SpinWinDoublePrizeTransitionInput *input);

#ifdef __cplusplus
}
#endif

#endif
