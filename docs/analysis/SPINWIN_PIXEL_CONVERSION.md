# Spin & Win — DirectDraw pixel copy and conversion dispatcher

> Manual reconstruction from the original PE instructions and call sites. This is analysis documentation, not Ghidra output or original source. The companion C implementation is standalone and is not linked into the Android build.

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
| 10 | Per-resource conversion option at object offset `+0x18`; its complete symbolic meaning is not assigned |

The routine selects a path using both source and destination depths. The pitches are independent and are both expressed in pixels. It is therefore incorrect to treat either pitch as a byte count or assume both rows have the same stride.

## 2. Same-depth row copy

When source and destination depths match, the dispatcher copies each row as an active byte span:

- Bytes per pixel are `(bits_per_pixel + 7) / 8`.
- Active bytes per row are `width * bytes_per_pixel`.
- Source and destination row advances are their own `pitch_pixels * bytes_per_pixel`.
- Padding at the end of either row is left untouched.

The disassembly uses `rep movsd` for the aligned part, followed by `rep movsb` for the remaining bytes. The standalone helper `spinwin_copy_rows_same_format` expresses the same operation as one `memcpy` per row. It expects distinct source and destination storage; overlapping rows are not supported.

## 3. Different-depth conversion matrix

The two dispatch tables permit these mismatched source/destination pairs:

| Source | Destination | Recovered operation |
|---:|---:|---|
| 8 bpp | 15 bpp | Palette RGB to RGB555 |
| 8 bpp | 16 bpp | Palette RGB to RGB565 |
| 8 bpp | 24 bpp | Palette RGB to BGR |
| 8 bpp | 32 bpp | Palette RGB to BGR0 |
| 15 bpp | 16 bpp | RGB555 to RGB565 |
| 15 bpp | 24 bpp | RGB555 to BGR |
| 15 bpp | 32 bpp | RGB555 to BGR0 |
| 16 bpp | 15 bpp | RGB565 to RGB555 |
| 16 bpp | 24 bpp | RGB565 to BGR |
| 16 bpp | 32 bpp | RGB565 to BGR0 |
| 24 bpp | 15 bpp | RGB triplets to RGB555 |
| 24 bpp | 16 bpp | RGB triplets to RGB565 |
| 24 bpp | 32 bpp | RGB triplets to BGR0 |
| 32 bpp | 24 bpp | Copy the first three bytes of each pixel; discard byte four |

Other mismatched pairs fall through without conversion in the original dispatcher. Equal-depth pairs use the raw row-copy path above.

### Indexed 8-bpp input

The palette is read as 256 RGB triplets. The palette index selects one triplet, and the output memory is written in the destination's little-endian DirectDraw layout:

- 15 bpp: `((R & 0xF8) << 7) | ((G & 0xF8) << 2) | (B >> 3)`.
- 16 bpp: `((R & 0xF8) << 8) | ((G & 0xFC) << 3) | (B >> 3)`.
- 24 bpp: bytes `B, G, R`.
- 32 bpp: bytes `B, G, R, 0`.

### 15/16-bpp input

The 15-bpp source is treated as RGB555 and the 16-bpp source as RGB565. The word-conversion paths are:

- RGB555 to RGB565: `((pixel & 0x7FE0) << 1) | (pixel & 0x001F)`.
- RGB565 to RGB555: `((pixel >> 1) & 0x7FE0) | (pixel & 0x001F)`.

When expanded to 24/32 bpp, RGB555 extracts `R=(pixel >> 7)&0xF8`, `G=(pixel >> 2)&0xF8`, `B=(pixel&0x1F)<<3`; RGB565 extracts `R=(pixel >> 8)&0xF8`, `G=(pixel >> 3)&0xFC`, `B=(pixel&0x1F)<<3`. The resulting bytes are BGR or BGR0.

### 24-bpp RGB input

The decoded source buffer contains RGB triplets. The ordinary, non-dithered conversions are:

- 15 bpp: RGB555, using the formula above.
- 16 bpp: RGB565, using the formula above.
- 32 bpp: BGR0 bytes, with the fourth byte set to zero.

A nonzero conversion option takes a separate path only for 24-bpp input converted to 15 or 16 bpp. Destination 15 calls `sub_00410890`; destination 16 calls `sub_00410CB0`. These are fixed-point scanline error-diffusion routines with alternating row direction. They allocate two working lines sized `(width * 3 + 6) * 4` bytes each and clamp accumulated channel values to `0..0xFF0`. Their exact neighbor-update weights and boundary handling are still not fully assigned, so this path is intentionally not approximated with an assumed Floyd–Steinberg implementation.

The 32-bpp-to-24-bpp path copies source bytes 0, 1, and 2 and skips byte 3. It does not reinterpret those three bytes as RGB; this path is a byte-preserving BGRX-to-BGR copy.

## 4. Readable C reconstruction

`spinwin_convert_surface_pixels` reconstructs every non-error-diffusion branch in the matrix, including the equal-depth path. It uses separate source/destination pixel pitches, validates row extents and arithmetic, writes little-endian 16-bit words explicitly, and preserves row padding. Its result enum is a diagnostic API for this standalone helper; it is not a return value recovered from the original void guest function.

For the special 24-to-15/16 conversion-option path, the helper returns `SPINWIN_SURFACE_CONVERT_ERROR_DIFFUSION_REQUIRED` without writing pixels. The original guest calls the two diffusion routines there; the standalone module does not yet implement them.

Build and run its test from `docs/analysis/manual_c`:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_convert.c spinwin_copy_rows.c \
  test_spinwin_surface_convert.c -o test_spinwin_surface_convert
./test_spinwin_surface_convert
```

The test covers the indexed palette conversions, 15/16-bpp conversion formulas, RGB24 conversions, 32-to-24 byte copy, independent row pitches, untouched padding, invalid inputs, and the explicit error-diffusion-required status. A sanitizer build also passes locally. These tests validate the isolated manual C reconstruction, not equivalence of the full game.

## 5. Remaining work

- Reconstruct `sub_00410890` and `sub_00410CB0` as readable C, including exact error-diffusion weights and edge handling.
- Trace the resource option at object offset `+0x18` back to its loader or caller before assigning it a user-facing name.
- The full `sub_0040C790` surface pipeline remains a combination of Lock, conversion/copy, auxiliary-rectangle mirroring, Unlock, and cleanup; it is not yet rewritten as one complete C function.
