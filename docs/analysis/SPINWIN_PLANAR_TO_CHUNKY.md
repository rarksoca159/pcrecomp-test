# Spin & Win — planar-to-chunky image conversion

Reconstructed from `SpinWin.exe` at `sub_00411110` (VA `0x00411110`).

## Stack arguments

The original function uses these cdecl stack values:

| Stack position | Recovered use |
|---:|---|
| argument 1 | Not read by this routine |
| argument 2 | Source planar byte buffer |
| argument 3 | Plane count |
| argument 4 | Not read by this routine |
| argument 5 | Image width in pixels |
| argument 6 | Image height in rows |

The function allocates its result by calling `sub_004101A0`. It returns that guest pointer in EAX. The allocation size is:

`(width * height + 16) * ceil(plane_count / 8)`

The extra 16 pixels are part of the original allocation and cover the final 8-pixel conversion group's overhang.

## Pixel extraction

The converter processes source planes in groups of eight. One output byte is produced per group, so a chunky pixel occupies `ceil(plane_count / 8)` bytes. Group zero is stored first.

For each source byte, pixels are visited most-significant bit first. The bit from plane zero becomes bit zero of the output index; plane one becomes bit one, through plane seven becoming bit seven. Further groups produce subsequent bytes of the same chunky pixel.

The source byte count per plane row is `ceil(width / 8)`. A source row contains `ceil(plane_count / 8) * 8` plane slots, grouped by eight, followed by the next image row. The destination's logical row pitch is `width * ceil(plane_count / 8)` bytes. As in the PE, the conversion walks complete 8-pixel groups; the final partial group may write into the allocated 16-pixel guard tail, and later rows overwrite the preceding row's overhang.

## Live C replacement

- `spinwin_planar_to_chunky.c/.h` implement the checked bit extraction and size calculations.
- `spinwin_planar_to_chunky_entry.c` replaces the guest entry, uses the original guest allocator at `0x004101A0`, validates source and destination guest ranges, and preserves the cdecl return convention.
- The generated body in `recomp_0000_part08.c` is replaced by a marker so the HLE entry is the single implementation.
- Android CMake compiles the helper and entry.

The HLE entry preserves EBX, EBP, ESI and EDI. Its epilogue models the original `ADD ESP, 0x50; RET`, including the resulting arithmetic flags.

## Tests

The strict-C11 helper tests cover 2-plane and 8-plane indices, partial final source bytes, multiple 8-plane output groups, the 16-pixel guard area, null/short buffers, zero dimensions and invalid signed dimensions. The guest-entry tests additionally check the allocator request, returned EAX pointer, register preservation, cdecl stack cleanup, final flags and rejection of unmapped source memory.

Android device rendering has not yet been tested.
