#ifndef SPINWIN_PIXEL_CONVERT_H
#define SPINWIN_PIXEL_CONVERT_H

#include <stdint.h>

typedef struct SpinWinPixelConvert {
    uint8_t *destination;
    uint32_t destination_bpp;
    uint32_t destination_pitch; /* pixels, including row padding */
    const uint8_t *source;
    uint32_t source_bpp;
    uint32_t source_pitch;      /* pixels, including row padding */
    uint32_t width;
    uint32_t height;
    const uint8_t *palette_rgb; /* 256 packed RGB triples, for 8-bit input */
} SpinWinPixelConvert;

/* Return 1 when a supported conversion ran, 0 for an unsupported or empty
 * request. Pixel bytes follow the PE's exact channel and packing order. */
int spinwin_pixel_convert(const SpinWinPixelConvert *input);

#endif
