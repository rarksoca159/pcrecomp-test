# Spin & Win — Game02 Golden Star

> Analysis-only C reconstruction of the state and reward logic in callback
> `sub_00404F80` at `0x00404F80`. It is not linked into the Android build.

## Original behavior recovered

The event-0 path displays the instructions at `0x00423AF0`, requests a random
unit value from `sub_0040F2B0`, multiplies it by the double at
`0x0041D2D8`, and converts the result to an integer through
`sub_004142EC`. The integer is stored at object offset `+0xD8` as the
target door index.

The instructions say to choose a number from 1 through 16. The board interaction
uses sixteen hit regions in a 4-by-4 layout and an ascending zero-based index
from 0 through 15. The exact binary value stored at `0x0041D2D8` has not yet
been decoded. The C module therefore accepts this scale as an explicit input;
`16.0` is the expected value for a unit random source and a 16-door board.

The event-1 click path uses two byte arrays in the game object:

| Object offset | Length | Recovered role |
|---|---:|---|
| `+0xB8` | 16 bytes | Door manually selected by the player |
| `+0xC8` | 16 bytes | Door automatically revealed during the win/reward phase |
| `+0xD8` | 4 bytes | Hidden target index |
| `+0xDC` | 4 bytes | Win-phase marker; set to `0xFFFFFFFF` when found |

A valid click marks the selected `+0xB8` byte. If its index differs from the
saved target, the callback plays the wrong-pick sound and leaves the reward
phase inactive. If it matches, the callback sets `+0xDC` to
`0xFFFFFFFF` and starts the win animation.

After the target is found, each event-1 update scans the sixteen positions in
ascending index order. It skips positions already marked in either array.
For the first position not yet revealed, it sets the matching `+0xC8` byte
and adds exactly 100 to the global accumulator at `0x008EAD08`, then returns.
Thus one door is automatically revealed and 100 credits are added per update.
Already-picked wrong doors and the winning door are not counted again.

When no unrevealed positions remain, the callback clears `+0xDC` and calls
the common activity-finish helper at `0x00404370`.

## Reward calculation

The player receives 100 credits for each door still covered after the winning
door has been selected:

`reward = remaining_covered_doors × 100`

- First pick finds the target: 15 doors remain, for 1,500 credits.
- One wrong pick before finding it: 14 doors remain, for 1,400 credits.
- The final covered door is the target: zero doors remain, for zero credits.

The original callback pays this amount incrementally, one 100-credit addition
per update, rather than adding the full amount in one instruction.

## Readable C module

- `manual_c/spinwin_golden_star.h` — state layout and API.
- `manual_c/spinwin_golden_star.c` — target selection, door picks, and the
  one-door-per-update reward sequence.
- `manual_c/test_spinwin_golden_star.c` — strict C tests for the target range,
  wrong and correct picks, incremental rewards, maximum/minimum reward, and
  32-bit accumulator wrap.

The initializer explicitly clears both arrays for a fresh C state. The
instruction-level callback writes the target during event 0 and relies on the
new object's initial zeroed memory for the arrays.

## Deliberate boundaries

The C module begins after the original board hit-test has supplied a door index.
It does not reproduce rectangle geometry, mouse scheduling, sound playback,
drawing, animation fields, the outer `0x008EACE0` interaction gate, or the
early `0x008ED618 < 500` guard. It also does not reproduce the common finish
helper itself.

The credit update is made through a caller-supplied pointer corresponding to
the original accumulator at `0x008EAD08`. The module intentionally retains the
original unsigned 32-bit addition behavior.

This is a readable logic extraction for future reimplementation, not a runtime
integration. The instruction-level Android recomp path is unchanged.
