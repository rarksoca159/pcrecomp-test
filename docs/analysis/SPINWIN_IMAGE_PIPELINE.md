# Spin & Win — image loading, transparency, and pixel operations

> Manual reconstruction from the supplied SpinWin.exe and its x86 instruction flow. This is not original source or Ghidra output. The companion C helpers are isolated experiments and are not linked into the Android build.

## 1. Image-loader dispatch: sub_0040C490

The resource image loader tries three format-specific probes, in order:

| Probe | Loader | Evidence |
|---|---|---|
| `sub_0040B950` | `sub_0040B9F0` | TestBMP / LoadBMP strings; checks the `BM` file signature and accepts 24-bpp input. |
| `sub_0040BB30` | `sub_0040BBB0` | TestILBM / LoadILBM strings; checks the IFF `FORM` and `ILBM` identifiers. |
| `sub_0040BEB0` | `sub_0040BF10` | TestGFX / LoadGFX strings; checks the GFX file signature value `0x47465831`. |

If none of the probes accepts the file, `sub_0040C490` reports `Can't load image '%s'` and returns failure. The probe functions open and close the file independently, then the matching loader opens it again to read the image.

The dispatch is strictly first-match. A successful BMP probe calls only the BMP loader; if that loader returns zero, the dispatcher still returns zero and does not try ILBM or GFX. The same rule applies to the ILBM and GFX branches. Only when all three probes reject the input does the error-formatting callback run, followed by the fatal cleanup callback.

The analysis-only C wrapper is `spinwin_dispatch_image_loader` in `manual_c/spinwin_image_loader.c`. It preserves both arguments passed through the original wrapper: the first is supplied to each probe and loader, while the second is forwarded only to the selected loader. Callback types deliberately keep the first argument opaque because its precise higher-level type is not assigned here. The wrapper does not implement or replace BMP, ILBM, or GFX parsing.

### BMP

- The probe checks the two-byte `BM` signature.
- It checks the bitmap bit-depth field and accepts 24-bpp data.
- The loader stores width at object offset `+0x04`, height at `+0x08), bit depth at `+0x0C), and bytes per pixel at `+0x10).
- It allocates a contiguous `width * height * 3` pixel buffer at `+0x20).
- During pixel loading, it reverses the three byte components and writes file rows into the opposite vertical order. This produces a top-down RGB buffer from the BMP's BGR/bottom-up pixel stream.

The exact handling of every possible BMP variant and row-padding combination is not assigned here; this is the specific path visible in this executable.

### IFF / ILBM

- The probe enables the big-endian read mode, checks `FORM`, then checks the `ILBM` form type.
- The loader walks IFF chunks and recognizes the bitmap header (`BMHD`), color map (`CMAP`), and image body (`BODY`).
- It reports distinct errors when the bitmap header, palette, or body is absent.
- The parsed width, height, bitplane depth, palette, and image data are stored in the common resource object.

The chunk reader handles byte order explicitly. Do not parse its 32-bit chunk lengths as host-endian values without reproducing the file reader's byte-order mode.

### GFX

The executable labels the paired handlers `TestGFX()` and `LoadGFX()`. The probe compares the four-byte file value `0x47465831`. The loader then reads a chunked structure, including these numeric chunk identifiers:

| 32-bit value | Observed role |
|---:|---|
| `0x494E464F` | Image information/header |
| `0x494D4745` | Image pixel buffer |
| `0x434D4150` | Palette |
| `0x4354424C` | Auxiliary rectangle/table records |
| `0x454E4446` | End marker |

These are the exact values compared by the PE; their displayed ASCII ordering depends on the file reader and should not be silently byte-swapped.

