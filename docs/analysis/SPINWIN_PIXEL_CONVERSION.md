# Spin & Win — DirectDraw pixel copy and conversion dispatcher

> Manual reconstruction from the original PE instructions and call sites. This is analysis documentation, not Ghidra output or original source. The standalone C copy helper covers only the same-format branch; it does not replace the conversion dispatcher.

## 1. Main dispatcher: sub_004102B0

The DirectDraw surface-population path in `sub_0040C790` calls `sub_004102B0` with these arguments, in order:

| Argument | Observed meaning |
|---:|---|
| 1 | Destination pixel pointer returned by the DirectDraw surface lock |
| 2 | Destination bits per pixel (current display depth) |
| 3 | Destination pitch measured in pixels, returned by `sub_0040DD50` |
| 4 | Source pixel-buffer pointer |
| 5 | Source bits per pixel |
| 6 | Source pitch measured in pixels |
| 7 | Width to process, in pixels |
| 8 | Height to process, in rows |
| 9 | Palette pointer for indexed-color conversions |
| 10 | Per-resource conversion option at object offset `+0x18`; complete symbolic meaning is not assigned |

The dispatcher uses the source and destination bit depths to choose a conversion path. The source palette is used for indexed inputs. It also has a direct same-depth branch, which is the simplest path to reimplement independently.

## 2. Same-depth row copy

When argument 10 does not select a special conversion and source/destination bit depths match, the dispatcher copies each row as a byte span.

- Bytes per pixel are computed as `(bits_per_pixel + 7) / 8`.
- Each row copies exactly `width * bytes_per_pixel` bytes.
- The destination advances by `destination_pitch_pixels * bytes_per_pixel`.
- The source advances independently by `source_pitch_pixels * bytes_per_pixel`.
- Padding at the end of either row is not copied.

This is a pitch-aware rectangular copy, not a whole-buffer `memcpy`. It is directly observable in the disassembly: a `rep movsd` bulk copy handles the aligned portion, followed by `rep movsb` for the remainder, then the source and destination row pointers advance by their respective pitch values.

The readable C equivalent is `spinwin_copy_rows_same_format`. It uses `memcpy` per row and validates dimensions, pitches, and size arithmetic. Like the original forward copy path, it is intended for distinct source and destination storage; overlapping regions are not supported.

## 3. Different-depth conversion

When the bit depths differ, `sub_004102B0` enters separate dispatch tables. The selected branch can use the palette (for indexed input) or unpack and repack component values for the destination format. It handles multiple source/destination depth combinations; it is not a single generic bytes-per-pixel cast.

For the ordinary 24-bpp RGB source path, the dispatcher converts each pixel directly:
- 15 bpp uses RGB555: `((R & 0xF8) << 7) | ((G & 0xF8) << 2) | (B >> 3)`.
- 16 bpp uses RGB565: `((R & 0xF8) << 8) | ((G & 0xFC) << 3) | (B >> 3)`.

The standalone helper `spinwin_convert_rgb24_to_15_or_16` applies these same packer formulas over a whole image while respecting separate row pitches. Destination words are written little-endian as required by the original x86 surface memory.

A separate option path is present for 24-bpp source data converted to 15- or 16-bpp output:

- Destination 15 bpp calls `sub_00410890`.
- Destination 16 bpp calls `sub_00410CB0`.

Both helpers allocate two scanline working buffers sized for three 32-bit channel values per pixel plus boundary cells: `(width * 3 + 6) * 4` bytes each. They expand each input color component to a 4-bit-fraction fixed-point range by shifting it left four bits, clamp accumulated channel values to `0..0xFF0`, quantize to the destination format, and propagate quantization error into neighboring working cells.

The loop tests the row index parity and has separate forward- and reverse-traversal branches, so the scan direction alternates between rows (serpentine error diffusion). The arithmetic includes weighted error updates using factors such as 5 and 3. The exact per-neighbor weight assignment and boundary behavior are still being traced, so these helpers should not yet be replaced with an assumed Floyd–Steinberg implementation. The two variants use different quantization masks for their 15- and 16-bit output formats. The exact semantic name of the per-resource option at object offset `+0x18` remains unknown.

Do not replace these specialized routines with `spinwin_pack_rgb_for_depth` alone: the packer is a simple scalar color conversion, while these helpers preserve local quantization error across the image.

## 4. Readable C experiment

The manual C module includes `spinwin_copy_rows_same_format`, with its own strict C11 test:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_copy_rows.c test_spinwin_copy_rows.c \
  -o test_spinwin_copy_rows
./test_spinwin_copy_rows
~~~

The test covers 8-, 15-, 16-, 24-, and 32-bpp copies, separate source/destination pitches, preserved row padding, zero-sized copies, and invalid inputs. The helper is analysis-only and is not included in the Android build.

The non-dithered 24-to-15/16 conversion helper is also tested independently:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_pixel_ops.c spinwin_rgb24_convert.c test_spinwin_rgb24_convert.c \
  -o test_spinwin_rgb24_convert
./test_spinwin_rgb24_convert
~~~

## 5. Remaining work

- Map every source/destination conversion-table entry in `sub_004102B0`.
- Fully reconstruct the 15/16-bpp error-diffusion routines `sub_00410890` and `sub_00410CB0`, including exact neighbor weights. The row-parity test selects opposite scan directions, consistent with serpentine error diffusion, but the precise neighbor weights are not yet assigned.
- Trace the resource option field at object offset `+0x18` back to its loader or caller before assigning it a user-facing meaning.
- The full `sub_0040C790` surface pipeline remains a combination of lock, convert/copy, auxiliary-rectangle mirroring, unlock, and cleanup; it is not yet rewritten as a whole C function.
