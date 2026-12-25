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

The analysis-only C wrapper is `spinwin_dispatch_image_loader` in `manual_c/spinwin_image_loader.c`. It preserves both arguments passed through the original wrapper: the first is supplied to each probe and loader, while the second is forwarded only to the selected loader. Callback types deliberately keep the first argument opaque because its precise higher-level type is not assigned here. The integrated adapter is described below; neither wrapper is part of the Android runtime.

### Shared binary stream layer: `sub_0040FB60` / `sub_0040FB80`

The three format readers use a shared stream wrapper rather than calling OS file functions at each read site:

- `sub_0040FB60` stores the caller's byte-order selector at `0x008ED57C` and calls `sub_004147CB` with the filename and mode string.
- `sub_004147CB` supplies the CRT file-sharing selector `0x40` (`_SH_DENYNO`) to `sub_004147AB`. The latter obtains a stream object through `sub_004165FC` and passes the filename, mode string, sharing selector, and stream object to the mode parser at `sub_0041648C`, which calls `sub_0041A756`. The `0x40` here is not a buffer-size argument.
- The format readers pass the mode string at `0x004236AC`; the observed calls use the same read-mode string. BMP and GFX select byte-order mode 0, while ILBM selects mode 1.
- `sub_0040FB80` closes/releases the selected stream. The file-backed path uses the stream cleanup helper at `sub_00414755`; the special in-memory sentinel path has separate buffer cleanup.

The shared read wrappers are:

| Guest helper | Recovered behavior |
|---|---|
| `sub_0040FEF0` | Read one byte; no byte-order conversion |
| `sub_0040FF30` | Read one 16-bit value; swap bytes in mode 1 |
| `sub_0040FC50` | Read one 32-bit value; reverse byte order in mode 1 |
| `sub_0040FD00` | Read a raw x86 DWORD without applying the numeric byte-order mode |
| `sub_0040FE90` | Read a byte block |
| `sub_004100F0` / `sub_00410110` / `sub_00410140` | Advance the stream by 1 / 2 / 4 bytes |
| `sub_00410170` | Advance the stream by a caller-supplied byte count |

The shared read primitive `sub_00414D74` receives destination, element count, element size, and stream object. It uses the stream's buffered state where available and falls back to its lower-level read path when needed. The exact CRT/OS implementation behind the lower-level helpers is not replaced by the manual C code.

#### Win32 file API boundary

The project import map and generated `import-stubs.c` identify the OS calls used by the buffered file stream:

| IAT address | Imported API | Observed caller |
|---|---|---|
| `0x0041D050` | `CreateFileA` | `sub_0041A756`, which translates the mode-parser result into a seven-argument file-open call |
| `0x0041D09C` | `ReadFile` | `sub_00417972`, the low-level stream read routine |
| `0x0041D094` | `SetFilePointer` | `sub_00418052`, the stream seek routine |
| `0x0041D0A4` | `CloseHandle` | `sub_004162A1`, reached by stream cleanup |
| `0x0041D0A8` | `GetLastError` | Error paths for file read, seek, and close |
| `0x0041D05C` | `GetFileType` | Called after a successful open to classify the returned handle |
| `0x0041D054` | `FlushFileBuffers` | Present in the import table; used by the separate flush path |

The table is grounded by both `pe-analysis.json`’s IAT map and the generated bridge declarations. The call chain is:

1. `sub_004147CB` passes the CRT sharing selector `0x40` to `sub_004147AB`.
2. `sub_004147AB` obtains a stream-state object through `sub_004165FC` and calls `sub_0041648C` with the filename, mode string, sharing selector, and object pointer.
3. `sub_0041648C` reads the C mode string and calls `sub_0041A756`.
4. `sub_0041A756` invokes `CreateFileA`, then uses `GetFileType` and `GetLastError` on its handle path.
5. `sub_00414D74` coordinates typed/block reads, copying already-buffered data first and requesting additional data through `sub_00417972` when needed.
6. `sub_00417972` calls `ReadFile`; `sub_00418052` calls `SetFilePointer`; `sub_00414755` releases the buffered stream and its underlying handle through the close helpers. The descriptor table and low-level translation details are documented in [Win32 descriptor and stream I/O](SPINWIN_STREAM_IO.md).

