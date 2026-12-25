#include "spinwin_surface_convert.h"

#include "spinwin_copy_rows.h"
#include "spinwin_error_diffusion.h"

#include <stddef.h>
#include <stdint.h>

static int supported_depth(unsigned bits_per_pixel)
{
    return bits_per_pixel == 8U || bits_per_pixel == 15U ||
           bits_per_pixel == 16U || bits_per_pixel == 24U ||
           bits_per_pixel == 32U;
}

static size_t bytes_per_pixel(unsigned bits_per_pixel)
{
    return ((size_t)bits_per_pixel + 7U) / 8U;
}

static int validate_plane(size_t pitch_pixels,
                          size_t width,
                          size_t height,
                          size_t pixel_bytes,
                          size_t *pitch_bytes)
{
    size_t row_bytes;

    if (pitch_bytes == NULL || width > pitch_pixels ||
        pitch_pixels > SIZE_MAX / pixel_bytes ||
        width > SIZE_MAX / pixel_bytes) {
        return 0;
    }

    *pitch_bytes = pitch_pixels * pixel_bytes;
    row_bytes = width * pixel_bytes;
    if (height > 1U &&
        *pitch_bytes > (SIZE_MAX - row_bytes) / (height - 1U)) {
        return 0;
    }

    return 1;
}

static uint16_t load_u16_le(const uint8_t *source)
{
    return (uint16_t)((uint16_t)source[0] |
                      (uint16_t)((uint16_t)source[1] << 8U));
}

static void store_u16_le(uint8_t *destination, uint16_t value)
{
    destination[0] = (uint8_t)(value & 0xFFU);
    destination[1] = (uint8_t)(value >> 8U);
}

static uint16_t pack_rgb555(uint8_t red, uint8_t green, uint8_t blue)
{
    return (uint16_t)(((uint16_t)(red & 0xF8U) << 7U) |
                      ((uint16_t)(green & 0xF8U) << 2U) |
                      ((uint16_t)blue >> 3U));
}

static uint16_t pack_rgb565(uint8_t red, uint8_t green, uint8_t blue)
{
    return (uint16_t)(((uint16_t)(red & 0xF8U) << 8U) |
                      ((uint16_t)(green & 0xFCU) << 3U) |
                      ((uint16_t)blue >> 3U));
}

static void store_bgr24_or_bgrx32(uint8_t *destination,
                                  uint8_t red,
                                  uint8_t green,
                                  uint8_t blue,
                                  unsigned destination_bits_per_pixel)
{
    destination[0] = blue;
    destination[1] = green;
    destination[2] = red;
    if (destination_bits_per_pixel == 32U) {
        destination[3] = 0U;
    }
}

static int supported_conversion(unsigned source_bits_per_pixel,
                                 unsigned destination_bits_per_pixel)
{
    if (source_bits_per_pixel == 8U) {
        return destination_bits_per_pixel == 15U ||
               destination_bits_per_pixel == 16U ||
               destination_bits_per_pixel == 24U ||
               destination_bits_per_pixel == 32U;
    }
    if (source_bits_per_pixel == 15U) {
        return destination_bits_per_pixel == 16U ||
               destination_bits_per_pixel == 24U ||
               destination_bits_per_pixel == 32U;
    }
    if (source_bits_per_pixel == 16U) {
        return destination_bits_per_pixel == 15U ||
               destination_bits_per_pixel == 24U ||
               destination_bits_per_pixel == 32U;
    }
    if (source_bits_per_pixel == 24U) {
        return destination_bits_per_pixel == 15U ||
               destination_bits_per_pixel == 16U ||
               destination_bits_per_pixel == 32U;
    }
    if (source_bits_per_pixel == 32U) {
        return destination_bits_per_pixel == 24U;
    }
    return 0;
}

