#include "spinwin_rgb555_dither.h"
#include <stddef.h>
#include <stdlib.h>
#define RGB555_FIXED_MAX 0x0FF0
#define RGB555_QUANT_MASK 0x0F80
typedef struct DitherRow { int32_t *channel; } DitherRow;

static int checked_multiply_size(size_t a, size_t b, size_t *result)
{
    if (b != 0U && a > SIZE_MAX / b) return 0;
    *result = a * b;
    return 1;
}
static int checked_add_size(size_t a, size_t b, size_t *result)
{
    if (a > SIZE_MAX - b) return 0;
    *result = a + b;
    return 1;
}
static int dimensions_valid(const SpinWinRgb555Dither *p, size_t *row_bytes)
{
    size_t row_pixels, channel_count, source_stride, destination_stride;
    size_t source_last_row, destination_last_row, used_bytes, ignored;
    if (p == NULL || p->destination == NULL || p->source_rgb == NULL ||
        p->width == 0U || p->height == 0U ||
        p->destination_pitch < p->width || p->source_pitch < p->width)
        return 0;
    if (!checked_add_size((size_t)p->width, 2U, &row_pixels) ||
        !checked_multiply_size(row_pixels, 3U, &channel_count) ||
        !checked_multiply_size(channel_count, sizeof(int32_t), row_bytes) ||
        !checked_multiply_size((size_t)p->source_pitch, 3U, &source_stride) ||
        !checked_multiply_size((size_t)p->destination_pitch, 2U,
                               &destination_stride) ||
        !checked_multiply_size((size_t)(p->height - 1U), source_stride,
                               &source_last_row) ||
        !checked_multiply_size((size_t)(p->height - 1U), destination_stride,
                               &destination_last_row) ||
        !checked_multiply_size((size_t)p->width, 3U, &used_bytes) ||
        !checked_add_size(source_last_row, used_bytes, &ignored) ||
        !checked_multiply_size((size_t)p->width, 2U, &used_bytes) ||
        !checked_add_size(destination_last_row, used_bytes, &ignored))
        return 0;
    return 1;
}
static void load_rgb_row(int32_t *row, const uint8_t *source, uint32_t width)
{
    for (uint32_t x = 0U; x < width; ++x) {
        int32_t *pixel = row + ((size_t)x + 1U) * 3U;
        pixel[0] = (int32_t)source[(size_t)x * 3U] * 16;
        pixel[1] = (int32_t)source[(size_t)x * 3U + 1U] * 16;
        pixel[2] = (int32_t)source[(size_t)x * 3U + 2U] * 16;
    }
}
static int32_t clamp_fixed(int32_t value)
{
    if (value < 0) return 0;
    if (value > RGB555_FIXED_MAX) return RGB555_FIXED_MAX;
    return value;
}
static void dither_pixel(int32_t *current, int32_t *next,
                         int32_t direction, uint32_t green_mask,
                         int rgb565, uint16_t *destination)
{
    uint32_t quantized[3];
    int32_t error[3];
    for (unsigned int channel = 0U; channel < 3U; ++channel) {
        const int32_t value = clamp_fixed(current[channel]);
        const uint32_t mask = channel == 1U ? green_mask : RGB555_QUANT_MASK;
        const int32_t quant = value & (int32_t)mask;
        const ptrdiff_t current_step = (ptrdiff_t)direction * 3;
        const ptrdiff_t channel_index = (ptrdiff_t)channel;
        quantized[channel] = (uint32_t)quant;
        error[channel] = (value - quant) >> 4;
        /* The PE diffuses 5/16 into the forward neighbour and the pixel
         * below, and 3/16 into each diagonal below. */
        current[channel_index + current_step] += error[channel] * 5;
        next[channel_index - current_step] += error[channel] * 3;
        next[channel_index] += error[channel] * 5;
        next[channel_index + current_step] += error[channel] * 3;
    }
    if (rgb565) {
        *destination = (uint16_t)((quantized[0] << 4) |
                                  (quantized[1] >> 1) |
                                  (quantized[2] >> 7));
    } else {
        *destination = (uint16_t)((quantized[0] << 3) |
                                  (quantized[1] >> 2) |
                                  (quantized[2] >> 7));
    }
}
static int spinwin_rgb_dither(const SpinWinRgb555Dither *input, int rgb565)
{
    DitherRow rows[2] = {{NULL}, {NULL}};
    size_t row_pixels, row_bytes;
    unsigned int current_index = 0U;
    int result = 0;
    if (!dimensions_valid(input, &row_bytes)) return 0;
    row_pixels = (size_t)input->width + 2U;
    rows[0].channel = (int32_t *)calloc(1U, row_bytes);
    rows[1].channel = (int32_t *)calloc(1U, row_bytes);
    if (rows[0].channel == NULL || rows[1].channel == NULL) goto cleanup;
    load_rgb_row(rows[0].channel, input->source_rgb, input->width);
    for (uint32_t y = 0U; y < input->height; ++y) {
        const unsigned int next_index = current_index ^ 1U;
        const int32_t direction = (y & 1U) == 0U ? 1 : -1;
        int32_t *current = rows[current_index].channel;
        int32_t *next = rows[next_index].channel;
        uint8_t *dst_row = input->destination +
            (size_t)y * input->destination_pitch * 2U;
        for (size_t i = 0U; i < row_pixels * 3U; ++i) next[i] = 0;
        if (y + 1U < input->height) {
            const uint8_t *src_row = input->source_rgb +
                (size_t)(y + 1U) * input->source_pitch * 3U;
            load_rgb_row(next, src_row, input->width);
        }
        for (uint32_t step = 0U; step < input->width; ++step) {
            const uint32_t x = direction > 0 ? step : input->width - 1U - step;
            int32_t *pixel = current + ((size_t)x + 1U) * 3U;
            uint16_t packed;
            dither_pixel(pixel, next + ((size_t)x + 1U) * 3U,
                         direction, rgb565 ? UINT32_C(0x0FC0) :
                                             RGB555_QUANT_MASK,
                         rgb565, &packed);
            dst_row[(size_t)x * 2U] = (uint8_t)packed;
            dst_row[(size_t)x * 2U + 1U] = (uint8_t)(packed >> 8);
        }
        current_index = next_index;
    }
    result = 1;
cleanup:
    free(rows[0].channel);
    free(rows[1].channel);
    return result;
}
int spinwin_rgb555_dither(const SpinWinRgb555Dither *input)
{
    return spinwin_rgb_dither(input, 0);
}
int spinwin_rgb565_dither(const SpinWinRgb555Dither *input)
{
    return spinwin_rgb_dither(input, 1);
}