The readable module `spinwin_win32_file_backend.c` exposes an injectable API table for those confirmed imports and binds it to the existing image-resource whole-file callback. It queries the file length, rewinds, reads in bounded blocks, and closes the handle. It clears the host thread's last-error value before `SetFilePointer` so a valid `0xFFFFFFFF` result can be distinguished from a failed seek; this uses a host-side `set_last_error` callback, not an additional PE import. This is deliberately a bridge for the already-decoded whole-file modules, not a reimplementation of the PE’s buffered `FILE` object. The parser at `0x0041648C` recognizes the standard `r`, `w`, and `a` open modes and the `+` read/write modifier. Its image-stream wrapper supplies the CRT share selector `0x40`; the lower-level opener `sub_0041A756` converts that selector to Win32 share mode `3` (`FILE_SHARE_READ | FILE_SHARE_WRITE`). The recovered access and creation-disposition mapping is:

| C mode | `dwDesiredAccess` | `dwCreationDisposition` |
|---|---:|---:|
| `r` | `GENERIC_READ` (`0x80000000`) | `OPEN_EXISTING` (`3`) |
| `w` | `GENERIC_WRITE` (`0x40000000`) | `CREATE_ALWAYS` (`2`) |
| `a` | `GENERIC_WRITE` (`0x40000000`) | `OPEN_ALWAYS` (`4`) |
| `r+` | `GENERIC_READ | GENERIC_WRITE` (`0xC0000000`) | `OPEN_EXISTING` (`3`) |
| `w+` | `GENERIC_READ | GENERIC_WRITE` (`0xC0000000`) | `CREATE_ALWAYS` (`2`) |
| `a+` | `GENERIC_READ | GENERIC_WRITE` (`0xC0000000`) | `OPEN_ALWAYS` (`4`) |

For the image pipeline's read-mode string at `0x004236AC`, the leading `r` therefore yields `GENERIC_READ` and `OPEN_EXISTING`. The `0x40` share selector yields share mode `3`. The call also passes a 12-byte `SECURITY_ATTRIBUTES` with a null security descriptor and `bInheritHandle = TRUE`; `dwFlagsAndAttributes` is `FILE_ATTRIBUTE_NORMAL` (`0x80`) on this ordinary read path, and the template handle is null. The parser's `b`/`t` suffix state is stored separately from the low access/disposition bits, so the exact suffix byte at `0x004236AC` is still not established by the checked-in PE metadata. The helper `spinwin_win32_file_open_options_for_read` packages the recovered Win32 settings; other modes remain configurable.
The prior interpretation of the `0x40` argument at `sub_004147CB` as a 64-byte buffer request was incorrect; the call trace shows it is passed as the CRT sharing selector and converted to `FILE_SHARE_READ | FILE_SHARE_WRITE`. The size and allocation details of the separate stream buffer are not inferred from that argument.

The executable also uses the special stream handle `0x00101010` for an in-memory source. That path reads from the buffer at `0x008ED574`, advances the byte cursor at `0x008ED594`, and applies the same endian selector at `0x008ED57C` to numeric reads. The analysis-only module `spinwin_memory_stream.c` reconstructs this memory-backed path, including the raw-DWORD distinction and byte/word/DWORD/block skips. It adds bounds checks and is not used as a replacement for the file-backed stream object.

### BMP: sub_0040B950 / sub_0040B9F0

**Probe (sub_0040B950)**

- Opens the file, reads the first WORD and compares it with 0x4D42 (BM).
- Skips six DWORDs from file offset 2, skips the two-byte planes field, then reads the bit-depth WORD at offset 28.
- Accepts only 24 bpp, closes the file, and returns a nonzero result only when both the signature and bit depth match.
- The probe does not validate compression, dimensions, DIB-header size, or the declared pixel-data offset.

