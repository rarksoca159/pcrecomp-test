# Spin & Win — bitmap-font text measurement and drawing

> Manual reconstruction from the original PE's x86 instructions. These notes are not original source or Ghidra output. The companion C modules are analysis-only and are not linked into the Android build.

## 1. String width: sub_004121B0

This helper measures a NUL-terminated byte string using a glyph-record table stored in a 0x48-byte image/resource object.

| Input | Observed meaning |
|---|---|
| Argument 1 | Text pointer |
| Argument 2 | Font/image resource object |
| Argument 3 | Character base |
| Argument 4 | Extra letter spacing |

The resource fields used are:

- `+0x38`: number of glyph records.
- `+0x40`: pointer to the glyph-record array.

Each glyph record is 0x28 bytes. The measured advance is the DWORD at record offset `+0x18`. For each input byte the function computes:

`glyph_index = signed_character_byte + character_base - 0x20`

If the result is negative or greater than or equal to the glyph count, the character is ignored. Otherwise, the routine adds the record's advance width plus the supplied letter spacing. Spacing is therefore applied only to characters that resolve to a valid glyph. The total accumulates in a 32-bit x86 register and wraps on overflow.

The input byte is sign-extended by the machine code. Bytes with the high bit set are negative and normally fail the glyph-index lower-bound check; this is not a Unicode text renderer.

The menu/game code commonly supplies character base `0x24`, shifting the glyph lookup index by four relative to the base-`0x20` case. The separate 2× Prize progress-timer callsite (`sub_00402810`) supplies character base `0x57` and letter spacing `0`; for example, an uppercase `A` resolves to glyph index 120 (`65 + 87 - 32`). That call reads the live text buffer at `0x008EA82C` and the font object at `0x008EA600`.

## 2. Per-glyph drawing: sub_00412200

The drawing function receives the text, a floating-point starting X and Y, the font resource, the character base, and letter spacing.

It walks the byte string using the same signed-character lookup as the measurement helper. Unmapped glyph indices are skipped completely: they produce no draw and do not advance the X pen.

For each mapped character it reads the 0x28-byte glyph record:

| Record offset | Observed use |
|---:|---|
| `+0x00` | Source rectangle X |
| `+0x04` | Source rectangle Y |
| `+0x08` | Source rectangle width |
| `+0x0C` | Source rectangle height |
| `+0x10` | Destination X offset from the text pen |
| `+0x14` | Destination Y offset from the baseline |
| `+0x18` | Horizontal advance width |
| `+0x1C..+0x24` | Not assigned by this drawing path |

The routine converts the floating-point pen X and fixed Y to signed integers by calling `sub_004142EC`. That helper temporarily changes the x87 rounding mode to truncate toward zero, executes `FISTP`, and returns the low 32-bit result. It then adds the glyph's destination offsets using 32-bit x86 arithmetic.

The X pen advances after each drawn glyph by:

`pen_x = float(pen_x + glyph.advance + letter_spacing)`

The addition is done through the x87 floating-point stack and stored back to a 32-bit float after each glyph. Y remains fixed for the whole string. This is a single-line renderer; the routine does not wrap text or interpret Unicode.

## 3. Actual DirectDraw blit: sub_0040E0E0

The glyph loop passes the destination position, source surface record, and source rectangle to `sub_0040E0E0`.

That helper:

1. Clips the destination rectangle against the inclusive game bounds at `0x008ECCC0` / `0x008ECE78` horizontally and `0x008ECF1C` / `0x008ECF40` vertically.
2. When clipping the left or top edge, moves the source rectangle origin by the same amount. When clipping the right or bottom edge, reduces its width or height.
3. Gets the actual DirectDraw source surface interface from offset `+0x10` of the supplied surface record.
4. Calls the destination surface stored at `0x008ECE80` through vtable offset `+0x1C`, which is `IDirectDrawSurface::BltFast`, with flag `1` (`DDBLTFAST_SRCCOLORKEY`). The standard `DDBLTFAST_WAIT` flag is `0x10`; the original PE does not pass it.
5. Retries the busy-surface result `0x8876021C`. On surface-lost `0x887601C2`, it calls `sub_0040DDD0`, which only sets the restore-pending flag at `0x008ED550`; the main tick performs the actual restore later through `sub_0040DDE0`.

The destination surface at `0x008ECE80` is mode-dependent: it is the attached backbuffer in fullscreen mode and the off-screen drawing surface in windowed mode. The same DirectDraw surface path is used for glyphs and other clipped image draws.

## 4. Centered text: sub_004122A0

