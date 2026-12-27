#ifndef SPINWIN_RGB555_DITHER_H
#define SPINWIN_RGB555_DITHER_H
#include <stdint.h>
typedef struct SpinWinRgb555Dither {
    uint8_t *destination;
    uint32_t destination_pitch;
    const uint8_t *source_rgb;
    uint32_t source_pitch;
    uint32_t width;
    uint32_t height;
} SpinWinRgb555Dither;
int spinwin_rgb555_dither(const SpinWinRgb555Dither *input);
int spinwin_rgb565_dither(const SpinWinRgb555Dither *input);
#endif