**Loader (sub_0040B9F0)**

- Reopens the file and reads the fixed 40-byte BITMAPINFOHEADER layout. After the two-byte signature, it consumes four DWORDs, reads width and height, skips planes, reads bit depth, then skips six more DWORDs.
- Pixel data therefore starts at the fixed file offset 54. The loader does not use the bfOffBits value it already read, and does not account for extended DIB headers.
- It calculates bytes_per_pixel = (bits_per_pixel + 7) / 8; the accepted 24-bpp path therefore allocates width * height * 3 bytes and stores width at object +0x04, height at +0x08, bit depth at +0x0C, bytes per pixel at +0x10, and the decoded buffer at +0x20.
- It consumes exactly three input bytes for every pixel, with no row-alignment/padding skip. Source bytes are B,G,R and destination bytes are R,G,B.
- Input rows are written in reverse vertical order: source row zero is placed at destination row height - 1. The resulting buffer is top-down RGB24.
- The loader does not check the compression field or handle alternate BMP pixel encodings. The 24-bpp probe is the only format gate.

The analysis-only reconstruction is spinwin_probe_bmp24 / spinwin_load_bmp24 in manual_c/spinwin_bmp.c. It adds host-side bounds and integer-overflow checks while retaining the original fixed offset, BGR-to-RGB conversion, vertical flip, and lack of row-padding handling. It returns explicit diagnostic enum values rather than the guest routine's original 32-bit return value, and it is not connected to the Android loader.

### IFF / ILBM: sub_0040BB30 / sub_0040BBB0

**Probe (sub_0040BB30)**

- Opens the stream with the big-endian read mode.
- Reads the first four bytes and compares them with FORM.
- Skips the four-byte FORM length, reads the next four bytes, and compares them with ILBM.
- Closes the probe stream and returns true only when both identifiers match. It does not inspect the chunks.

**Loader (sub_0040BBB0)**

- Reopens the stream in big-endian mode, consumes the FORM ID and length, then consumes the ILBM form type. The chunk walk begins after the 12-byte FORM header.
- Checks that the remaining form data can contain at least an eight-byte chunk header. Each chunk has a big-endian four-byte ID and four-byte length.
- Recognizes BMHD, CMAP, and BODY. Unknown chunks are skipped by their declared length.
- Adds one byte after an odd-length chunk. This is the IFF word-alignment byte and is included when advancing through the enclosing FORM length.
- Reads the 20-byte BMHD fields used by the game: signed 16-bit width and height, the plane count byte, and the compression byte. The x/y origin, masking byte, transparent-color word, aspect bytes, page width, and page height are consumed but not used by the image decode path described here.
- Allocates a 768-byte color-map buffer and reads the CMAP chunk into it. The source resource stores the resulting palette pointer at +0x28.
- Allocates and reads the BODY chunk into a temporary source buffer.
- The image decode path rounds the pixel width up to a 16-pixel boundary. Each bitplane scanline therefore occupies ((width + 15) / 16) * 2 bytes, including its 16-bit row padding.
- The decompression helper sub_004113C0 fills the expected planar output buffer. A control byte below 0x80 copies control + 1 literal bytes. A control byte at or above 0x80 repeats the following byte 257 - control times. This is the exact count calculation visible in this executable; notably, 0x80 is treated as a 129-byte repeat, not as the no-op used by standard ByteRun1 implementations.
- The planar-to-chunky pass combines the bitplanes into one byte per pixel. For the indexed path recovered here, the resulting resource stores plane count at +0x0C, one byte per pixel at +0x10, chunky palette indices at +0x20, and the CMAP pointer at +0x28.

The analysis-only reconstruction is spinwin_probe_ilbm / spinwin_load_ilbm in manual_c/spinwin_ilbm.c. It handles the 1..8-plane indexed path, compression modes 0 and 1, unknown chunks, and odd-byte alignment. It adds strict file bounds, dimension and allocation checks, rejects duplicate BMHD/CMAP/BODY chunks, and rejects palettes larger than 768 bytes. These are host-safety restrictions around the recovered path, not claims that the original loader validated every malformed input. The C module produces chunky palette indices and a separate 768-byte palette; it is analysis-only and is not wired into Android.

