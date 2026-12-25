# Spin & Win — bitmap-font text measurement and drawing

> Manual reconstruction from the original PE's x86 instructions. These notes are not original source or Ghidra output. The companion C implementation reconstructs only the text-width calculation.

## 1. String width: sub_004121B0

This helper measures a NUL-terminated string using a glyph-record table stored in a 0x48-byte image/resource object.

| Input | Observed meaning |
|---|---|
| Argument 1 | Text pointer |
| Argument 2 | Font/image resource object |
| Argument 3 | Character base |
| Argument 4 | Extra letter spacing |

The resource fields used are:

- `+0x38`: number of glyph records.
- `+0x40`: pointer to the glyph-record array.

Each glyph record is 0x28 bytes. The measured advance width is a DWORD at record offset `+0x18). For each input character the function computes:

`glyph_index = signed_character_byte + character_base - 0x20`

If the result is negative or greater than or equal to the glyph count, the character is ignored. Otherwise the routine adds the record's advance width plus the supplied letter spacing. Therefore spacing is applied only to characters that resolve to a valid glyph. The total accumulates in a 32-bit x86 register and wraps on overflow.

The input byte is explicitly sign-extended by the machine code. Bytes with the high bit set are negative and normally fail the glyph-index lower-bound check; this is not a Unicode text renderer.

The menu/game code commonly supplies character base `0x24), so for ordinary ASCII this shifts the glyph lookup index by four relative to the base-`0x20` case.

## 2. Drawing and centering

`sub_00412200` is the glyph drawing loop. It uses the same signed-character and glyph-index calculation, then reads per-glyph rectangle/advance fields from the 0x28-byte records. The visible glyph rectangle fields include offsets `+0x00), `+0x04), `+0x08), and `+0x0C); additional per-glyph values at `+0x10), `+0x14), and `+0x18) contribute to placement and advance. It submits those rectangles through the game's drawing helpers.

`sub_004122A0` wraps measurement and drawing: it first calls `sub_004121B0`, uses the returned width to compute a half-width centering offset, then calls `sub_00412200` with the adjusted drawing position. This is the helper used for centered menu/game text.

## 3. Readable C reconstruction

`spinwin_measure_bitmap_text_width` in the manual C directory reconstructs `sub_004121B0`. It accepts a byte view of the glyph records, explicitly reads each advance as little-endian, preserves the signed-byte glyph lookup, skips out-of-range characters, and uses a 32-bit accumulator.

Build its isolated test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_metrics.c test_spinwin_text_metrics.c \
  -o test_spinwin_text_metrics
./test_spinwin_text_metrics
~~~

The tests cover ordinary ASCII, custom character base, unmapped characters, high-bit signed bytes, letter spacing, negative spacing, and null/empty inputs.

## 4. Remaining work

- The glyph drawing routine `sub_00412200` has not yet been converted into standalone C.
- The glyph atlas/surface record and the full meanings of all 0x28-byte glyph fields remain partly unknown.
- The helper measures single-byte strings; it does not implement Unicode, kerning tables, or line wrapping.
- The C experiment is analysis-only and is not included in the Android build.
