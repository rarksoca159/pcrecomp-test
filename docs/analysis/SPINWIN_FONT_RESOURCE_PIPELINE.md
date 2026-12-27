# Spin & Win — font-resource and text pipeline

This reconstruction covers ten consecutive entries from the original PE:
`sub_00411D00` through `sub_004123E0`.

## Resource and font loading

### `sub_00411D00` — release loaded font records

The font-record array is rooted at `0x008ED5C8`, with its entry count at
`0x008EE664`. Each entry is `0x5C) bytes. Teardown frees the optional
allocation at record `+0x1C` and the optional allocation at `+0x30`, then
frees the parent array and clears the array pointer, count, selected index
(`0x00917770`), and active-record pointer (`0x008ED5CC`). A null parent
pointer skips all free calls.

### `sub_00411D80` — parse the font-animation stream

The loader reads an optional-field schema word and a record count, allocates
`count * 0x5C) bytes, then fills each record. It decodes two leading floats,
a scalar, a named resource descriptor, an optional array of two-float points,
additional scalar fields, and up to eight schema-controlled values. The
descriptor callback can populate a cleared temporary block during parsing.

After all records, it reads the selected record and selected point indices,
sets the active-record pointer at `0x008ED5CC), and updates the table-D
current descriptor when a descriptor is present.

### `sub_00412010` — load the MRDT/LEVEL package

Initializes the resource/render state, clears stale descriptor caches in
table D, formats the package path, and opens the package. It verifies the
`MRDT` and `LEVL` signatures, reads the version and resource count, creates
table-B resource entries, decodes each image resource, loads the font-record
stream, closes the file, and resets the stream cursor. The cursor reset also
runs after an open failure.

### `sub_00412160` — release resource state

Calls the font-resource reset helper and display reset helper, then tears down
the font-record array and drains the selected-resource table.

## Font text layout and drawing

Font info objects hold a glyph count at `+0x38`, a glyph-array pointer at
`+0x40`, and a surface pointer at `+0x1C`. Each glyph descriptor is
`0x28) bytes. Its source rectangle begins at `+0), its per-glyph offsets
are at `+0x10` and `+0x14`, and its horizontal advance is at `+0x18`.

- `sub_00412180` stores four layout values at `+0x3C) through `+0x48`.
- `sub_004121B0` measures text by summing valid glyph advances plus spacing.
- `sub_00412200` draws glyphs using the original round-toward-zero float
  conversions and advances the horizontal cursor.
- `sub_004122A0` centers text by subtracting half the measured width before
  dispatching the draw loop.
- `sub_004122F0` finds word breaks at spaces, changes selected break spaces
  to `@`, and returns the widest resulting line.
- `sub_004123E0` draws the resulting multi-line string; each `@` restores
  the initial X coordinate and advances Y by the line height.

Readable implementations live in
`runtime/win32hle/spinwin_runtime_helpers_entry.c`. The generated bodies are
replaced with HLE stubs in the split recompilation source. The focused tests
cover font-record teardown/loading, package-open failure, reset behavior,
metadata storage, glyph width/drawing, centering, wrapping, and multi-line
drawing.