### GFX: sub_0040BEB0 / sub_0040BF10

**Probe (sub_0040BEB0)**

- Opens the input in the default little-endian mode and reads one DWORD.
- Compares that numeric DWORD with `0x47465831`.
- Because the stream read is little-endian, the four file bytes corresponding to that value are `31 58 46 47`. Do not interpret the numeric compare as a big-endian ASCII tag.
- Closes the probe stream and returns true only when the value matches.

**Loader (sub_0040BF10)**

- Reopens the file in little-endian mode, skips the four-byte magic DWORD, then reads successive chunk headers as a little-endian DWORD ID followed by a little-endian DWORD length.
- `INFO` (`0x494E464F`): consumes eight DWORD-sized values (32 bytes total). The first DWORD is width (stored at resource `+0x04`), the second is height (`+0x08`), the third is source bits per pixel (`+0x0C`), and the fourth is copied to resource `+0x2C` (its meaning remains unknown). The fifth DWORD is read and discarded by this path. The sixth DWORD controls the guest's CMAP allocation size as `count * 0x300` and participates in the 8-bpp conversion path, so it is exposed as the palette-bank count. The final two DWORDs are skipped. The C parser keeps all 32 raw bytes and also exposes these observed values in `SpinWinGfxInfo`; the discarded and skipped DWORDs are retained there for inspection without assigning them further meaning.
- `IMGE` (`0x494D4745`): allocates a buffer of the declared chunk length and reads that many image bytes.
- `CMAP` (`0x434D4150`): reads a fixed `0x300` (768-byte) palette block for each occurrence. The INFO metadata controls the expected palette-bank allocation in the guest. The companion parser represents each 768-byte block as one palette bank and validates that each block has that size.
- `CTBL` (`0x4354424C`): reads a DWORD record count, allocates `count * 0x28` bytes, and consumes ten DWORDs per record. The resource stores the count at `+0x38` and the record pointer at `+0x40`. The C parser preserves all ten DWORDs without assigning unproven meanings to the individual fields.
- `ENDF` (`0x454E4446`): skips the declared payload length, closes the stream, and proceeds to final validation.
- Unknown chunk IDs are skipped by the declared length.

The IDs above are the numeric DWORD values compared by the PE after little-endian reading. Their on-disk byte sequences are the little-endian encodings of those values (for example, the INFO ID appears as `4F 46 4E 49`). This is why their byte order looks reversed if viewed as ordinary ASCII text.

After the chunks are read, the original loader populates the common image resource with width, height, source bit depth, the INFO DWORD copied to `+0x2C`, decoded image data, palette data, and the optional auxiliary table. The palette-bank count from INFO controls the size of the guest's palette allocation; the standalone parser records this count but deliberately does not reject a file merely because the number of CMAP chunks differs. For the 8-bpp path, it allocates an RGB24 buffer and expands indexed bytes into three RGB bytes inside the CTBL-described rectangles. The first four DWORDs of each record are used as x, y, width, and height; the loop walks the corresponding source rectangle and writes palette triples into the matching destination positions. The allocation is zero-initialized, so positions outside those rectangles remain zero. The code keeps a bank counter initialized to zero, shifts it left by eight bits before each rectangle's pixel loop, and increments it once after each CTBL record. Therefore CTBL record i uses CMAP bank i; even a record skipped for non-positive width/height consumes its position in that sequence.

The partial analysis-only reconstruction is `spinwin_probe_gfx` / `spinwin_load_gfx_chunks` in `manual_c/spinwin_gfx.c`. It parses the little-endian magic and chunk stream, preserves the 32-byte INFO block, extracts IMGE bytes, accumulates 768-byte CMAP banks, reads CTBL as a count plus 0x28-byte records, and skips unknown chunks until ENDF. It validates chunk lengths and allocation sizes.

