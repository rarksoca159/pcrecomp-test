#include "spinwin_gfx_expand.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int32_t read_i32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

void spinwin_gfx_rgb24_destroy(SpinWinGfxRgb24Image *image)
{
    if (image == NULL) {
        return;
    }
    free(image->pixels);
    memset(image, 0, sizeof(*image));
}

SpinWinGfxResult spinwin_gfx_expand_indexed_rects(
    const SpinWinGfxResource *resource,
    uint32_t width,
    uint32_t height,
    SpinWinGfxRgb24Image *output)
{
    size_t pixel_count;
    size_t output_bytes;
    uint8_t *rgb;

    if (resource == NULL || output == NULL) {
        return SPINWIN_GFX_INVALID_ARGUMENT;
    }
    memset(output, 0, sizeof(*output));

    if (width == 0U || height == 0U ||
        width > (uint32_t)INT32_MAX || height > (uint32_t)INT32_MAX ||
        (size_t)width > SIZE_MAX / (size_t)height) {
        return SPINWIN_GFX_INVALID_CHUNK;
    }
    pixel_count = (size_t)width * (size_t)height;
    if (pixel_count > SIZE_MAX / 3U) {
        return SPINWIN_GFX_INVALID_CHUNK;
    }
    output_bytes = pixel_count * 3U;

    if (resource->image_data == NULL ||
        resource->image_size < pixel_count ||
        resource->palette_rgb == NULL ||
        resource->palette_size == 0U) {
        return SPINWIN_GFX_MISSING_DATA;
    }

    if (resource->auxiliary_rect_count != 0U &&
        resource->auxiliary_rects == NULL) {
        return SPINWIN_GFX_MISSING_DATA;
    }

    rgb = calloc(output_bytes, 1U);
    if (rgb == NULL) {
        return SPINWIN_GFX_OUT_OF_MEMORY;
    }

    for (size_t i = 0U; i < resource->auxiliary_rect_count; ++i) {
        size_t palette_entry_base;
        size_t required_palette_entries;
        const SpinWinGfxAuxiliaryRect *record = &resource->auxiliary_rects[i];
        const int32_t x = read_i32_bits(record->fields[0]);
        const int32_t y = read_i32_bits(record->fields[1]);
        const int32_t rect_width = read_i32_bits(record->fields[2]);
        const int32_t rect_height = read_i32_bits(record->fields[3]);

        /* The guest's signed JLE branches skip non-positive rectangle extents. */
        if (rect_width <= 0 || rect_height <= 0) {
            continue;
        }

        if (i > (SIZE_MAX / 256U) - 1U) {
            free(rgb);
            return SPINWIN_GFX_INVALID_CHUNK;
        }
        palette_entry_base = i * 256U;
        required_palette_entries = palette_entry_base + 256U;
        if (required_palette_entries > SIZE_MAX / 3U) {
            free(rgb);
            return SPINWIN_GFX_INVALID_CHUNK;
        }
        if (i >= resource->palette_bank_count ||
            resource->palette_size < required_palette_entries * 3U) {
            free(rgb);
            return SPINWIN_GFX_MISSING_DATA;
        }

        if (x < 0 || y < 0 ||
            (uint32_t)x > width || (uint32_t)y > height ||
            (uint32_t)rect_width > width - (uint32_t)x ||
            (uint32_t)rect_height > height - (uint32_t)y) {
            free(rgb);
            return SPINWIN_GFX_INVALID_CHUNK;
        }

        for (int32_t row = 0; row < rect_height; ++row) {
            const size_t source_row =
                ((size_t)y + (size_t)row) * (size_t)width + (size_t)x;
            const size_t destination_row = source_row * 3U;

            for (int32_t column = 0; column < rect_width; ++column) {
                const uint8_t index =
                    resource->image_data[source_row + (size_t)column];
                const size_t palette_entry = palette_entry_base + (size_t)index;
                const size_t palette_offset = palette_entry * 3U;
                const size_t destination_offset =
                    destination_row + (size_t)column * 3U;

                rgb[destination_offset] = resource->palette_rgb[palette_offset];
                rgb[destination_offset + 1U] =
                    resource->palette_rgb[palette_offset + 1U];
                rgb[destination_offset + 2U] =
                    resource->palette_rgb[palette_offset + 2U];
            }
        }
    }

    output->width = width;
    output->height = height;
    output->bits_per_pixel = 24U;
    output->bytes_per_pixel = 3U;
    output->pixel_bytes = output_bytes;
    output->pixels = rgb;
    return SPINWIN_GFX_OK;
}
