#ifndef SPINWIN_RECT_FILL_H
#define SPINWIN_RECT_FILL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DD_OK UINT32_C(0x00000000)
#define SPINWIN_DDERR_SURFACELOST UINT32_C(0x887601C2)
#define SPINWIN_DDERR_WASSTILLDRAWING UINT32_C(0x8876021C)

typedef struct SpinWinRectFillInput {
    int32_t x, y, width, height;
    int32_t clip_left, clip_top, clip_right, clip_bottom;
    uint32_t color;
} SpinWinRectFillInput;

typedef struct SpinWinRectFillRect {
    int32_t left, top, right, bottom;
    uint32_t color;
} SpinWinRectFillRect;

typedef uint32_t (*SpinWinRectFillBltFn)(void *, const SpinWinRectFillRect *);
typedef void (*SpinWinRectFillRestorePendingFn)(void *);

typedef struct SpinWinRectFillBackend {
    SpinWinRectFillBltFn blt_color_fill;
    SpinWinRectFillRestorePendingFn mark_restore_pending;
    void *context;
} SpinWinRectFillBackend;

typedef struct SpinWinRectFillOutcome {
    SpinWinRectFillRect rect;
    uint32_t attempts;
    uint32_t last_hresult;
} SpinWinRectFillOutcome;

typedef enum SpinWinRectFillResult {
    SPINWIN_RECT_FILL_INVALID_ARGUMENT = 0,
    SPINWIN_RECT_FILL_EMPTY = 1,
    SPINWIN_RECT_FILL_DRAWN = 2,
    SPINWIN_RECT_FILL_SURFACE_LOST = 3,
    SPINWIN_RECT_FILL_FAILED = 4
} SpinWinRectFillResult;

/* Inclusive clip bounds; the backend receives an exclusive RECT. */
SpinWinRectFillResult spinwin_rect_fill(
    const SpinWinRectFillInput *input,
    const SpinWinRectFillBackend *backend,
    SpinWinRectFillOutcome *outcome);

#ifdef __cplusplus
}
#endif
#endif