A separate pixel-operation reconstruction, `spinwin_gfx_expand_indexed_rects` in `manual_c/spinwin_gfx_expand.c`, applies the rectangle loop to a supplied width/height. It treats the first four CTBL DWORDs as signed x, y, width, and height, selects palette bank i for CTBL record i, converts indexed source pixels to RGB24, and leaves non-rectangle pixels zero. This helper does not free/replace the indexed buffer or complete the full guest resource setup.

The composed `spinwin_load_gfx_image` API in `manual_c/spinwin_gfx_image.c` now reconstructs both finalization branches in `sub_0040BF10`:

- **8 bpp:** the loader requires a nonzero INFO palette-bank count, checks that the parsed CMAP count matches it, allocates a zero-filled RGB24 buffer, and expands the CTBL-described rectangles. The original indexed IMGE data, palette banks, and CTBL records remain available in the parsed `chunks` member.
- **Other source depths:** the loader preserves the raw IMGE bytes as the image's pixel buffer. It keeps the INFO bit depth and sets bytes per pixel to `(bits_per_pixel + 7) / 8`. In this branch `pixels` aliases `chunks.image_data`, so the destructor releases the source allocation only once. The executable's finalization condition also requires a nonzero INFO palette count when the source depth is 8 or less; depths above 8 can pass through with no CMAP chunks.

The standalone test checks RGB24 expansion, 16-bpp pass-through with and without CMAP, the sub-8-bpp pass-through metadata, 8-bpp palette-count failures, invalid rectangles, and cleanup. This remains analysis-only and is not integrated into Android.

The common-resource transfer adapters are in `manual_c/spinwin_image_resource_loaders.c`. `spinwin_image_resource_take_bmp`, `spinwin_image_resource_take_ilbm`, and `spinwin_image_resource_take_gfx` consume successful decoder results and move their owned buffers into the corresponding common fields: pixels at `+0x20), palette at `+0x28), GFX metadata at `+0x2C), and auxiliary records at `+0x38)/`+0x40`. ILBM copies its inline decoded palette into the heap-owned palette block expected by the common resource. GFX 8-bpp transfers the expanded RGB24 buffer and frees the temporary indexed IMGE allocation; other depths transfer the original IMGE allocation itself. These adapters require only that the image-owned payload fields be empty; they preserve an already-registered resource's name at `+0x00`, refresh mark at `+0x14`, and conversion option at `+0x18`. They leave the source result and destination unchanged on validation failure.

The integrated readable loader is `spinwin_load_image_resource_data` in `manual_c/spinwin_image_resource_dispatch.c`. It connects the BMP24, ILBM, and GFX probes to their real decoders and the corresponding transfer adapters, preserving the original probe order and no-fallback behavior after a format has been selected. `spinwin_load_image_resource_path` wraps it in an injectable read/release file backend, while `spinwin_image_resource_load_callback` has the exact callback shape needed by `spinwin_register_image_resource` and `spinwin_finish_image_resource_refresh`. The host file backend remains a platform boundary: this code does not assume a particular filesystem or Android asset API. The original opens a buffered stream and performs typed reads through the helpers above; the host adapter reads the entire file into memory before invoking the bounded decoders, so it reproduces format dispatch and decoded-resource ownership rather than the original incremental I/O pattern. These are analysis-only modules; the Android runtime still uses the generated recomp path.

## 2. Common image-resource fields used by these routines

The following fields are directly accessed by the loader and pixel routines:

