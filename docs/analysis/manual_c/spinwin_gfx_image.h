#ifndef SPINWIN_GFX_IMAGE_H
#define SPINWIN_GFX_IMAGE_H

#include "spinwin_gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Analysis-only result for the original GFX image-loading paths.
 *
 * For source 8-bpp images, pixels owns an expanded RGB24 buffer while chunks
 * retains the parsed indexed IMGE data, CMAP banks, and CTBL records. For
 * every other source depth, pixels aliases chunks.image_data and the original
 * IMGE bytes are returned without conversion.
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
 * Composes the chunk parser with the recovered source-depth handling.
 *
 * - 8-bpp: requires a nonzero INFO palette-bank count and exactly that many
 *   parsed CMAP chunks, then expands CTBL rectangles to RGB24.
 * - Other depths: preserve the raw IMGE payload; bits_per_pixel remains the
 *   INFO value and bytes_per_pixel is (bits_per_pixel + 7) / 8. For source
 *   depths <= 8, the original loader also requires a nonzero INFO palette
 *   count before it accepts the resource.
 *
 * The parser's chunks member owns the source bytes. On non-8-bpp results,
 * pixels is a non-owning alias of chunks.image_data. On 8-bpp results,
 * pixels owns a separate RGB24 buffer. The destructor handles both cases.
 * On failure, the output is reset and owns no allocations.
 */
SpinWinGfxResult spinwin_load_gfx_image(const uint8_t *file_data,
                                        size_t file_size,
                                        SpinWinGfxLoadedImage *image);

void spinwin_gfx_loaded_image_destroy(SpinWinGfxLoadedImage *image);

#ifdef __cplusplus
}
#endif

#endif
