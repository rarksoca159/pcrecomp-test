#include "spinwin_mask_blit.h"

#include <string.h>

static int32_t wrap_add_i32(int32_t left, int32_t right)
{
    const uint32_t bits = (uint32_t)left + (uint32_t)right;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

static int32_t wrap_sub_i32(int32_t left, int32_t right)
{
    const uint32_t bits = (uint32_t)left - (uint32_t)right;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

static size_t bytes_per_pixel(unsigned bits_per_pixel)
{
    switch (bits_per_pixel) {
    case 15U:
    case 16U:
        return 2U;
    case 24U:
        return 3U;
    case 32U:
        return 4U;
    default:
        return 0U;
    }
}

static uint32_t pack_light_gray(unsigned bits_per_pixel)
{
    const uint32_t red = 0xF0U;
    const uint32_t green = 0xF0U;
    const uint32_t blue = 0xF0U;

    if (bits_per_pixel == 15U) {
        return ((red & 0xF8U) << 7U) |
               ((green & 0xF8U) << 2U) | (blue >> 3U);
    }
    if (bits_per_pixel == 16U) {
        return ((red & 0xF8U) << 8U) |
               ((green & 0xFCU) << 3U) | (blue >> 3U);
    }
    return SPINWIN_MASK_BLIT_COLOR_RGB;
}

SpinWinMaskBlitPlanResult spinwin_mask_blit_plan(
    const SpinWinMaskBlitRequest *request,
    SpinWinMaskBlitPlan *plan)
{
    int32_t x;
    int32_t y;
    int32_t source_x;
    int32_t source_y;
    int32_t width;
    int32_t height;
    bool adjust_source;

    if (plan == NULL) {
        return SPINWIN_MASK_BLIT_PLAN_INVALID;
    }
    memset(plan, 0, sizeof(*plan));
    if (request == NULL || request->mask_width <= 0 ||
        request->mask_height <= 0 || request->width <= 0 ||
        request->height <= 0 || request->clip_right < request->clip_left ||
        request->clip_bottom < request->clip_top) {
        return SPINWIN_MASK_BLIT_PLAN_INVALID;
    }

    x = request->destination_x;
    y = request->destination_y;
    source_x = request->source_x;
    source_y = request->source_y;
    width = request->width;
    height = request->height;
    adjust_source = request->adjust_source_when_clipped != 0;

    /* Preserve the PE's left, right, top, bottom clipping order. */
    if (x < request->clip_left) {
        const int32_t clipped = wrap_sub_i32(request->clip_left, x);
        width = wrap_sub_i32(width, clipped);
        if (width <= 0) {
            return SPINWIN_MASK_BLIT_PLAN_CLIPPED;
        }
        if (adjust_source) {
            source_x = wrap_add_i32(source_x, clipped);
        }
        x = request->clip_left;
    }

    if (wrap_sub_i32(wrap_add_i32(x, width), 1) > request->clip_right) {
        const int32_t clipped = wrap_sub_i32(
            wrap_sub_i32(wrap_add_i32(x, width), 1), request->clip_right);
        if (adjust_source) {
            source_x = wrap_add_i32(source_x, clipped);
        }
        width = wrap_add_i32(wrap_sub_i32(request->clip_right, x), 1);
        if (width <= 0) {
            return SPINWIN_MASK_BLIT_PLAN_CLIPPED;
        }
    }

    if (y < request->clip_top) {
        const int32_t clipped = wrap_sub_i32(request->clip_top, y);
        height = wrap_sub_i32(height, clipped);
        if (height <= 0) {
            return SPINWIN_MASK_BLIT_PLAN_CLIPPED;
        }
        if (adjust_source) {
            source_y = wrap_add_i32(source_y, clipped);
        }
        y = request->clip_top;
    }

    if (wrap_sub_i32(wrap_add_i32(y, height), 1) > request->clip_bottom) {
        /* Bottom clipping trims the row count but leaves source_y unchanged. */
        height = wrap_add_i32(wrap_sub_i32(request->clip_bottom, y), 1);
        if (height <= 0) {
            return SPINWIN_MASK_BLIT_PLAN_CLIPPED;
        }
    }

    /* The PE trusts the resource coordinates; the host adapter checks them. */
    if (source_x < 0 || source_y < 0 || source_x > request->mask_width ||
        source_y > request->mask_height || width > request->mask_width - source_x ||
        height > request->mask_height - source_y) {
        return SPINWIN_MASK_BLIT_PLAN_INVALID;
    }

    plan->destination_x = x;
    plan->destination_y = y;
    plan->source_x = source_x;
    plan->source_y = source_y;
    plan->width = width;
    plan->height = height;
    plan->mask_width = request->mask_width;
    plan->mask_height = request->mask_height;
    plan->reverse_source_columns = adjust_source && request->secondary_surface_available;
    return SPINWIN_MASK_BLIT_PLAN_READY;
}

SpinWinMaskBlitRenderResult spinwin_mask_blit_render(
    const SpinWinMaskBlitPlan *plan,
    const uint8_t *transparency_mask,
    size_t mask_size,
    uint8_t *destination,
    size_t destination_size,
    size_t destination_pitch_bytes,
    unsigned destination_bits_per_pixel,
    size_t *painted_pixels)
{
    size_t pixel_size;
    size_t mask_required;
    size_t destination_row_bytes;
    size_t destination_required;
    size_t count = 0U;
    uint32_t colour;

    if (painted_pixels != NULL) {
        *painted_pixels = 0U;
    }
    if (plan == NULL || transparency_mask == NULL || destination == NULL ||
        plan->width <= 0 || plan->height <= 0 || plan->mask_width <= 0 ||
        plan->mask_height <= 0 || plan->source_x < 0 || plan->source_y < 0 ||
        plan->source_x > plan->mask_width || plan->source_y > plan->mask_height ||
        plan->width > plan->mask_width - plan->source_x ||
        plan->height > plan->mask_height - plan->source_y) {
        return SPINWIN_MASK_BLIT_RENDER_INVALID_ARGUMENT;
    }

    pixel_size = bytes_per_pixel(destination_bits_per_pixel);
    if (pixel_size == 0U) {
        return SPINWIN_MASK_BLIT_RENDER_UNSUPPORTED_DEPTH;
    }

    if ((size_t)plan->mask_width > SIZE_MAX / (size_t)plan->mask_height) {
        return SPINWIN_MASK_BLIT_RENDER_INVALID_ARGUMENT;
    }
    mask_required = (size_t)plan->mask_width * (size_t)plan->mask_height;
    if (mask_required > mask_size) {
        return SPINWIN_MASK_BLIT_RENDER_BUFFER_TOO_SMALL;
    }

    if ((size_t)plan->width > SIZE_MAX / pixel_size) {
        return SPINWIN_MASK_BLIT_RENDER_INVALID_ARGUMENT;
    }
    destination_row_bytes = (size_t)plan->width * pixel_size;
    if (destination_pitch_bytes < destination_row_bytes ||
        (size_t)(plan->height - 1) >
            (SIZE_MAX - destination_row_bytes) / destination_pitch_bytes) {
        return SPINWIN_MASK_BLIT_RENDER_INVALID_ARGUMENT;
    }
    destination_required = (size_t)(plan->height - 1) * destination_pitch_bytes +
                          destination_row_bytes;
    if (destination_required > destination_size) {
        return SPINWIN_MASK_BLIT_RENDER_BUFFER_TOO_SMALL;
    }

    colour = pack_light_gray(destination_bits_per_pixel);
    for (int32_t row = 0; row < plan->height; ++row) {
        const size_t source_row_offset =
            (size_t)(plan->source_y + row) * (size_t)plan->mask_width +
            (size_t)plan->source_x;
        const uint8_t *source_row = transparency_mask + source_row_offset;
        uint8_t *destination_row = destination + (size_t)row * destination_pitch_bytes;

        for (int32_t column = 0; column < plan->width; ++column) {
            const int32_t source_column = plan->reverse_source_columns
                ? plan->width - 1 - column : column;
            if (source_row[source_column] != 0U) {
                uint8_t *pixel = destination_row + (size_t)column * pixel_size;
                pixel[0] = (uint8_t)colour;
                pixel[1] = (uint8_t)(colour >> 8U);
                if (pixel_size >= 3U) {
                    pixel[2] = (uint8_t)(colour >> 16U);
                }
                if (pixel_size == 4U) {
                    pixel[3] = (uint8_t)(colour >> 24U);
                }
                ++count;
            }
        }
    }

    if (painted_pixels != NULL) {
        *painted_pixels = count;
    }
    return SPINWIN_MASK_BLIT_RENDER_OK;
}
