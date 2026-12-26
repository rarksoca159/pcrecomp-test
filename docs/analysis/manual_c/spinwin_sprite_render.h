#ifndef SPINWIN_SPRITE_RENDER_H
#define SPINWIN_SPRITE_RENDER_H

#include "spinwin_bltfast.h"
#include "spinwin_extended_blit.h"
#include "spinwin_sprite_draw.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_SPRITE_RENDER_MAX_PIECES SPINWIN_EXTENDED_BLIT_MAX_PIECES

typedef struct SpinWinSpriteRenderRequest {
    const SpinWinSpriteResourceView *resource;
    int32_t frame_index;
    float x;
    float y;
    float scale_x;
    float scale_y;
    bool request_secondary_surface;
    uint32_t blit_flags;
    int32_t global_origin_x;
    int32_t global_origin_y;
    int32_t wrap_width;
    int32_t wrap_height;
    SpinWinClipBounds clip_bounds;
    const SpinWinSurfaceRecord *primary_surface_record;
    const SpinWinSurfaceRecord *secondary_surface_record;
    const SpinWinBltFastBackend *backend;
} SpinWinSpriteRenderRequest;

typedef struct SpinWinSpritePieceOutcome {
    SpinWinBlitPiece requested_piece;
    SpinWinDirectBlitOutcome direct_blit;
    int32_t direct_blit_return;
} SpinWinSpritePieceOutcome;

typedef struct SpinWinSpriteRenderResult {
    SpinWinSpriteDrawPlan draw_plan;
    bool surface_record_available;
    bool extended_plan_valid;
    SpinWinExtendedBlitPlan extended_plan;
    size_t piece_count;
    size_t visible_piece_count;
    size_t successful_piece_count;
    size_t failed_piece_count;
    size_t restore_request_count;
    SpinWinSpritePieceOutcome pieces[SPINWIN_SPRITE_RENDER_MAX_PIECES];
} SpinWinSpriteRenderResult;

/*
 * Reconstructs the complete sprite call chain:
 *
 *   sub_00413120
 *      -> sub_0040E0E0 when blit_flags == 0
 *      -> sub_0040E5E0 when blit_flags != 0
 *             -> sub_0040E0E0 once per wrap piece
 *
 * Each lower-level sub_0040E0E0 call is composed from inclusive viewport
 * clipping and the BltFast adapter. The surface-record pointers represent
 * the selected resource fields +0x1C and +0x34. The resource view's
 * has_*_surface flags must match the actual pointer availability.
 *
 * This is an analysis-side host adapter. It does not read guest globals,
 * dereference guest PE memory, or change the Android runtime.
 */
SpinWinSpriteRenderResult spinwin_sprite_render(
    const SpinWinSpriteRenderRequest *request);

#ifdef __cplusplus
}
#endif

#endif
