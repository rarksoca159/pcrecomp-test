#ifndef SPINWIN_BLIT_CLIP_H
#define SPINWIN_BLIT_CLIP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SpinWinClipBounds {
    /* The original game stores inclusive clipping edges. */
    int32_t min_x;
    int32_t max_x;
    int32_t min_y;
    int32_t max_y;
} SpinWinClipBounds;

typedef struct SpinWinBlitRect {
    int32_t destination_x;
    int32_t destination_y;
    int32_t source_x;
    int32_t source_y;
    int32_t width;
    int32_t height;
} SpinWinBlitRect;

/*
 * Reconstructs the rectangle-intersection portion of sub_0040E0E0.
 *
 * The input rectangle is copied and adjusted in place only if it intersects
 * the inclusive destination bounds. Left/top clipping moves the source
 * origin by the same number of pixels; right/bottom clipping reduces extent.
 *
 * Returns 1 and updates rect when visible, 0 when wholly clipped, and -1 for
 * invalid arguments or values that cannot be represented by the 32-bit
 * DirectDraw RECT coordinates. On 0 or -1, rect is left unchanged.
 *
 * This helper does not call BltFast, retry busy surfaces, or restore a lost
 * DirectDraw surface.
 */
int spinwin_clip_blit_rect(const SpinWinClipBounds *bounds,
                           SpinWinBlitRect *rect);

#ifdef __cplusplus
}
#endif

#endif
