# Spin & Win — Game08 Four Spades

> Analysis-only reconstruction of board generation and the event-1 selection,
> completion, and reward logic in callback `sub_00406F20` at `0x00406F20`.
> It is not linked into the Android build.

## 4×4 board initialization

The event-0 path initializes a 16-byte tile array at object offset `+0xD8`.
It performs one random draw for each cell:

`tile[i] = trunc(random_unit * 2.99)`

The value 1 is immediately remapped to 3. Therefore ordinary tiles contain
only values 0, 2, or 3. This reserves value 1 for a spade.

A seventeenth random draw selects one of eight possible straight lines:

`line = trunc(random_unit * 7.99)`

- Values 0–3 select a column. The callback writes value 1 at indices
  `line`, `line+4`, `line+8`, and `line+12`.
- Values 4–7 select a row. The callback subtracts 4 and writes four
  consecutive bytes starting at `row*4`.

The result is always exactly four spade cells arranged in one complete row
or one complete column. The multipliers are double constants at
`0x0041D370` (2.99) and `0x0041D3C8` (7.99). Conversion is performed
through the truncating float-to-integer helper `sub_004142EC`.

## Player selection and state arrays

The callback maintains three distinct per-cell regions:

| Object-relative range | Recovered role |
|---|---|
| `+0xB8 .. +0xC7` | Player-picked/revealed cells |
| `+0xC8 .. +0xD7` | Cells automatically revealed during the prize phase |
| `+0xD8 .. +0xE7` | Generated tile values; value 1 means spade |
| `+0xE8` | Prize-phase flag |

During event 1, the board hit-test visits the 16 cell rectangles. A previously
unpicked cell is marked by setting `+0xB8+i` to 1. The callback reads
`+0xD8+i`; a spade selection plays its distinct sound. Ordinary selections
do not directly award credits.

After the selection path, the callback counts positions for which both
conditions are true:

- `+0xB8+i` is nonzero (the player selected the cell).
- `+0xD8+i` equals 1 (the cell contains a spade).

When exactly four such positions have been found, it sets the DWORD at
`+0xE8` to `0xFFFFFFFF`, entering the prize-reveal phase. This test occurs
on an event-1 update after the click has set the fourth spade's state byte.

## Remaining-button reward and completion

While `+0xE8` is nonzero, each event-1 update scans indices 0 through 15.
It skips a cell if either its player-picked byte at `+0xB8+i` or its
automatic-reveal byte at `+0xC8+i` is already nonzero.

For the first remaining cell, the callback:

1. Sets `+0xC8+i` to 1.
2. Sets the object's short update interval to 100.
3. Adds exactly 150 to the bonus-credit accumulator at `0x008EAD08`.
4. Returns, so at most one remaining cell is awarded per update.

If the scan finds no remaining cell, the callback clears `+0xE8` and calls
the common activity-finish helper at `0x00404370`.

The reward is therefore:

`reward = (16 - player_picked_cells) × 150`

at the moment the fourth spade is detected. This includes any ordinary cells
the player selected before completing the spade line, but excludes the four
spades themselves because they are already player-picked.

- Best case: the four spades are the first four picks; 12 cells remain and
  the total prize is 1,800 credits.
- Each ordinary pick before finding the fourth spade reduces the prize by
  150 credits.
- If all sixteen cells have been picked by the time the four-spade condition
  is detected, there are no remaining buttons and the award is zero.

The callback awards the total incrementally, one 150-credit addition per
automatic reveal, rather than adding the full amount at once.

## Readable C extraction

- [`spinwin_four_spades.h`](manual_c/spinwin_four_spades.h) — board, gameplay
  state, and API.
- [`spinwin_four_spades.c`](manual_c/spinwin_four_spades.c) — the original
  board generator, player cell selections, four-spade detection, and
  one-button-per-update prize sequence.
- [`test_spinwin_four_spades.c`](manual_c/test_spinwin_four_spades.c) —
  tests all eight line placements, maximum and reduced rewards, incremental
  reveal order, completion, invalid indices, and duplicate selections.

## Deliberate boundaries

The C module receives a cell index after the original rectangle hit-test. It
does not reproduce mouse scheduling, the original hit rectangles, audio,
drawing, animation, the outer interaction gate at `0x008EACE0`, the
early `0x008ED618 < 500` credit guard, or the common finish helper.

The game state uses normal host arrays and does not overlay guest memory.
The original instruction-level Android recomp path is unchanged.
