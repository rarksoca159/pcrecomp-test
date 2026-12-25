#include "spinwin_rgb24_convert.h"

#include "spinwin_pixel_ops.h"

#include <stdint.h>

int spinwin_convert_rgb24_to_15_or_16(uint8_t *destination,
                                     size_t destination_pitch_pixels,
                                     const uint8_t *source_rgb,
                                     size_t source_pitch_pixels,
                                     size_t width,
                                     size_t height,
                                     unsigned destination_bits_per_pixel)
{
    size_t destination_pitch_bytes;
    size_t source_pitch_bytes;

    if (destination_bits_per_pixel != 15U && destination_bits_per_pixel != 16U) {
        return 0;
    }

    if (width == 0U || height == 0U) {
        return 1;
    }

    if (destination == NULL || source_rgb == NULL ||
        width > destination_pitch_pixels || width > source_pitch_pixels) {
        return 0;
    }

    if (destination_pitch_pixels > SIZE_MAX / 2U ||
        source_pitch_pixels > SIZE_MAX / 3U) {
        return 0;
    }

    destination_pitch_bytes = destination_pitch_pixels * 2U;
    source_pitch_bytes = source_pitch_pixels * 3U;

    if (height > 1U &&
        ((destination_pitch_bytes > (SIZE_MAX - width * 2U) / (height - 1U)) ||
         (source_pitch_bytes > (SIZE_MAX - width * 3U) / (height - 1U)))) {
        return 0;
    }

    for (size_t y = 0U; y < height; ++y) {
        uint8_t *destination_row = destination + y * destination_pitch_bytes;
        const uint8_t *source_row = source_rgb + y * source_pitch_bytes;

        for (size_t x = 0U; x < width; ++x) {
            const uint8_t *rgb = source_row + x * 3U;
            const uint32_t packed = spinwin_pack_rgb_for_depth(
                rgb[0], rgb[1], rgb[2], destination_bits_per_pixel);
            destination_row[x * 2U] = (uint8_t)(packed & 0xFFU);
            destination_row[x * 2U + 1U] = (uint8_t)((packed >> 8U) & 0xFFU);
        }
    }

    return 1;
}
