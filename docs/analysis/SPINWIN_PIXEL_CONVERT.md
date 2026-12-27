# Spin & Win bitmap pixel conversion

## \`sub_004102B0\` — convert one image buffer

The function has ten cdecl arguments, in this order:

| Index | Argument | Meaning |
| --- | --- | --- |
| 0 | \`destination\` | Guest pointer to the output pixels |
| 1 | \`destination_bpp\` | Output depth: 8, 15, 16, 24, or 32 |
| 2 | \`destination_pitch\` | Output row pitch in pixels, including padding |
| 3 | \`source\` | Guest pointer to the input pixels |
| 4 | \`source_bpp\` | Input depth: 8, 15, 16, 24, or 32 |
| 5 | \`source_pitch\` | Input row pitch in pixels, including padding |
| 6 | \`width\` | Pixels to convert per row |
| 7 | \`height\` | Number of rows |
| 8 | \`palette_rgb\` | 256 RGB triples when expanding 8-bit indexed pixels |
| 9 | \`special\` | Selects the original dithered 24-bit conversion path |

The ordinary converter supports these cross-format pairs:

| Input | Output |
| --- | --- |
| 8-bit indexed | 15, 16, 24, or 32 |
| 15-bit RGB555 | 16, 24, or 32 |
| 16-bit RGB565 | 15, 24, or 32 |
| 24-bit | 15, 16, or 32 |
| 32-bit | 24 |

When input and output depths match, the PE copies exactly \`width * bytes_per_pixel\`
bytes per row and advances each pointer by its own pitch. It does not copy row
padding. The pitch values are pixel counts, not byte counts.

The 8-bit input palette is a contiguous array of 256 three-byte RGB entries.
For 24- and 32-bit output the PE writes the palette channels in reverse byte
order (blue, green, red); 32-bit output adds a zero fourth byte. Expanding
15-/16-bit pixels follows the same BGR memory layout. Converting 24-bit input
to 32-bit output builds the dword \`RRGGBB\`, which is stored little-endian as
\`BB GG RR 00\`. The 32-to-24 path preserves the first three source bytes and
drops only the fourth.

## Special 24-bit to 15-/16-bit path

When argument 9 is nonzero, source depth is 24, and destination depth is 15
or 16, the function delegates to the original specialized kernels:

- RGB555 dither: \`sub_00410890\`
- RGB565 dither: \`sub_00410CB0\`

Those routines remain in the original lifted code. The ordinary pixel engine
does not replace their dithering behavior.

## Integration and tests

The HLE entry validates guest ranges before handing pointers to the portable
pixel engine. It preserves the ten-argument cdecl cleanup contract and the
callee-saved EBX/EBP/ESI/EDI registers. The pure conversion engine has
strict-C11 tests for the supported mappings, palette expansion, channel
ordering, row padding, rejected format pairs, and invalid pitch values.

The generated blocks at \`0x004103F4\` and \`0x004107EC\` are internal
continuation targets inside the original kernel. Their generated dispatcher
entries are retained for compatibility; the normal parent routine is now
handled by the HLE implementation at \`sub_004102B0\`.
