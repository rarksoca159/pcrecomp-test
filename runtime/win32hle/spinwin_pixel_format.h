#ifndef SPINWIN_PIXEL_FORMAT_H
#define SPINWIN_PIXEL_FORMAT_H

#include <stdint.h>

/* Reproduce the PE's sub_00410200 RGB-to-pixel conversion. */
uint32_t spinwin_pixel_format_pack_rgb(
    uint32_t red, uint32_t green, uint32_t blue, uint32_t format);

#endif
