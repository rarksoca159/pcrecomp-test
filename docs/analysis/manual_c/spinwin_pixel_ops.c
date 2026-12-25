#include "spinwin_pixel_ops.h"

#include <stddef.h>

uint32_t spinwin_pack_rgb_for_depth(uint8_t red,
                                    uint8_t green,
                                    uint8_t blue,
                                    unsigned bits_per_pixel)
{
    if (bits_per_pixel < 8U || bits_per_pixel > 32U) {
        return 0U;
    }

    switch (bits_per_pixel) {
    case 15U:
        return ((uint32_t)(red & 0xF8U) << 7U) |
               ((uint32_t)(green & 0xF8U) << 2U) |
               ((uint32_t)blue >> 3U);
    case 16U:
        return ((uint32_t)(red & 0xF8U) << 8U) |
               ((uint32_t)(green & 0xFCU) << 3U) |
               ((uint32_t)blue >> 3U);
    case 24U:
    case 32U:
        return ((uint32_t)red << 16U) |
               ((uint32_t)green << 8U) |
               (uint32_t)blue;
    default:
        return 0x80U;
    }
}

static int pixel_size_for_depth(unsigned bits_per_pixel, size_t *pixel_size)
{
    if (pixel_size == NULL) {
        return 0;
    }

    switch (bits_per_pixel) {
    case 15U:
    case 16U:
        *pixel_size = 2U;
        return 1;
    case 24U:
        *pixel_size = 3U;
        return 1;
    case 32U:
        *pixel_size = 4U;
        return 1;
    default:
        return 0;
    }
}

int spinwin_mirror_rect_horizontal(uint8_t *pixels,
                                   size_t width,
                                   size_t height,
                                   unsigned bits_per_pixel,
                                   size_t row_stride_pixels)
{
    size_t pixel_size;
    size_t row_size;

    if (!pixel_size_for_depth(bits_per_pixel, &pixel_size) ||
        width > row_stride_pixels) {
        return 0;
    }

    if (width == 0U || height == 0U) {
        return 1;
    }

    if (pixels == NULL || row_stride_pixels > SIZE_MAX / pixel_size) {
        return 0;
    }

    row_size = row_stride_pixels * pixel_size;
    if (height > 1U && row_size > SIZE_MAX / (height - 1U)) {
        return 0;
    }

    for (size_t y = 0U; y < height; ++y) {
        uint8_t *row = pixels + (y * row_size);

        for (size_t x = 0U; x < width / 2U; ++x) {
            uint8_t *left = row + (x * pixel_size);
            uint8_t *right = row + ((width - 1U - x) * pixel_size);

            for (size_t byte = 0U; byte < pixel_size; ++byte) {
                const uint8_t temporary = left[byte];
                left[byte] = right[byte];
                right[byte] = temporary;
            }
        }
    }

    return 1;
}

int spinwin_build_magenta_transparency_mask(uint8_t *mask,
                                            const uint8_t *source_pixels,
                                            size_t width,
                                            size_t height,
                                            unsigned bits_per_pixel,
                                            const uint8_t *palette_rgb,
                                            uint16_t transparent_pixel_16)
{
    size_t pixel_count;

    if (width != 0U && height > SIZE_MAX / width) {
        return 0;
    }
    pixel_count = width * height;

    if (pixel_count == 0U) {
        return 1;
    }
    if (mask == NULL || source_pixels == NULL) {
        return 0;
    }

    if (bits_per_pixel == 8U) {
        uint8_t transparent_index = 0U;

        if (palette_rgb == NULL) {
            return 0;
        }

        for (size_t index = 0U; index < 255U; ++index) {
            const uint8_t *entry = palette_rgb + (index * 3U);
            if (entry[0] == 0xFFU && entry[1] == 0x00U && entry[2] == 0xFFU) {
                transparent_index = (uint8_t)index;
            }
        }

        for (size_t i = 0U; i < pixel_count; ++i) {
            mask[i] = (source_pixels[i] == transparent_index) ? 0U : 0xFFU;
        }
        return 1;
    }

    if (bits_per_pixel == 16U) {
        if (pixel_count > SIZE_MAX / 2U) {
            return 0;
        }

        for (size_t i = 0U; i < pixel_count; ++i) {
            const size_t source_offset = i * 2U;
            const uint16_t pixel = (uint16_t)source_pixels[source_offset] |
                                   (uint16_t)((uint16_t)source_pixels[source_offset + 1U] << 8U);
            mask[i] = (pixel == transparent_pixel_16) ? 0U : 0xFFU;
        }
        return 1;
    }

    if (bits_per_pixel == 24U) {
        if (pixel_count > SIZE_MAX / 3U) {
            return 0;
        }

        for (size_t i = 0U; i < pixel_count; ++i) {
            const uint8_t *pixel = source_pixels + (i * 3U);
            const int is_magenta = pixel[0] == 0xFFU &&
                                   pixel[1] == 0x00U &&
                                   pixel[2] == 0xFFU;
            mask[i] = is_magenta ? 0U : 0xFFU;
        }
        return 1;
    }

    return 0;
}
