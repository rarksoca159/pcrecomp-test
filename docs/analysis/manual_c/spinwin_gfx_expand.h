#ifndef SPINWIN_GFX_EXPAND_H
#define SPINWIN_GFX_EXPAND_H

#include "spinwin_gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SpinWinGfxRgb24Image {
    uint32_t width;
    uint32_t height;
    uint32_t bits_per_pixel;
    uint32_t bytes_per_pixel;
    size_t pixel_bytes;
    uint8_t *pixels;
} SpinWinGfxRgb24Image;

/*
 * Reconstructs the GFX 8-bpp CTBL rectangle pixel loop in isolation.
 *
 * The first four DWORDs of each 0x28-byte record are treated as signed
 * x, y, width, and height. Only those rectangles are expanded; untouched
 * pixels remain zero in the calloc-backed RGB24 output.
 *
 * palette_bank_index selects a 256-entry bank in the concatenated CMAP data.
 * The original loop's bank-offset source is not fully assigned, so callers
 * supply it explicitly rather than guessing its meaning from INFO metadata.
 *
 * This is a pixel-operation helper only. It does not mutate the source
 * resource, free its indexed buffer, or complete sub_0040BF10's validation.
 */
SpinWinGfxResult spinwin_gfx_expand_indexed_rects(
    const SpinWinGfxResource *resource,
    uint32_t width,
    uint32_t height,
    size_t palette_bank_index,
    SpinWinGfxRgb24Image *output);

void spinwin_gfx_rgb24_destroy(SpinWinGfxRgb24Image *image);

#ifdef __cplusplus
}
#endif

#endif
