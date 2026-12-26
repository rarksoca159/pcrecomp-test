#ifndef SPINWIN_RECT_BORDER_H
#define SPINWIN_RECT_BORDER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SpinWinRectBorderInput {
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    uint32_t color;
} SpinWinRectBorderInput;

typedef struct SpinWinRectBorderFill {
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    uint32_t color;
} SpinWinRectBorderFill;

typedef void (*SpinWinRectBorderFillFn)(
    void *context, const SpinWinRectBorderFill *fill);

typedef struct SpinWinRectBorderBackend {
    SpinWinRectBorderFillFn fill;
    void *context;
} SpinWinRectBorderBackend;

/* Draws top, left, bottom, then right as four one-pixel rectangles.
 * The original routine ignores all four fill results and returns -1. */
uint32_t spinwin_rect_border_draw(
    const SpinWinRectBorderInput *input,
    const SpinWinRectBorderBackend *backend);

#ifdef __cplusplus
}
#endif
#endif
