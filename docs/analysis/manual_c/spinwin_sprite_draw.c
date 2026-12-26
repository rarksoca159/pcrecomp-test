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
SpinWinSpriteDrawPlan spinwin_sprite_draw_primary_surface_plan(
    const SpinWinSpriteResourceView *resource, int32_t frame_index,
    float x, float y, float scale_x, float scale_y,
    int32_t global_origin_x, int32_t global_origin_y)
{
    SpinWinSpriteDrawPlan plan = {0};
    const SpinWinSpriteFrameRecord *frame;
    int32_t input_x, input_y, scaled_width_offset, scaled_height_offset;
    plan.frame_index = frame_index;
    if (resource == NULL || frame_index < 0 ||
        frame_index >= resource->frame_count)
        return plan;
    plan.frame_index_valid = true;
    plan.primary_surface_available = resource->has_primary_surface;
    /* Host-side safety check; the PE assumes a valid table pointer. */
    if (!resource->has_primary_surface || resource->frames == NULL)
        return plan;
    frame = &resource->frames[frame_index];
    /* sub_004142EC uses x87 FISTP with round-toward-zero control. */
    if (!trunc_to_i32((long double)x, &input_x) ||
        !trunc_to_i32((long double)y, &input_y) ||
        !trunc_to_i32(((long double)frame->width - 1.0L) *
                          (long double)scale_x + 0.5L,
                      &scaled_width_offset) ||
        !trunc_to_i32(((long double)frame->height - 1.0L) *
                          (long double)scale_y + 0.5L,
                      &scaled_height_offset))
        return plan;
    /* Preserve the PE's 32-bit add/subtract wrap behavior. */
    plan.destination_x = wrap_subtract_i32(
        wrap_subtract_i32(wrap_add_i32(input_x, frame->anchor_x),
                          global_origin_x),
        scaled_width_offset);
    plan.destination_y = wrap_subtract_i32(
        wrap_subtract_i32(wrap_add_i32(input_y, frame->anchor_y),
                          global_origin_y),
        scaled_height_offset);
    plan.draw_requested = true;
    plan.rect_word_00 = frame->rect_word_00;
    plan.rect_word_04 = frame->rect_word_04;
    plan.rect_word_08 = frame->rect_word_08;
    plan.rect_word_0c = frame->rect_word_0c;
    return plan;
}
