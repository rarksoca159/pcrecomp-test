#include "spinwin_copy_rows.h"

#include <stdint.h>
#include <string.h>

int spinwin_copy_rows_same_format(uint8_t *destination,
                                  size_t destination_pitch_pixels,
                                  const uint8_t *source,
                                  size_t source_pitch_pixels,
                                  size_t width,
                                  size_t height,
                                  unsigned bits_per_pixel)
{
    size_t bytes_per_pixel;
    size_t row_bytes;
    size_t destination_pitch_bytes;
    size_t source_pitch_bytes;

    if (bits_per_pixel < 8U || bits_per_pixel > 32U) {
        return 0;
    }

    if (width == 0U || height == 0U) {
        return 1;
    }

    if (destination == NULL || source == NULL ||
        width > destination_pitch_pixels || width > source_pitch_pixels) {
        return 0;
    }

    bytes_per_pixel = ((size_t)bits_per_pixel + 7U) / 8U;
    if (width > SIZE_MAX / bytes_per_pixel ||
        destination_pitch_pixels > SIZE_MAX / bytes_per_pixel ||
        source_pitch_pixels > SIZE_MAX / bytes_per_pixel) {
        return 0;
    }

    row_bytes = width * bytes_per_pixel;
    destination_pitch_bytes = destination_pitch_pixels * bytes_per_pixel;
    source_pitch_bytes = source_pitch_pixels * bytes_per_pixel;

    if (height > 1U &&
        ((destination_pitch_bytes > (SIZE_MAX - row_bytes) / (height - 1U)) ||
         (source_pitch_bytes > (SIZE_MAX - row_bytes) / (height - 1U)))) {
        return 0;
    }

    for (size_t row = 0U; row < height; ++row) {
        memcpy(destination + row * destination_pitch_bytes,
               source + row * source_pitch_bytes,
               row_bytes);
    }

    return 1;
}
