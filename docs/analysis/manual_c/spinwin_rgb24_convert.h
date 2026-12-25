#ifndef SPINWIN_RGB24_CONVERT_H
#define SPINWIN_RGB24_CONVERT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Reconstructs the non-dithered 24-bpp RGB source conversion in sub_004102B0.
 * Destination depth must be 15 (RGB555) or 16 (RGB565). Pitches are in pixels.
 * The source is three bytes per pixel in R, G, B order; destination words are
 * written little-endian, matching the original x86 DirectDraw surface layout.
 * Source and destination regions must not overlap.
 *
 * Returns 1 on success (including zero-sized conversions), or 0 for invalid
 * input or arithmetic overflow. spinwin_pixel_ops.c must be linked as well.
 */
int spinwin_convert_rgb24_to_15_or_16(uint8_t *destination,
                                     size_t destination_pitch_pixels,
                                     const uint8_t *source_rgb,
                                     size_t source_pitch_pixels,
                                     size_t width,
                                     size_t height,
                                     unsigned destination_bits_per_pixel);

#ifdef __cplusplus
}
#endif

#endif
