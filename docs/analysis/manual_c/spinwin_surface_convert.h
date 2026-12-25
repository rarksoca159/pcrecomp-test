#ifndef SPINWIN_SURFACE_CONVERT_H
#define SPINWIN_SURFACE_CONVERT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinSurfaceConvertResult {
    SPINWIN_SURFACE_CONVERT_OK = 0,
    SPINWIN_SURFACE_CONVERT_INVALID_ARGUMENT = 1,
    SPINWIN_SURFACE_CONVERT_UNSUPPORTED_FORMAT = 2,
    SPINWIN_SURFACE_CONVERT_ERROR_DIFFUSION_REQUIRED = 3
} SpinWinSurfaceConvertResult;

/*
 * Reconstructs the non-error-diffusion branches of sub_004102B0.
 *
 * Source and destination pitches are measured in pixels, not bytes. The
 * palette, when needed for 8-bpp input, contains 256 RGB triplets. Pixel
 * buffers use the original little-endian DirectDraw surface layout.
 *
 * A nonzero conversion_option selects the original special 24-bpp RGB to
 * 15/16-bpp error-diffusion routines. This helper deliberately reports that
 * case as SPINWIN_SURFACE_CONVERT_ERROR_DIFFUSION_REQUIRED; it does not
 * replace those routines with the ordinary non-dithered packer.
 *
 * Source and destination storage must not overlap. Row padding is preserved.
 */
SpinWinSurfaceConvertResult spinwin_convert_surface_pixels(
    uint8_t *destination,
    unsigned destination_bits_per_pixel,
    size_t destination_pitch_pixels,
    const uint8_t *source,
    unsigned source_bits_per_pixel,
    size_t source_pitch_pixels,
    size_t width,
    size_t height,
    const uint8_t *palette_rgb,
    unsigned conversion_option);

#ifdef __cplusplus
}
#endif

#endif
