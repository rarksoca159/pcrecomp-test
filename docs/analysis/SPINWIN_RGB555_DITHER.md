# Spin & Win RGB555 dithering

Recovered from SpinWin.exe at sub_00410890 (0x00410890).

## Interface

The routine is called with six cdecl arguments: destination buffer, destination pitch in pixels, source RGB24 buffer, source pitch in pixels, width, and height. Both pitches include row padding. Source pixels are three bytes in RGB order; output pixels are little-endian RGB555 words.

## Reconstructed algorithm

The native routine allocates two temporary rows of (width + 2) * 3 32-bit accumulators. The extra pixels are guard cells for error diffusion at either edge. Source channel values are promoted to fixed point by multiplying each byte by 16.

Rows are processed in alternating directions: even rows left-to-right, odd rows right-to-left. Each accumulated channel is clamped to 0..0xFF0. Its five-bit value is selected with value & 0xF80; the residual is scaled by 1/16 using an arithmetic right shift.

The residual is distributed across four neighbors in the scan-relative direction:

- 5/16 to the next pixel in the current row.
- 3/16 to the next-row diagonal behind the scan.
- 5/16 to the next-row pixel directly below.
- 3/16 to the next-row diagonal ahead of the scan.

RGB555 packing uses (red & 0xF80) << 3, (green & 0xF80) >> 2, and (blue & 0xF80) >> 7.

## Integration

spinwin_rgb555_dither.c contains the portable pixel algorithm. spinwin_rgb555_dither_entry.c replaces the guest entry at 0x00410890, validates guest-memory ranges, preserves the callee-saved registers, and mirrors the native cdecl return stack and final ADD ESP, 0x18 flags behavior.

The adjacent RGB565 dithering sibling at 0x00410CB0 remains lifted and is not changed.

## Tests

The strict-C11 selftest checks RGB555 channel packing, alternating-row dithering, independent source/destination pitch padding, invalid pitches, and null input. Android device output has not yet been checked.
