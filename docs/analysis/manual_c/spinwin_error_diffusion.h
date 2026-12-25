#ifndef SPINWIN_ERROR_DIFFUSION_H
#define SPINWIN_ERROR_DIFFUSION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Reconstructs the special 24-bpp RGB to 15/16-bpp path in sub_00410890
 * and sub_00410CB0. Pitches are measured in pixels. The source uses RGB
 * triplets; the destination receives little-endian RGB555 or RGB565 words.
 * Rows are processed serpentine, with a 5/16, 3/16, 5/16, 3/16 diffusion
 * kernel. Source and destination storage must not overlap.
 *
 * Returns 1 on success (including zero-sized images), otherwise 0.
 */
int spinwin_error_diffuse_rgb24_to_15_or_16(
    uint8_t *destination,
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