| Object offset | Observed use |
|---|---|
| `+0x00` | Owned allocation released during resource cleanup; exact role not assigned here |
| `+0x04` | Image width |
| `+0x08` | Image height |
| `+0x0C` | Current bits per pixel |
| `+0x10` | Bytes per pixel / byte stride for the current decoded pixels |
| `+0x14` | Resource-refresh mark: `0xFFFFFFFF` marks a resource stale at refresh start; use during refresh clears it to zero |
| `+0x18` | Pixel-conversion option; forwarded unchanged to `sub_004102B0` during surface uploads |
| `+0x1C` | First DirectDraw surface record |
| `+0x20` | CPU-side decoded pixel buffer |
| `+0x24` | CPU-side one-byte-per-pixel transparency mask |
| `+0x28` | Palette pointer (used by indexed images) |
| `+0x2C` | Fourth INFO DWORD for GFX; semantics remain unknown |
| `+0x34` | Optional second DirectDraw surface record |
| `+0x38` | Auxiliary rectangle-record count |
| `+0x40` | Pointer to 0x28-byte auxiliary rectangle records |
| `+0x44` | Additional heap-owned pointer; destructor frees it, meaning not yet known |


The resource object is 0x48 bytes. This list names only fields whose uses are visible in the paths above; other fields remain only partially understood. A font resource uses the count and record-pointer pair at `+0x38` / `+0x40` as its glyph table; see [Bitmap-font text rendering](SPINWIN_TEXT_RENDERING.md) for that interpretation.

### Common resource cleanup: sub_0040C400

The destructor visits the resource fields in this order:

1. Frees the allocation at `+0x00`, when non-null.
2. Releases the primary surface record at `+0x1C`, then the optional secondary record at `+0x34`. The helper `sub_0040DC60` calls the COM `Release` method through the interface pointer at surface-record `+0x10`, then clears surface-record `+0x10` and `+0x00`. The shared surface-record storage is not freed here.
3. Frees the CPU pixel buffer at `+0x20`, transparency mask at `+0x24`, palette at `+0x28`, auxiliary records at `+0x40`, and the additional allocation at `+0x44`, when present.
4. Clears the complete 0x48-byte resource object (18 DWORDs).

The object at the resource pointer is not freed by `sub_0040C400`. The registry cleanup path `sub_0040CB20` calls this destructor, frees the top-level object allocation, and clears the registry slot. The readable host adaptation is `spinwin_image_resource_destroy` in `manual_c/spinwin_image_resource.c`; it takes a callback for the COM release operation and refuses to destroy an object containing surface records when no callback is supplied. Its struct is a logical host-side map, not a packed overlay on guest memory.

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

The 16-bpp helper is kept parameterized in the low-level pixel operation: the resource adapter supplies the PE's packed RGB565 magenta key (`0xF81F`) from `spinwin_pack_rgb_for_depth`. The lower-level color packer `sub_00410200` is reconstructed as `spinwin_pack_rgb_for_depth`: it packs 15-bpp as RGB555, 16-bpp as RGB565, 24/32-bpp as `0xRRGGBB`, returns `0x80` for other depths from 8 through 32, and returns zero outside that range.

`spinwin_build_image_resource_mask` in `manual_c/spinwin_image_resource_mask.c` adapts this pixel helper to `SpinWinImageResource`: it allocates `+0x24` only when absent, reads pixels from `+0x20` and the indexed palette from `+0x28`, and regenerates an existing mask in place. Its callback-compatible entry point, `spinwin_build_image_resource_mask_callback`, can be passed directly as the `build_mask` callback to `spinwin_finish_image_resource_refresh`. The original allocates before branching on depth; for unsupported depths or an 8-bpp resource with no palette, it leaves the allocated mask bytes untouched. The adapter reports those as explicit no-op results and treats them as successful callback outcomes. Host-side invalid dimensions, missing source pixels, and allocation failure are reported separately.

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

The separate `spinwin_bmp.c` module reconstructs the 24-bpp BMP probe and image reader. Its test includes a deliberately padded 1-pixel-wide BMP row to demonstrate that the original reader consumes the padding byte as pixel data for the following row.

The separate `spinwin_ilbm.c` module reconstructs the bounded 1..8-plane indexed ILBM path. Its standalone test exercises a big-endian FORM, BMHD/CMAP/BODY chunks, an odd-sized unknown chunk with its alignment byte, raw planar data, and the loader's ByteRun-style literal/repeat controls.

