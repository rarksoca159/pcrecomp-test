#include "spinwin_blit_clip.h"

#include <stddef.h>
#include <stdint.h>

static int fits_i32(int64_t value)
{
    return value >= INT32_MIN && value <= INT32_MAX;
}

int spinwin_clip_blit_rect(const SpinWinClipBounds *bounds,
                           SpinWinBlitRect *rect)
{
    SpinWinBlitRect clipped;
    int64_t destination_x;
    int64_t destination_y;
    int64_t source_x;
    int64_t source_y;
    int64_t width;
    int64_t height;
    int64_t right;
    int64_t bottom;

    if (bounds == NULL || rect == NULL ||
        bounds->max_x < bounds->min_x ||
        bounds->max_y < bounds->min_y) {
        return -1;
    }

    /* The original has no unconditional positive-size check. Degenerate
       extents reach BltFast unless edge clipping empties them. */

    destination_x = rect->destination_x;
    destination_y = rect->destination_y;
    source_x = rect->source_x;
    source_y = rect->source_y;
    width = rect->width;
    height = rect->height;

    /* Left edge: advance source X by the number of clipped destination pixels. */
    if (destination_x < bounds->min_x) {
        const int64_t clipped_pixels = (int64_t)bounds->min_x - destination_x;
        width -= clipped_pixels;
        source_x += clipped_pixels;
        destination_x = bounds->min_x;
        if (width <= 0) {
            return 0;
        }
    }

    /* Right edge is inclusive in the game; BltFast's source RECT is exclusive. */
    right = destination_x + width - 1;
    if (right > bounds->max_x) {
        width = (int64_t)bounds->max_x - destination_x + 1;
        if (width <= 0) {
            return 0;
        }
    }

    /* Top edge: advance source Y by the number of clipped destination rows. */
    if (destination_y < bounds->min_y) {
        const int64_t clipped_rows = (int64_t)bounds->min_y - destination_y;
        height -= clipped_rows;
        source_y += clipped_rows;
        destination_y = bounds->min_y;
        if (height <= 0) {
            return 0;
        }
    }

    bottom = destination_y + height - 1;
    if (bottom > bounds->max_y) {
        height = (int64_t)bounds->max_y - destination_y + 1;
        if (height <= 0) {
            return 0;
        }
    }

    /* The caller will form source RECT right/bottom as origin + extent. */
    if (!fits_i32(destination_x) || !fits_i32(destination_y) ||
        !fits_i32(source_x) || !fits_i32(source_y) ||
        !fits_i32(width) || !fits_i32(height) ||
        !fits_i32(source_x + width) || !fits_i32(source_y + height)) {
        return -1;
    }

    clipped.destination_x = (int32_t)destination_x;
    clipped.destination_y = (int32_t)destination_y;
    clipped.source_x = (int32_t)source_x;
    clipped.source_y = (int32_t)source_y;
    clipped.width = (int32_t)width;
    clipped.height = (int32_t)height;

    *rect = clipped;
    return 1;
}
