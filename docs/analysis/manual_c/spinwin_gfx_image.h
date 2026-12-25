#ifndef SPINWIN_GFX_IMAGE_H
#define SPINWIN_GFX_IMAGE_H

#include "spinwin_gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Analysis-only result for the original GFX 8-bpp -> RGB24 path.
 *
 * chunks owns the parsed indexed IMGE data, CMAP palette banks, and CTBL
 * records. pixels owns the expanded RGB24 image. source_bits_per_pixel keeps
 * the original INFO value while bits_per_pixel / bytes_per_pixel describe
 * the returned pixels.
 */
typedef struct SpinWinGfxLoadedImage {
    SpinWinGfxResource chunks;
    uint32_t width;
    uint32_t height;
    uint32_t source_bits_per_pixel;
    uint32_t bits_per_pixel;
    uint32_t bytes_per_pixel;
    uint32_t metadata_2c;
    size_t pixel_bytes;
    uint8_t *pixels;
} SpinWinGfxLoadedImage;

/*
 * Composes the chunk parser and CTBL/CMAP rectangle expander.
 *
 * This function currently reconstructs the executable's 8-bpp conversion
 * path only. It requires nonzero dimensions, a nonzero INFO palette-bank
 * count, exactly that many CMAP chunks, and enough indexed bytes for the
 * INFO width * height. Other source depths return SPINWIN_GFX_NOT_SUPPORTED.
 *
 * On failure, the output is reset and owns no allocations. On success, call
 * spinwin_gfx_loaded_image_destroy when finished with the result.
 */
SpinWinGfxResult spinwin_load_gfx_image(const uint8_t *file_data,
                                        size_t file_size,
                                        SpinWinGfxLoadedImage *image);

void spinwin_gfx_loaded_image_destroy(SpinWinGfxLoadedImage *image);

#ifdef __cplusplus
}
#endif

#endif
