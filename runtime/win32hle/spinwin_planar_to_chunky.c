#include "spinwin_planar_to_chunky.h"

#include <stdint.h>

int spinwin_planar_to_chunky_sizes(uint32_t width, uint32_t height,
                                   uint32_t plane_count,
                                   size_t *source_size,
                                   size_t *destination_size,
                                   size_t *bytes_per_pixel)
{
    const uint64_t max_size = (uint64_t)SIZE_MAX;
    uint64_t row_bytes;
    uint64_t bytes_per_pixel_value;
    uint64_t plane_groups;
    uint64_t source_row_bytes;
    uint64_t source_bytes;
    uint64_t pixels;
    uint64_t destination_bytes;

    if (source_size == NULL || destination_size == NULL ||
        bytes_per_pixel == NULL || width == 0U || height == 0U ||
        plane_count == 0U || (int32_t)width <= 0 ||
        (int32_t)height <= 0 || (int32_t)plane_count <= 0)
        return 0;

    row_bytes = ((uint64_t)width + 7U) / 8U;
    bytes_per_pixel_value = ((uint64_t)plane_count + 7U) / 8U;
    plane_groups = bytes_per_pixel_value * 8U;

    if (row_bytes == 0U || bytes_per_pixel_value == 0U ||
        row_bytes > max_size / plane_groups)
        return 0;
    source_row_bytes = row_bytes * plane_groups;
    if (source_row_bytes > max_size / height)
        return 0;
    source_bytes = source_row_bytes * height;

    if ((uint64_t)width > max_size / height)
        return 0;
    pixels = (uint64_t)width * height;
    if (pixels > max_size - 16U ||
        pixels + 16U > max_size / bytes_per_pixel_value)
        return 0;
    destination_bytes = (pixels + 16U) * bytes_per_pixel_value;

    if (source_bytes == 0U || destination_bytes == 0U)
        return 0;

    *source_size = (size_t)source_bytes;
    *destination_size = (size_t)destination_bytes;
    *bytes_per_pixel = (size_t)bytes_per_pixel_value;
    return 1;
}

int spinwin_planar_to_chunky(uint8_t *destination, size_t destination_size,
                             const uint8_t *source, size_t source_size,
                             uint32_t width, uint32_t height,
                             uint32_t plane_count)
{
    size_t required_source;
    size_t required_destination;
    size_t bytes_per_pixel;
    size_t row_bytes;
    size_t padded_width;
    size_t source_row_bytes;

    if (destination == NULL || source == NULL ||
        !spinwin_planar_to_chunky_sizes(width, height, plane_count,
                                        &required_source,
                                        &required_destination,
                                        &bytes_per_pixel) ||
        source_size < required_source ||
        destination_size < required_destination)
        return 0;

    row_bytes = ((size_t)width + 7U) / 8U;
    padded_width = row_bytes * 8U;
    source_row_bytes = row_bytes * bytes_per_pixel * 8U;

    for (uint32_t y = 0U; y < height; ++y) {
        const uint8_t *source_row = source + (size_t)y * source_row_bytes;
        uint8_t *destination_row = destination +
            (size_t)y * width * bytes_per_pixel;

        /* The PE writes complete 8-pixel groups. Later rows overwrite the
         * preceding row's small overhang; the final overhang fits the 16-pixel
         * guard area included in its allocation size. */
        for (size_t x = 0U; x < padded_width; ++x) {
            const size_t source_byte = x >> 3U;
            const unsigned int source_bit = 7U - (unsigned int)(x & 7U);
            uint8_t *pixel = destination_row + x * bytes_per_pixel;

            for (size_t group = 0U; group < bytes_per_pixel; ++group) {
                uint8_t packed_index = 0U;
                const uint8_t *plane_group = source_row +
                    group * 8U * row_bytes;

                for (unsigned int bit = 0U; bit < 8U; ++bit) {
                    const uint8_t source_value =
                        plane_group[(size_t)bit * row_bytes + source_byte];
                    const uint8_t value = (uint8_t)(
                        (source_value >> source_bit) & 1U);
                    packed_index = (uint8_t)(packed_index |
                        (uint8_t)(value << bit));
                }
                pixel[group] = packed_index;
            }
        }
    }

    return 1;
}