SpinWinSurfaceConvertResult spinwin_convert_surface_pixels(
    uint8_t *destination,
    unsigned destination_bits_per_pixel,
    size_t destination_pitch_pixels,
    const uint8_t *source,
    unsigned source_bits_per_pixel,
    size_t source_pitch_pixels,
    size_t width,
    size_t height,
    const uint8_t *palette_rgb,
    unsigned conversion_option)
{
    size_t destination_pixel_bytes;
    size_t source_pixel_bytes;
    size_t destination_pitch_bytes;
    size_t source_pitch_bytes;

    if (!supported_depth(destination_bits_per_pixel) ||
        !supported_depth(source_bits_per_pixel)) {
        return SPINWIN_SURFACE_CONVERT_UNSUPPORTED_FORMAT;
    }

    if (width == 0U || height == 0U) {
        return SPINWIN_SURFACE_CONVERT_OK;
    }

    if (destination == NULL || source == NULL) {
        return SPINWIN_SURFACE_CONVERT_INVALID_ARGUMENT;
    }

    destination_pixel_bytes = bytes_per_pixel(destination_bits_per_pixel);
    source_pixel_bytes = bytes_per_pixel(source_bits_per_pixel);
    if (!validate_plane(destination_pitch_pixels, width, height,
                        destination_pixel_bytes, &destination_pitch_bytes) ||
        !validate_plane(source_pitch_pixels, width, height,
                        source_pixel_bytes, &source_pitch_bytes)) {
        return SPINWIN_SURFACE_CONVERT_INVALID_ARGUMENT;
    }

    if (source_bits_per_pixel == destination_bits_per_pixel) {
        if (!spinwin_copy_rows_same_format(destination,
                                           destination_pitch_pixels,
                                           source,
                                           source_pitch_pixels,
                                           width,
                                           height,
                                           source_bits_per_pixel)) {
            return SPINWIN_SURFACE_CONVERT_INVALID_ARGUMENT;
        }
        return SPINWIN_SURFACE_CONVERT_OK;
    }

    if (conversion_option != 0U && source_bits_per_pixel == 24U &&
        (destination_bits_per_pixel == 15U ||
         destination_bits_per_pixel == 16U)) {
        return spinwin_error_diffuse_rgb24_to_15_or_16(
                   destination, destination_pitch_pixels, source,
                   source_pitch_pixels, width, height,
                   destination_bits_per_pixel)
                   ? SPINWIN_SURFACE_CONVERT_OK
                   : SPINWIN_SURFACE_CONVERT_PROCESSING_FAILED;
    }

    if (!supported_conversion(source_bits_per_pixel,
                              destination_bits_per_pixel)) {
        return SPINWIN_SURFACE_CONVERT_UNSUPPORTED_FORMAT;
    }
    if (source_bits_per_pixel == 8U && palette_rgb == NULL) {
        return SPINWIN_SURFACE_CONVERT_INVALID_ARGUMENT;
    }

    for (size_t y = 0U; y < height; ++y) {
        uint8_t *destination_row = destination + y * destination_pitch_bytes;
        const uint8_t *source_row = source + y * source_pitch_bytes;

        for (size_t x = 0U; x < width; ++x) {
            uint8_t *out = destination_row + x * destination_pixel_bytes;
            const uint8_t *in = source_row + x * source_pixel_bytes;

            if (source_bits_per_pixel == 8U) {
                const uint8_t *rgb = palette_rgb + (size_t)in[0] * 3U;
                if (destination_bits_per_pixel == 15U) {
                    store_u16_le(out, pack_rgb555(rgb[0], rgb[1], rgb[2]));
                } else if (destination_bits_per_pixel == 16U) {
                    store_u16_le(out, pack_rgb565(rgb[0], rgb[1], rgb[2]));
                } else {
                    store_bgr24_or_bgrx32(out, rgb[0], rgb[1], rgb[2],
                                         destination_bits_per_pixel);
                }
            } else if (source_bits_per_pixel == 15U) {
                const uint16_t pixel = load_u16_le(in);
                if (destination_bits_per_pixel == 16U) {
                    const uint16_t converted = (uint16_t)(
                        ((uint32_t)(pixel & 0x7FE0U) << 1U) |
                        (uint32_t)(pixel & 0x001FU));
                    store_u16_le(out, converted);
                } else {
                    const uint8_t blue = (uint8_t)((pixel & 0x001FU) << 3U);
                    const uint8_t green = (uint8_t)((pixel >> 2U) & 0xF8U);
                    const uint8_t red = (uint8_t)((pixel >> 7U) & 0xF8U);
                    store_bgr24_or_bgrx32(out, red, green, blue,
                                         destination_bits_per_pixel);
                }
            } else if (source_bits_per_pixel == 16U) {
                const uint16_t pixel = load_u16_le(in);
                if (destination_bits_per_pixel == 15U) {
                    const uint16_t converted = (uint16_t)(
                        ((uint32_t)(pixel >> 1U) & 0x7FE0U) |
                        (uint32_t)(pixel & 0x001FU));
                    store_u16_le(out, converted);
                } else {
                    const uint8_t blue = (uint8_t)((pixel & 0x001FU) << 3U);
                    const uint8_t green = (uint8_t)((pixel >> 3U) & 0xFCU);
                    const uint8_t red = (uint8_t)((pixel >> 8U) & 0xF8U);
                    store_bgr24_or_bgrx32(out, red, green, blue,
                                         destination_bits_per_pixel);
                }
            } else if (source_bits_per_pixel == 24U) {
                const uint8_t red = in[0];
                const uint8_t green = in[1];
                const uint8_t blue = in[2];
                if (destination_bits_per_pixel == 15U) {
                    store_u16_le(out, pack_rgb555(red, green, blue));
                } else if (destination_bits_per_pixel == 16U) {
                    store_u16_le(out, pack_rgb565(red, green, blue));
                } else {
                    store_bgr24_or_bgrx32(out, red, green, blue, 32U);
                }
            } else {
                /* The 32-bpp source path preserves bytes 0..2 and drops byte 3. */
                out[0] = in[0];
                out[1] = in[1];
                out[2] = in[2];
            }
        }
    }

    return SPINWIN_SURFACE_CONVERT_OK;
}
