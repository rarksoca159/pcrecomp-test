#include "spinwin_rect_fill.h"

#include <limits.h>
#include <string.h>

static void clear_outcome(SpinWinRectFillOutcome *outcome)
{
    if (outcome != NULL) memset(outcome, 0, sizeof(*outcome));
}

static int fits_int32(int64_t value)
{
    return value >= INT32_MIN && value <= INT32_MAX;
}

SpinWinRectFillResult spinwin_rect_fill(
    const SpinWinRectFillInput *input,
    const SpinWinRectFillBackend *backend,
    SpinWinRectFillOutcome *outcome)
{
    int64_t x, y, width, height;
    int64_t right, bottom;
    SpinWinRectFillRect rect;
    uint32_t hresult;

    clear_outcome(outcome);
    if (input == NULL || backend == NULL ||
        backend->blt_color_fill == NULL ||
        backend->mark_restore_pending == NULL) {
        return SPINWIN_RECT_FILL_INVALID_ARGUMENT;
    }

    x = input->x;
    y = input->y;
    width = input->width;
    height = input->height;

    if (x < input->clip_left) {
        width += x - input->clip_left;
        x = input->clip_left;
        if (width <= 0) return SPINWIN_RECT_FILL_EMPTY;
    }

    right = x + width - 1;
    if (right > input->clip_right) {
        width = (int64_t)input->clip_right - x + 1;
        if (width <= 0) return SPINWIN_RECT_FILL_EMPTY;
    }

    if (y < input->clip_top) {
        height += y - input->clip_top;
        y = input->clip_top;
        if (height <= 0) return SPINWIN_RECT_FILL_EMPTY;
    }

    bottom = y + height - 1;
    if (bottom > input->clip_bottom) {
        height = (int64_t)input->clip_bottom - y + 1;
        if (height <= 0) return SPINWIN_RECT_FILL_EMPTY;
    }

    right = x + width;
    bottom = y + height;
    if (!fits_int32(x) || !fits_int32(y) ||
        !fits_int32(right) || !fits_int32(bottom)) {
        return SPINWIN_RECT_FILL_INVALID_ARGUMENT;
    }

    rect.left = (int32_t)x;
    rect.top = (int32_t)y;
    rect.right = (int32_t)right;
    rect.bottom = (int32_t)bottom;
    rect.color = input->color;
    if (outcome != NULL) outcome->rect = rect;

    do {
        hresult = backend->blt_color_fill(backend->context, &rect);
        if (outcome != NULL) {
            ++outcome->attempts;
            outcome->last_hresult = hresult;
        }
    } while (hresult == SPINWIN_DDERR_WASSTILLDRAWING);

    if (hresult == SPINWIN_DD_OK) return SPINWIN_RECT_FILL_DRAWN;
    if (hresult == SPINWIN_DDERR_SURFACELOST) {
        backend->mark_restore_pending(backend->context);
        return SPINWIN_RECT_FILL_SURFACE_LOST;
    }
    return SPINWIN_RECT_FILL_FAILED;
}