The wrapper's arguments are text, center X, Y, font resource, character base, and letter spacing. It calls `sub_004121B0` with the text/resource/base/spacing, treats the returned width as a signed 32-bit value, divides it by two with truncation toward zero, and subtracts that half-width from the requested floating-point X. It then calls `sub_00412200` with the adjusted X and the original Y/resource/base/spacing.

The readable wrapper `spinwin_visit_centered_bitmap_glyph_draws` composes the existing width and glyph-visitor helpers to reproduce this behavior.

## 5. Clipping: sub_0040E0E0

The common BltFast helper uses inclusive destination clip bounds:

- Left = `0x008ECCC0`
- Right = `0x008ECE78`
- Top = `0x008ECF1C`
- Bottom = `0x008ECF40`

A rectangle that starts before the left or top edge is shifted to that edge, and its source X or Y is advanced by the same amount. A rectangle that extends beyond the right or bottom edge has its width or height reduced. It returns without issuing BltFast if the remaining width or height is not positive.

The resulting source RECT uses exclusive right/bottom edges: source origin plus the clipped width/height. The destination X/Y are the clipped top-left. `spinwin_clip_blit_rect` models this geometry using wide intermediates and leaves its input untouched when the rectangle is invisible or invalid. The separate DirectDraw layer still owns BltFast, busy-result retries, and lost-surface recovery.

## 6. Readable C reconstruction

The manual C module contains two pieces:

- `spinwin_measure_bitmap_text_width` reconstructs `sub_004121B0`, including signed-byte glyph indexing, skipped out-of-range characters, and per-glyph advances. The 2× Prize frame-callback extraction now invokes this helper directly with the original `0x57` character base and zero spacing instead of taking a precomputed width.
- `spinwin_visit_bitmap_glyph_draws` reconstructs glyph selection, source rectangles, destination offsets, integer coordinate conversion, and pen advance in `sub_00412200`.
- `spinwin_visit_centered_bitmap_glyph_draws` reconstructs the width-measurement and half-width offset in `sub_004122A0`.
- `spinwin_clip_blit_rect` reconstructs the rectangle clipping and source-coordinate adjustment in `sub_0040E0E0`.
- `spinwin_visit_clipped_bitmap_glyph_draws` and `spinwin_visit_clipped_centered_bitmap_glyph_draws` compose glyph layout, centering, and clipping, forwarding only visible clipped glyph requests to the renderer callback.
- `spinwin_execute_bltfast` reconstructs the DirectDraw call/result loop, including the original `DDBLTFAST_SRCCOLORKEY` flag, busy-result retry, deferred lost-surface request, and `-1` success return.
- `spinwin_bltfast_glyph_draw_callback` adapts the existing clipped glyph requests to the host-supplied BltFast backend.

The pipeline helpers emit draw requests through a callback after applying the recovered clipping geometry. `spinwin_bltfast_glyph_draw_callback` is a host adapter for those already-clipped requests: it reads the source interface token at record `+0x10`, creates the exclusive-edge source RECT, invokes the supplied BltFast backend with `DDBLTFAST_SRCCOLORKEY`, retries the busy result, and requests deferred surface restoration on surface loss. The host still supplies the actual COM/HLE call and the callback that sets the restore-pending flag. The current software HLE returns `DD_OK` synchronously for valid blits; see [DirectDraw HLE and SDL presentation](SPINWIN_DDRAW_HLE.md).

Build the text helper tests from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_metrics.c test_spinwin_text_metrics.c \
  -o test_spinwin_text_metrics
./test_spinwin_text_metrics

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_draw.c test_spinwin_text_draw.c \
  -o test_spinwin_text_draw
./test_spinwin_text_draw
~~~

The drawing tests cover glyph source rectangles, destination offsets, fractional-coordinate truncation, character-base lookup, pen advances, skipped characters, negative letter spacing, and centered placement.

Build the combined centered-and-clipped text-pipeline test:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \\
  spinwin_blit_clip.c spinwin_text_metrics.c spinwin_text_draw.c \\
  spinwin_text_pipeline.c test_spinwin_text_pipeline.c \\
  -o test_spinwin_text_pipeline
./test_spinwin_text_pipeline
~~~

Build the BltFast clipping test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_blit_clip.c test_spinwin_blit_clip.c \
  -o test_spinwin_blit_clip
./test_spinwin_blit_clip
~~~

## 7. Remaining limits

- The manual C path now executes `BltFast` through a host-supplied adapter, but it does not implement native COM calls or the Android HLE renderer itself.
- The remaining DWORDs in each 0x28-byte glyph record have not been assigned meanings.
- The text functions operate on single-byte strings; they do not implement Unicode, kerning, line wrapping, or multiline layout.
- The C experiments are analysis-only and are not included in the Android build.
