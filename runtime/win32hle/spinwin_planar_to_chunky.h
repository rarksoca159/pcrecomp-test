#ifndef SPINWIN_PLANAR_TO_CHUNKY_H
#define SPINWIN_PLANAR_TO_CHUNKY_H

#include <stddef.h>
#include <stdint.h>

/*
 * Sizes used by sub_00411110. Source rows contain groups of eight planes;
 * each plane contributes ceil(width / 8) bytes. Chunky pixels use
 * ceil(plane_count / 8) bytes, followed by the PE's 16-pixel guard tail.
 */
int spinwin_planar_to_chunky_sizes(uint32_t width, uint32_t height,
                                   uint32_t plane_count,
                                   size_t *source_size,
                                   size_t *destination_size,
                                   size_t *bytes_per_pixel);

/* Convert row-major groups of eight MSB-first bitplanes to chunky indices. */
int spinwin_planar_to_chunky(uint8_t *destination, size_t destination_size,
                             const uint8_t *source, size_t source_size,
                             uint32_t width, uint32_t height,
                             uint32_t plane_count);

#endif
