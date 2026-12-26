#include "spinwin_sprite_draw.h"
#include <math.h>
#include <string.h>
_Static_assert(sizeof(SpinWinSpriteFrameRecord) == SPINWIN_SPRITE_FRAME_STRIDE,
               "sprite frame record must match the PE's 0x28-byte stride");
static bool trunc_to_i32(long double value, int32_t *result)
{
    const long double truncated = truncl(value);
    if (!isfinite(value) || truncated < (long double)INT32_MIN ||
        truncated > (long double)INT32_MAX)
        return false;
    *result = (int32_t)truncated;
    return true;
}
static int32_t wrap_add_i32(int32_t a, int32_t b)
{
    const uint32_t bits = (uint32_t)a + (uint32_t)b;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}
static int32_t wrap_subtract_i32(int32_t a, int32_t b)
{
    const uint32_t bits = (uint32_t)a - (uint32_t)b;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}
static bool scaled_offset(int32_t dimension, long double scale,
                          int32_t *result)
{
    const int32_t dimension_minus_one = wrap_subtract_i32(dimension, 1);
    return trunc_to_i32((long double)dimension_minus_one * scale + 0.5L,
                        result);
}
SpinWinSpriteDrawPlan spinwin_sprite_draw_plan(
    const SpinWinSpriteResourceView *resource, int32_t frame_index,
    float x, float y, float scale_x, float scale_y,
    bool request_secondary_surface, uint32_t blit_flags,
    int32_t global_origin_x, int32_t global_origin_y)
{
    SpinWinSpriteDrawPlan plan = {0};
    const SpinWinSpriteFrameRecord *frame;
    bool use_secondary;
    int32_t input_x, input_y, scaled_width_offset, scaled_height_offset;
    plan.frame_index = frame_index;
    plan.blit_flags = blit_flags;
    plan.uses_extended_blit_helper = blit_flags != 0;
    if (resource == NULL || frame_index < 0 ||
        frame_index >= resource->frame_count)
        return plan;
    plan.frame_index_valid = true;
    plan.primary_surface_available = resource->has_primary_surface;
    plan.secondary_surface_available = resource->has_secondary_surface;
    /* The PE selects +0x34 only when argument 7 is nonzero and it exists. */
    use_secondary = request_secondary_surface && resource->has_secondary_surface;
    if (use_secondary) {
        plan.selected_surface = SPINWIN_SPRITE_SURFACE_SECONDARY;
    } else if (resource->has_primary_surface) {
        plan.selected_surface = SPINWIN_SPRITE_SURFACE_PRIMARY;
    } else {
        return plan;
    }
    /* Host-side safety check; the PE assumes a valid frame table pointer. */
    if (resource->frames == NULL)
        return plan;
    frame = &resource->frames[frame_index];
    /* sub_004142EC uses x87 FISTP with round-toward-zero control. */
    if (!trunc_to_i32((long double)x, &input_x) ||
        !trunc_to_i32((long double)y, &input_y))
        return plan;

    if (use_secondary) {
        /* 0x00413161: horizontal scale is complemented; frame +0x08
           shifts the origin, while frame +0x18 supplies the width. */
        if (!scaled_offset(frame->width, 1.0L - (long double)scale_x,
                           &scaled_width_offset) ||
            !scaled_offset(frame->height, (long double)scale_y,
                           &scaled_height_offset))
            return plan;
        plan.destination_x = wrap_add_i32(
            wrap_subtract_i32(
                wrap_subtract_i32(
                    wrap_subtract_i32(
                        wrap_subtract_i32(input_x, scaled_width_offset),
                        frame->anchor_x),
                    frame->rect_word_08),
                global_origin_x),
            frame->width);
        plan.destination_y = wrap_add_i32(
            wrap_subtract_i32(
                wrap_subtract_i32(frame->anchor_y, scaled_height_offset),
                global_origin_y),
            input_y);
    } else {
        if (!scaled_offset(frame->width, (long double)scale_x,
                           &scaled_width_offset) ||
            !scaled_offset(frame->height, (long double)scale_y,
                           &scaled_height_offset))
            return plan;
        plan.destination_x = wrap_subtract_i32(
            wrap_subtract_i32(wrap_add_i32(input_x, frame->anchor_x),
                              global_origin_x),
            scaled_width_offset);
        plan.destination_y = wrap_subtract_i32(
            wrap_subtract_i32(wrap_add_i32(input_y, frame->anchor_y),
                              global_origin_y),
            scaled_height_offset);
    }
    plan.draw_requested = true;
    plan.rect_word_00 = frame->rect_word_00;
    plan.rect_word_04 = frame->rect_word_04;
    plan.rect_word_08 = frame->rect_word_08;
    plan.rect_word_0c = frame->rect_word_0c;
    return plan;
}
SpinWinSpriteDrawPlan spinwin_sprite_draw_primary_surface_plan(
    const SpinWinSpriteResourceView *resource, int32_t frame_index,
    float x, float y, float scale_x, float scale_y,
    int32_t global_origin_x, int32_t global_origin_y)
{
    return spinwin_sprite_draw_plan(resource, frame_index, x, y,
                                    scale_x, scale_y, false, 0,
                                    global_origin_x, global_origin_y);
}