The separate `spinwin_gfx.c` module provides a partial little-endian GFX chunk parser. It preserves the 32 INFO bytes and exposes the recovered width, height, source bit depth, +0x2C metadata, consumed-but-discarded DWORD, palette-bank count, and two skipped DWORDs. It also reads IMGE bytes, appends fixed-size CMAP palette banks, preserves ten-DWORD CTBL records, skips unknown chunks, and stops at ENDF. The test checks the INFO field offsets and values, chunk structure, repeated banks, and malformed lengths; it does not test the original later 8-bpp RGB expansion.

The separate `spinwin_gfx_expand.c` helper models the later indexed-to-RGB24 rectangle copy, with the palette-bank index passed explicitly. Its test covers rectangle coordinate interpretation, palette lookup, skipped non-positive extents, bounds rejection, and zero-filled pixels outside the listed regions.

Build the test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_pixel_ops.c test_spinwin_pixel_ops.c \
  -o test_spinwin_pixel_ops
./test_spinwin_pixel_ops
~~~

The pixel-operation tests validate only those isolated helpers and do not call DirectDraw.

Build the common image-resource mask adapter test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_pixel_ops.c spinwin_image_resource_mask.c \
  test_spinwin_image_resource_mask.c \
  -o test_spinwin_image_resource_mask
./test_spinwin_image_resource_mask
~~~

Build the integrated image-resource dispatch test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_bmp.c spinwin_ilbm.c spinwin_gfx.c \
  spinwin_gfx_expand.c spinwin_gfx_image.c \
  spinwin_image_loader.c spinwin_image_resource.c \
  spinwin_image_resource_loaders.c \
  spinwin_image_resource_dispatch.c \
  test_spinwin_image_resource_dispatch.c \
  -o test_spinwin_image_resource_dispatch
./test_spinwin_image_resource_dispatch
~~~

Build the BMP probe/loader test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \\
  spinwin_bmp.c test_spinwin_bmp.c \\
  -o test_spinwin_bmp
./test_spinwin_bmp
~~~

The BMP test validates the reconstructed path, not all BMP variants. The actual file-format path is deliberately narrow: fixed 54-byte header, 24 bpp only, ignored bfOffBits, and no per-row padding skip.

Build the ILBM test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_ilbm.c test_spinwin_ilbm.c \
  -o test_spinwin_ilbm
./test_spinwin_ilbm
~~~

The ILBM test covers the supported indexed decode path, not every ILBM extension. It deliberately tests the PE's repeat-count rule for control byte 0x80 separately from standard ByteRun1 behavior.

Build the partial GFX chunk-parser test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_gfx.c test_spinwin_gfx.c \
  -o test_spinwin_gfx
./test_spinwin_gfx
~~~

The GFX module parses the chunk/data layer only. It decodes the observed INFO fields, but does not construct the complete guest resource or perform the game's palette-bank and CTBL-driven pixel expansion.

Build the GFX rectangle-expansion test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_gfx_expand.c test_spinwin_gfx_expand.c \
  -o test_spinwin_gfx_expand
./test_spinwin_gfx_expand
~~~

This test checks the isolated rectangle pixel operation and the recovered one-bank-per-CTBL-record sequence. It does not reconstruct the resource's full INFO metadata or wire this operation into the guest loader.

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
- The Android runtime still uses the generated instruction-level BMP/ILBM/GFX loaders. BMP and the 1..8-plane indexed ILBM path have analysis-only readable C reconstructions. GFX has a chunk parser, an indexed-rectangle pixel helper, and a composed analysis-only loader for the recovered 8-bpp-to-RGB24 path. Other GFX source depths and full Android integration remain unfinished.
- `spinwin_convert_surface_pixels` reconstructs the same-depth path and every ordinary conversion pair in `sub_004102B0`. Its option-controlled branch calls the readable C reconstruction of `sub_00410890` and `sub_00410CB0`, including their alternating scan direction and 5/16, 3/16, 5/16, 3/16 kernel.
- The exact mapping for all ILBM compression variants and every GFX chunk flag is not claimed complete.
