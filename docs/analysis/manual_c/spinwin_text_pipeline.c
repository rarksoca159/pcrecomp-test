#include "spinwin_text_pipeline.h"

#include <stdint.h>
#include <string.h>

typedef struct SpinWinClippedDrawContext {
    const SpinWinClipBounds *bounds;
    SpinWinGlyphDrawCallback callback;
    void *callback_context;
    size_t emitted;
} SpinWinClippedDrawContext;

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void forward_if_visible(void *context,
                               const SpinWinGlyphDrawRequest *request)
{
    SpinWinClippedDrawContext *draw_context = context;
    SpinWinBlitRect rect;
    SpinWinGlyphDrawRequest clipped_request;

    rect.destination_x = signed_from_u32_bits(request->destination_x);
    rect.destination_y = signed_from_u32_bits(request->destination_y);
    rect.source_x = signed_from_u32_bits(request->source_x);
    rect.source_y = signed_from_u32_bits(request->source_y);
    rect.width = signed_from_u32_bits(request->source_width);
    rect.height = signed_from_u32_bits(request->source_height);

    if (spinwin_clip_blit_rect(draw_context->bounds, &rect) != 1) {
        return;
    }

    clipped_request = *request;
    clipped_request.destination_x = (uint32_t)rect.destination_x;
    clipped_request.destination_y = (uint32_t)rect.destination_y;
    clipped_request.source_x = (uint32_t)rect.source_x;
    clipped_request.source_y = (uint32_t)rect.source_y;
    clipped_request.source_width = (uint32_t)rect.width;
    clipped_request.source_height = (uint32_t)rect.height;

    draw_context->callback(draw_context->callback_context, &clipped_request);
    ++draw_context->emitted;
}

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
    void *context)
{
    SpinWinClippedDrawContext draw_context;

    if (clip_bounds == NULL || callback == NULL) {
        return 0U;
    }

    draw_context.bounds = clip_bounds;
    draw_context.callback = callback;
    draw_context.callback_context = context;
    draw_context.emitted = 0U;

    (void)spinwin_visit_bitmap_glyph_draws(
        text, surface_record, glyph_records, glyph_count, character_base,
        start_x, start_y, letter_spacing, forward_if_visible, &draw_context);

    return draw_context.emitted;
}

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
    void *context)
{
    SpinWinClippedDrawContext draw_context;

    if (clip_bounds == NULL || callback == NULL) {
        return 0U;
    }

    draw_context.bounds = clip_bounds;
    draw_context.callback = callback;
    draw_context.callback_context = context;
    draw_context.emitted = 0U;

    (void)spinwin_visit_centered_bitmap_glyph_draws(
        text, surface_record, glyph_records, glyph_count, character_base,
        center_x, y, letter_spacing, forward_if_visible, &draw_context);

    return draw_context.emitted;
}
