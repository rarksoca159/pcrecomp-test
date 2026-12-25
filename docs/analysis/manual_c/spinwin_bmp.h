#ifndef SPINWIN_BMP_H
#define SPINWIN_BMP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinBmpResult {
    SPINWIN_BMP_OK = 0,
    SPINWIN_BMP_INVALID_ARGUMENT = 1,
    SPINWIN_BMP_NOT_SUPPORTED = 2,
    SPINWIN_BMP_TRUNCATED = 3,
    SPINWIN_BMP_INVALID_DIMENSIONS = 4,
    SPINWIN_BMP_OUT_OF_MEMORY = 5
} SpinWinBmpResult;

typedef struct SpinWinBitmap {
    uint32_t width;
    uint32_t height;
    uint16_t bits_per_pixel;
    uint32_t bytes_per_pixel;
    size_t pixel_bytes;
    uint8_t *pixels; /* Top-down RGB24, three bytes per pixel. */
} SpinWinBitmap;

/* Reconstructs the BMP probe sub_0040B950: BM signature and 24-bpp check. */
int spinwin_probe_bmp24(const uint8_t *file_data, size_t file_size);

/*
 * Reconstructs the BMP reader sub_0040B9F0.
 * Output is a top-down RGB24 buffer; destroy it with spinwin_bitmap_destroy.
 * The original loader assumes a fixed 54-byte header and tightly packed
 * BGR pixel triplets: it ignores bfOffBits and does not skip row padding.
 * This API adds bounds/overflow checks so malformed input cannot overrun the
 * host process. It is analysis-only and does not mutate the runtime resource.
 */
SpinWinBmpResult spinwin_load_bmp24(const uint8_t *file_data,
                                    size_t file_size,
                                    SpinWinBitmap *bitmap);

void spinwin_bitmap_destroy(SpinWinBitmap *bitmap);

#ifdef __cplusplus
}
#endif

#endif
