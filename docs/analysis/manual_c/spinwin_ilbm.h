#ifndef SPINWIN_ILBM_H
#define SPINWIN_ILBM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinIlbmResult {
    SPINWIN_ILBM_OK = 0,
    SPINWIN_ILBM_INVALID_ARGUMENT = 1,
    SPINWIN_ILBM_NOT_SUPPORTED = 2,
    SPINWIN_ILBM_TRUNCATED = 3,
    SPINWIN_ILBM_INVALID_DIMENSIONS = 4,
    SPINWIN_ILBM_MISSING_CHUNK = 5,
    SPINWIN_ILBM_OUT_OF_MEMORY = 6,
    SPINWIN_ILBM_INVALID_BODY = 7
} SpinWinIlbmResult;

typedef struct SpinWinIlbmBitmap {
    uint32_t width;
    uint32_t height;
    uint8_t plane_count;
    uint8_t compression;
    uint8_t bytes_per_pixel; /* One byte per decoded palette index. */
    size_t pixel_bytes;
    uint8_t *pixels; /* Top-down chunky palette indices. */
    uint8_t palette_rgb[256U * 3U];
    size_t palette_bytes;
} SpinWinIlbmBitmap;

/* Reconstructs the big-endian FORM/ILBM probe sub_0040BB30. */
int spinwin_probe_ilbm(const uint8_t *file_data, size_t file_size);

/*
 * Reconstructs the useful 1..8-plane image path in sub_0040BBB0.
 * Handles BMHD, CMAP, BODY and unknown chunks; applies IFF odd-byte padding;
 * supports uncompressed BODY and the executable's ByteRun-style decoder.
 *
 * Decoded pixels are one-byte palette indices. Palette RGB values are stored
 * separately. Host-side bounds checks reject malformed/truncated files.
 */
SpinWinIlbmResult spinwin_load_ilbm(const uint8_t *file_data,
                                    size_t file_size,
                                    SpinWinIlbmBitmap *bitmap);

void spinwin_ilbm_destroy(SpinWinIlbmBitmap *bitmap);

#ifdef __cplusplus
}
#endif

#endif
