#include "spinwin_error_diffusion.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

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

static void load_rgb_line(int32_t *line,
                          const uint8_t *source,
                          size_t width)
{
    memset(line, 0, (width + 2U) * 3U * sizeof(*line));
    for (size_t x = 0U; x < width; ++x) {
        const uint8_t *rgb = source + x * 3U;
        int32_t *pixel = line + (x + 1U) * 3U;
        pixel[0] = (int32_t)rgb[0] << 4U;
        pixel[1] = (int32_t)rgb[1] << 4U;
        pixel[2] = (int32_t)rgb[2] << 4U;
    }
}

static int32_t clamp_channel(int32_t value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 0xFF0) {
        return 0xFF0;
    }
    return value;
}

static uint16_t quantize_and_diffuse_pixel(
    int32_t *current_line,
    int32_t *next_line,
    size_t x,
    int direction,
    unsigned destination_bits_per_pixel)
{
    const size_t current_cell = x + 1U;
    const size_t forward_cell =
        direction > 0 ? current_cell + 1U : current_cell - 1U;
    const size_t back_cell =
        direction > 0 ? current_cell - 1U : current_cell + 1U;
    int32_t *current = current_line + current_cell * 3U;
    int32_t *forward = current_line + forward_cell * 3U;
    int32_t *below_back = next_line + back_cell * 3U;
    int32_t *below_center = next_line + current_cell * 3U;
    int32_t *below_forward = next_line + forward_cell * 3U;
    const uint32_t masks[3] = {
        0xF80U,
        destination_bits_per_pixel == 16U ? 0xFC0U : 0xF80U,
        0xF80U
    };
    uint32_t quantized[3];

    for (size_t channel = 0U; channel < 3U; ++channel) {
        const int32_t value = clamp_channel(current[channel]);
        int32_t error;

        current[channel] = value;
        quantized[channel] = (uint32_t)value & masks[channel];
        error = (value - (int32_t)quantized[channel]) >> 4U;

        /* 5/16 along the scan direction; 3/16, 5/16, 3/16 below. */
        forward[channel] += error * 5;
        below_back[channel] += error * 3;
        below_center[channel] += error * 5;
        below_forward[channel] += error * 3;
    }

    if (destination_bits_per_pixel == 15U) {
        return (uint16_t)((quantized[0] << 3U) |
                          ((quantized[1] >> 2U) & 0x3E0U) |
                          (quantized[2] >> 7U));
    }

    return (uint16_t)((quantized[0] << 4U) |
                      ((quantized[1] >> 1U) & 0x7E0U) |
                      (quantized[2] >> 7U));
}

int spinwin_error_diffuse_rgb24_to_15_or_16(
    uint8_t *destination,
    size_t destination_pitch_pixels,
    const uint8_t *source_rgb,
    size_t source_pitch_pixels,
    size_t width,
    size_t height,
    unsigned destination_bits_per_pixel)
{
    size_t destination_pitch_bytes;
    size_t source_pitch_bytes;
    size_t line_cells;
    size_t line_values;
    int32_t *line_a;
    int32_t *line_b;
    int32_t *current_line;
    int32_t *next_line;

    if (destination_bits_per_pixel != 15U &&
        destination_bits_per_pixel != 16U) {
        return 0;
    }

    if (width == 0U || height == 0U) {
        return 1;
    }

    if (destination == NULL || source_rgb == NULL ||
        !validate_plane(destination_pitch_pixels, width, height, 2U,
                        &destination_pitch_bytes) ||
        !validate_plane(source_pitch_pixels, width, height, 3U,
                        &source_pitch_bytes)) {
        return 0;
    }

    if (width > SIZE_MAX - 2U) {
        return 0;
    }
    line_cells = width + 2U;
    if (line_cells > SIZE_MAX / 3U) {
        return 0;
    }
    line_values = line_cells * 3U;
    if (line_values > SIZE_MAX / sizeof(*line_a)) {
        return 0;
    }

    line_a = (int32_t *)calloc(line_values, sizeof(*line_a));
    line_b = (int32_t *)calloc(line_values, sizeof(*line_b));
    if (line_a == NULL || line_b == NULL) {
        free(line_a);
        free(line_b);
        return 0;
    }

    current_line = line_a;
    next_line = line_b;
    load_rgb_line(current_line, source_rgb, width);
    if (height > 1U) {
        load_rgb_line(next_line, source_rgb + source_pitch_bytes, width);
    }

    for (size_t y = 0U; y < height; ++y) {
        uint8_t *destination_row = destination + y * destination_pitch_bytes;
        const int direction = (y & 1U) == 0U ? 1 : -1;

        for (size_t step = 0U; step < width; ++step) {
            const size_t x = direction > 0 ? step : (width - 1U - step);
            const uint16_t packed = quantize_and_diffuse_pixel(
                current_line, next_line, x, direction,
                destination_bits_per_pixel);
            uint8_t *out = destination_row + x * 2U;

            out[0] = (uint8_t)(packed & 0xFFU);
            out[1] = (uint8_t)(packed >> 8U);
        }

        if (y + 1U < height) {
            int32_t *old_current = current_line;
            current_line = next_line;
            next_line = old_current;
            memset(next_line, 0, line_values * sizeof(*next_line));
            if (y + 2U < height) {
                load_rgb_line(next_line,
                              source_rgb + (y + 2U) * source_pitch_bytes,
                              width);
            }
        }
    }

    free(line_a);
    free(line_b);
    return 1;
}