The loader reports separate errors for a missing information header, image buffer, or palette. The auxiliary records are 0x28 bytes each. The common object retains the record count at `+0x38` and the record-array pointer at `+0x40).

When an 8-bpp GFX image is loaded, the loader expands its palette indices into a 24-bpp, three-byte-per-pixel image buffer. It replaces the stored bit depth with 24 and the bytes-per-pixel value with 3. This is a real format conversion in the original executable, not an Android-side change.

## 2. Common image-resource fields used by these routines

The following fields are directly accessed by the loader and pixel routines:

| Object offset | Observed use |
|---|---|
| `+0x04` | Image width |
| `+0x08` | Image height |
| `+0x0C` | Current bits per pixel |
| `+0x10` | Bytes per pixel / byte stride for the current decoded pixels |
| `+0x1C` | First DirectDraw surface record |
| `+0x20` | CPU-side decoded pixel buffer |
| `+0x24` | CPU-side one-byte-per-pixel transparency mask |
| `+0x28` | Palette pointer (used by indexed images) |
| `+0x34` | Optional second DirectDraw surface record |
| `+0x38` | Auxiliary rectangle-record count |
| `+0x40` | Pointer to 0x28-byte auxiliary rectangle records |

The resource object is 0x48 bytes. This list names only fields whose uses are visible in the paths above; other fields remain only partially understood. A font resource uses the count and record-pointer pair at `+0x38` / `+0x40` as its glyph table; see [Bitmap-font text rendering](SPINWIN_TEXT_RENDERING.md) for that interpretation. A font resource uses the count and record-pointer pair at `+0x38` / `+0x40` as its glyph table; see [Bitmap-font text rendering](SPINWIN_TEXT_RENDERING.md) for that interpretation.

## 3. Magenta transparency mask: sub_0040C9C0

The routine allocates `width * height` bytes at object offset `+0x24` when no mask buffer exists. It writes one byte for each pixel:

- `0` means transparent.
- `0xFF` means opaque.
- The transparent color is exact magenta (`R=255, G=0, B=255`) or its packed/indexed equivalent.

Per-depth behavior:

- **8 bpp:** scans palette entries 0 through 254 for exact magenta. A later matching palette entry replaces an earlier one. If none matches, the key index remains zero. The source index equal to the selected key becomes transparent.
- **16 bpp:** compares each little-endian source word against a pre-packed transparent color generated by the executable's pixel-format helpers.
- **24 bpp:** compares the three source bytes to `FF 00 FF`.
- Other depths are not processed by this routine.

The 16-bpp helper is kept parameterized in the manual C reconstruction: it accepts the already-packed 16-bit key instead of guessing the exact device-mask conversion for every DirectDraw pixel format. The lower-level color packer `sub_00410200` is also reconstructed as `spinwin_pack_rgb_for_depth`: it packs 15-bpp as RGB555, 16-bpp as RGB565, 24/32-bpp as `0xRRGGBB`, returns `0x80` for other depths from 8 through 32, and returns zero outside that range.

## 4. Horizontal mirroring: sub_0040C5F0

This helper mirrors pixels within each row; it does not rotate or vertically flip the image.

It supports:

- 15- and 16-bpp pixels as two-byte values;
- 24-bpp pixels as three-byte values;
- 32-bpp pixels as four-byte values.

For each row it swaps the leftmost and rightmost pixel, then moves inward for half the width. It advances by the supplied row stride and repeats for the requested height.

`sub_0040C790` locks the primary surface, converts the resource pixels, and unlocks it. It then independently locks the optional secondary surface, performs the same conversion, mirrors each unflagged auxiliary rectangle, and unlocks. The auxiliary records are 0x28 bytes, with the skip flag at +0x24. The mirror pointer is offset by `(y * surface_pitch_pixels + x) * bytes_per_pixel`, and the full surface pitch is passed as the mirror row stride.

The stack arguments show that the converter source pitch is the resource width, the destination pitch is queried separately for each surface, and the value at resource +0x18 is the conversion option forwarded to `sub_004102B0`. The analysis-only module `spinwin_surface_upload.c` now reconstructs this coordinator using the existing Lock/pitch/Unlock, conversion, and mirror helpers. It remains separate from the Android runtime.

## 5. Readable C experiments

The analysis-only module `spinwin_pixel_ops.c` contains three isolated reconstructions:

- `spinwin_pack_rgb_for_depth` — reproduces the PE's 15/16/24/32-bpp RGB packing and fallback return values.
- `spinwin_mirror_rect_horizontal` — mirrors rectangles for 15/16/24/32-bpp data while respecting a caller-provided pixel stride.
- `spinwin_build_magenta_transparency_mask` — builds the 8/16/24-bpp magenta mask, including the 8-bpp palette scan's 255-entry limit and last-match behavior.

Build the test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_pixel_ops.c test_spinwin_pixel_ops.c \
  -o test_spinwin_pixel_ops
./test_spinwin_pixel_ops
~~~

The code validates the isolated pixel operations only. It does not parse BMP, ILBM, or GFX files and does not call DirectDraw.

The separate `spinwin_image_loader.c` test validates only the dispatch order and error path. Build it from `docs/analysis/manual_c` with:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_loader.c test_spinwin_image_loader.c \
  -o test_spinwin_image_loader
./test_spinwin_image_loader
~~~

See [DirectDraw pixel conversion](SPINWIN_PIXEL_CONVERSION.md) for the full recovered conversion matrix and the special serpentine error-diffusion paths.

## 6. Integration boundary and remaining work

- The Android runtime still uses the generated instruction-level recomp. The readable pixel helpers are not included in that build.
- The BMP/ILBM/GFX loaders have not been replaced with new C parsers.
- `spinwin_convert_surface_pixels` reconstructs the same-depth path and every ordinary conversion pair in `sub_004102B0`. Its option-controlled branch calls the readable C reconstruction of `sub_00410890` and `sub_00410CB0`, including their alternating scan direction and 5/16, 3/16, 5/16, 3/16 kernel.
- The exact mapping for all ILBM compression variants and every GFX chunk flag is not claimed complete.
