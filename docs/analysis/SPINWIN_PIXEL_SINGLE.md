# Spin & Win — single-pixel conversion wrapper

Recovered from `SpinWin.exe` at `sub_004110D0` (VA `0x004110D0`).

## Arguments

The function uses the cdecl convention and has four arguments:

| Position | Meaning |
|---:|---|
| 1 | Destination bits per pixel |
| 2 | Source pixel value, passed as a 32-bit stack word |
| 3 | Source bits per pixel |
| 4 | RGB palette pointer for indexed 8-bpp input |

The wrapper treats the address of argument 2 as a one-pixel source buffer. It creates a zero-initialized 32-bit destination word and calls `sub_004102B0` with destination pitch, source pitch, width, and height all set to one. The palette pointer is forwarded unchanged, and the dispatch option is zero, so this wrapper uses the ordinary non-dithered conversion path.

## Recovered behavior

The destination word contains the converted pixel in the low bytes, with any unwritten high bytes remaining zero. The supported conversions are exactly those of `sub_004102B0`: same-depth copy for 8/15/16/24/32 bpp, palette expansion from 8 bpp, RGB555/RGB565 conversions, RGB24 to 15/16/32 bpp, and 32-to-24 byte copy. Unsupported format pairs leave the zero-initialized result unchanged.

The replacement in `spinwin_pixel_convert_one_entry.c` uses the same portable conversion engine as the ten-argument dispatcher. It validates the four argument words and the palette range before reading guest memory, returns the little-endian destination dword in EAX, and preserves the original `ADD ESP, 0x2C; RET` flag/stack behavior at the guest boundary.

## Validation notes

The shared pixel engine has dedicated tests for palette expansion, 15/16-bit conversion, 24/32-bit conversion, equal-depth copies, unsupported pairs, independent pitches, and untouched row padding. The Android HLE target compiles the single-pixel replacement together with that engine. Android device output has not yet been tested.
