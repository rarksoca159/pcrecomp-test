#ifndef SPINWIN_TEXT_PIPELINE_H
#define SPINWIN_TEXT_PIPELINE_H

#include "spinwin_blit_clip.h"
#include "spinwin_text_draw.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Composes glyph layout with sub_0040E0E0's source-preserving clip behavior.
 * Only visible glyph requests are passed to the renderer callback.
 *
 * Return value is the number of visible glyph draw requests emitted.
 * The callback still owns the actual DirectDraw BltFast call.
 */
size_t spinwin_visit_clipped_bitmap_glyph_draws(
    const char *text,
    const void *surface_record,
    const uint8_t *glyph_records,
    uint32_t glyph_count,
    int32_t character_base,
    float start_x,
    float start_y,
    int32_t letter_spacing,
    const SpinWinClipBounds *clip_bounds,
    SpinWinGlyphDrawCallback callback,
    void *context);

/* Same composition, using the centered-text placement from sub_004122A0. */
size_t spinwin_visit_clipped_centered_bitmap_glyph_draws(
    const char *text,
    const void *surface_record,
    const uint8_t *glyph_records,
    uint32_t glyph_count,
    int32_t character_base,
    float center_x,
    float y,
    int32_t letter_spacing,
    const SpinWinClipBounds *clip_bounds,
    SpinWinGlyphDrawCallback callback,
    void *context);

#ifdef __cplusplus
}
#endif

#endif
