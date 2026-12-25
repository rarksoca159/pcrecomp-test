# Spin & Win — Four Spades board generation

> Game08 callback: `sub_00406F20`. This note reconstructs the board initializer and the observed per-cell update checks. It does not claim that the complete reward/completion transition has been reimplemented.

## 4×4 board initialization

The event-0 path initializes a 16-byte tile array at object offset `+0xD8` (the callback's base pointer is object + `0xB8`). It performs one random draw for each cell:

`tile[i] = trunc(random_unit * 2.99)`

The value 1 is immediately remapped to 3. Therefore ordinary tiles contain only values 0, 2, or 3. This reserves value 1 for the four spades.

A seventeenth random draw selects one of eight possible straight lines:

`line = trunc(random_unit * 7.99)`

- Values 0–3 select a column. The callback writes value 1 at indices `line`, `line+4`, `line+8`, and `line+12`.
- Values 4–7 select a row. The callback subtracts 4 and writes four consecutive bytes starting at `row*4`.

The result is always exactly four spade cells arranged in one complete row or one complete column. This matches the embedded instruction that the spades are always placed in a horizontal or vertical row.

The random values are converted by `sub_004142EC`, which temporarily sets the x87 rounding mode to truncate toward zero for `FISTP`, then restores the original control word. The multipliers are stored as double constants at `0x0041D370` (2.99) and `0x0041D3C8` (7.99).

## Per-cell interaction state

The callback keeps the generated tile values separate from per-cell state:

| Object-relative range | Observed use |
|---|---|
| `+0xD8 .. +0xE7` | Generated tile values; value 1 marks a spade |
| `+0xC8 .. +0xD7` | Per-cell state bytes checked by the drawing/interaction paths |
| `+0xB8 .. +0xC7` | Additional per-cell/state bytes read by the callback |

During event 1, the code traverses sixteen cell positions in a 4×4 layout and uses 42×34 hit rectangles with 46-pixel horizontal spacing and 38-pixel vertical spacing. A qualifying cell interaction sets its state byte at object offset `+0xC8+i` to 1, sets a short object update interval at `+0x1C`, and adds 150 to the bonus-credit accumulator at `0x008EAD08`. It then checks the corresponding generated tile value at `+0xD8+i` to select an additional sound for spade cells.

The later completion check counts positions where the state byte at `+0xB8+i` is nonzero and the generated tile value at `+0xD8+i` equals 1. When that count reaches four, it plays the completion sound and sets the object's phase field at `+0xE8` to `-1`.

The two per-cell state ranges are not interchangeable. The interaction path writes `+0xC8+i`, while the completion test reads `+0xB8+i`; another part of the input/object path supplies the latter state. The exact reward rule described by the instruction string (“150 credits per unlit button left on the board”) is not fully reconciled with the callback's per-interaction +150 accumulator write yet, so the C extraction deliberately stops at board generation.

## Readable C extraction

- [spinwin_four_spades.h](manual_c/spinwin_four_spades.h)
- [spinwin_four_spades.c](manual_c/spinwin_four_spades.c)
- [test_spinwin_four_spades.c](manual_c/test_spinwin_four_spades.c)

The C helper receives the seventeen random values explicitly, then reconstructs the tile values and selected row/column. Its tests enumerate all eight lines and verify exactly four value-1 cells per board, reserved tile values, and invalid random inputs.

This is analysis-only code. It does not replace the event/input/reward callback and is not part of the Android build.
