#ifndef SPINWIN_COPY_ROWS_H
#define SPINWIN_COPY_ROWS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Reconstructs the equal-source/destination-depth copy path in sub_004102B0.
 * Pitches are measured in pixels; each row copies exactly width pixels and
 * leaves any row padding untouched. The source and destination regions must
 * not overlap. Supported depths are 8 through 32 bits per pixel; the byte
 * count is ceil(bits_per_pixel / 8), matching the original routine.
 *
 * Returns 1 on success (including zero-sized copies) and 0 for invalid input
 * or arithmetic overflow. Source and destination buffers must be large
 * enough for height rows at their respective pitches.
 */
int spinwin_copy_rows_same_format(uint8_t *destination,
                                  size_t destination_pitch_pixels,
                                  const uint8_t *source,
                                  size_t source_pitch_pixels,
                                  size_t width,
                                  size_t height,
                                  unsigned bits_per_pixel);

#ifdef __cplusplus
}
#endif

#endif
