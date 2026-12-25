#include "spinwin_bmp.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define BMP_FIXED_HEADER_SIZE 54U
#define BMP_SIGNATURE UINT16_C(0x4D42)
#define BMP_BITS_PER_PIXEL 24U
#define BMP_PIXEL_BYTES 3U

static uint16_t read_u16_le(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
}

static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8U) |
           ((uint32_t)p[2] << 16U) |
           ((uint32_t)p[3] << 24U);
}

int spinwin_probe_bmp24(const uint8_t *file_data, size_t file_size)
{
    /* Probe reads a 2-byte signature, six DWORDs, WORD planes, then WORD bpp. */
    if (file_data == NULL || file_size < 30U) {
        return 0;
    }

    return read_u16_le(file_data) == BMP_SIGNATURE &&
           read_u16_le(file_data + 28U) == BMP_BITS_PER_PIXEL;
}

void spinwin_bitmap_destroy(SpinWinBitmap *bitmap)
{
    if (bitmap == NULL) {
        return;
    }

    free(bitmap->pixels);
    memset(bitmap, 0, sizeof(*bitmap));
}

SpinWinBmpResult spinwin_load_bmp24(const uint8_t *file_data,
                                    size_t file_size,
                                    SpinWinBitmap *bitmap)
{
    uint32_t width;
    uint32_t height;
    uint16_t bits_per_pixel;
    size_t pixel_count;
    size_t pixel_bytes;
    size_t required_source_bytes;
    uint8_t *pixels;

    if (file_data == NULL || bitmap == NULL) {
        return SPINWIN_BMP_INVALID_ARGUMENT;
    }

    memset(bitmap, 0, sizeof(*bitmap));

    /*
     * sub_0040B9F0 consumes the fixed 40-byte BITMAPINFOHEADER layout:
     * skip signature (2), read four DWORDs, then width and height,
     * skip planes (2), read bpp (2), then skip six more DWORDs.
     * The cursor is therefore at byte 54 when pixel reading starts.
     */
    if (file_size < BMP_FIXED_HEADER_SIZE) {
        return SPINWIN_BMP_TRUNCATED;
    }

    width = read_u32_le(file_data + 18U);
    height = read_u32_le(file_data + 22U);
    bits_per_pixel = read_u16_le(file_data + 28U);

    /* The dispatcher normally guarantees these. Reject changes/truncation safely. */
    if (read_u16_le(file_data) != BMP_SIGNATURE ||
        bits_per_pixel != BMP_BITS_PER_PIXEL) {
        return SPINWIN_BMP_NOT_SUPPORTED;
    }

    /* The original uses signed loop conditions and 32-bit size arithmetic. */
    if (width == 0U || height == 0U ||
        width > (uint32_t)INT32_MAX || height > (uint32_t)INT32_MAX) {
        return SPINWIN_BMP_INVALID_DIMENSIONS;
    }

    if ((size_t)width > SIZE_MAX / (size_t)height) {
        return SPINWIN_BMP_INVALID_DIMENSIONS;
    }
    pixel_count = (size_t)width * (size_t)height;
    if (pixel_count > SIZE_MAX / BMP_PIXEL_BYTES) {
        return SPINWIN_BMP_INVALID_DIMENSIONS;
    }
    pixel_bytes = pixel_count * BMP_PIXEL_BYTES;

    /* The PE reads tightly packed triplets from fixed offset 54. */
    required_source_bytes = file_size - BMP_FIXED_HEADER_SIZE;
    if (pixel_bytes > required_source_bytes) {
        return SPINWIN_BMP_TRUNCATED;
    }

    pixels = malloc(pixel_bytes);
    if (pixels == NULL) {
        return SPINWIN_BMP_OUT_OF_MEMORY;
    }

    for (uint32_t y = 0U; y < height; ++y) {
        const size_t destination_row =
            (size_t)(height - 1U - y) * (size_t)width * BMP_PIXEL_BYTES;
        const size_t source_row =
            BMP_FIXED_HEADER_SIZE + (size_t)y * (size_t)width * BMP_PIXEL_BYTES;

        for (uint32_t x = 0U; x < width; ++x) {
            const size_t src = source_row + (size_t)x * BMP_PIXEL_BYTES;
            const size_t dst = destination_row + (size_t)x * BMP_PIXEL_BYTES;

            /* BMP stream bytes are B,G,R; the resource buffer stores R,G,B. */
            pixels[dst] = file_data[src + 2U];
            pixels[dst + 1U] = file_data[src + 1U];
            pixels[dst + 2U] = file_data[src];
        }
    }

    bitmap->width = width;
    bitmap->height = height;
    bitmap->bits_per_pixel = bits_per_pixel;
    bitmap->bytes_per_pixel = BMP_PIXEL_BYTES;
    bitmap->pixel_bytes = pixel_bytes;
    bitmap->pixels = pixels;
    return SPINWIN_BMP_OK;
}
