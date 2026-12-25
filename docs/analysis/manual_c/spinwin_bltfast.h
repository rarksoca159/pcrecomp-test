#ifndef SPINWIN_BLITFAST_H
#define SPINWIN_BLITFAST_H

#include "spinwin_blit_clip.h"
#include "spinwin_resource_surfaces.h"
#include "spinwin_text_draw.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DDBLTFAST_SRCCOLORKEY UINT32_C(0x00000001)
#define SPINWIN_DDBLTFAST_DESTCOLORKEY UINT32_C(0x00000002)
#define SPINWIN_DDBLTFAST_WAIT UINT32_C(0x00000010)
#define SPINWIN_DDERR_WASSTILLDRAWING UINT32_C(0x8876021C)
#define SPINWIN_DDERR_SURFACELOST UINT32_C(0x887601C2)

typedef struct SpinWinDirectDrawRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} SpinWinDirectDrawRect;

typedef uint32_t (*SpinWinBltFastCallFn)(
    void *context,
    uint32_t destination_surface,
    uint32_t destination_x,
    uint32_t destination_y,
    uint32_t source_surface,
    const SpinWinDirectDrawRect *source_rect,
    uint32_t flags);

/* Represents sub_0040DDD0: set the restore-pending flag, not Restore now. */
typedef void (*SpinWinRequestSurfaceRestoreFn)(void *context);

typedef struct SpinWinBltFastBackend {
    uint32_t destination_surface;
    SpinWinBltFastCallFn blt_fast;
    SpinWinRequestSurfaceRestoreFn request_surface_restore;
    void *context;
} SpinWinBltFastBackend;

typedef struct SpinWinBltFastOutcome {
    uint32_t hresult;
    size_t attempts;
    int restore_requested;
} SpinWinBltFastOutcome;

typedef struct SpinWinBltFastGlyphRenderer {
    const SpinWinBltFastBackend *backend;
    size_t draw_requests;
    size_t blit_attempts;
    size_t successful_blits;
    size_t failed_blits;
    size_t restore_requests;
    uint32_t last_hresult;
    int32_t last_result;
} SpinWinBltFastGlyphRenderer;

/*
 * Reconstructs the call/result portion of sub_0040E0E0 for an already-clipped
 * destination/source rectangle. The source record's COM interface token is
 * read from +0x10. The source RECT has exclusive right/bottom edges. The
 * original PE passes DDBLTFAST_SRCCOLORKEY (1), not DDBLTFAST_WAIT (0x10).
 *
 * Returns -1 when BltFast succeeds, exactly like the original x86 routine.
 * A busy result retries indefinitely. A surface-lost result requests a later
 * restore (sub_0040DDD0) and returns 0. Other errors return 0.
 *
 * Returns 0 without calling the backend for invalid arguments or rectangle
 * edges that cannot be represented by a signed 32-bit DirectDraw RECT.
 */
int32_t spinwin_execute_bltfast(
    const SpinWinBlitRect *clipped_rect,
    const SpinWinSurfaceRecord *source_record,
    const SpinWinBltFastBackend *backend,
    SpinWinBltFastOutcome *outcome);

void spinwin_bltfast_glyph_renderer_init(
    SpinWinBltFastGlyphRenderer *renderer,
    const SpinWinBltFastBackend *backend);

/*
 * Direct callback for the clipped bitmap-text visitors. Those visitors
 * already apply sub_0040E0E0's clipping geometry before this callback.
 */
void spinwin_bltfast_glyph_draw_callback(
    void *context,
    const SpinWinGlyphDrawRequest *request);

#ifdef __cplusplus
}
#endif

#endif
