# Game04 Horse Race: movement, finish order and prizes

## Source function

The Game04 resource callback is `0x00405930`. Its event argument selects initialization, race update, or drawing/input work:

- Event 0 initializes the horse-race selection and finish-order fields.
- Event 1 advances the race after a horse has been selected.
- Event 2 draws the four horses and handles the pre-race horse selection UI.

The callback returns from event 1 without advancing the race when no horse has been selected; it writes `17.0f` to the enclosing object's `+0x7C` field on that path.

## Per-race state

The callback uses these fields relative to the enclosing game object:

| Offset | Meaning established from reads/writes |
|---:|---|
| `+0xB8` | Animation clock; advances by `0.4f` and wraps by subtracting `148.0f`. |
| `+0xBC` | Elapsed-race clock; advances by `0.4f` per event-1 update. |
| `+0xC0..+0xCF` | Four horse progress values. |
| `+0xD0..+0xDF` | Four horse speeds. |
| `+0xE0..+0xEF` | Four lane values, initialized to float values `0.0f`, `1.0f`, `2.0f`, `3.0f`. |
| `+0xF0` | Player-selected horse index; `-1` before selection. |
| `+0xF4`, `+0xF8`, `+0xFC`, `+0x100` | Horse indices in first-, second-, third-, and fourth-place order; each starts at `-1`. |

Event 0 explicitly writes the four lane values, sets the selected-horse field to `-1`, and clears all four finish-order slots to `-1`. It does **not** explicitly clear the clocks, progress array, or speed array in this callback. A fresh zeroed object therefore matters when creating a standalone equivalent; the C helper's initializer intentionally mirrors only the writes visible in this callback.

## Horse update order

Event 1 first adds `0.4f` to the elapsed-race clock and to the animation clock. The animation clock subtracts `148.0f` when it reaches or exceeds that value.

It then processes horses in array order, indices 0 through 3. For each horse:

1. Add the current speed to its progress and store the new progress.
2. Check the finish condition using the unrounded intermediate progress value: `new_progress + elapsed_clock + 64.0 >= 1242.0`.
3. If this horse has not already been recorded and a finish-order slot is available, place it in the first unfilled slot.
4. Update its speed for the next update using a fresh random value.

The random helper at `0x0040F2B0` returns a double in `[0, 1)`. The speed change is `random * 0.01 - 0.005`; the result is clamped to `[-0.05, +0.07]`.

Two edge corrections follow that clamp:

- If this horse's progress is below `-50.0`, its speed is set to `+0.01`.
- If this horse's progress is above `+100.0`, the callback subtracts `0.01` from **all four** horse speeds. This is a global slowdown, not just a correction to the horse that crossed the bound. It occurs inside the four-horse loop, so it can also change the movement speed used by horses processed later in the same update. Because this subtraction occurs after the normal clamp, a speed can temporarily fall below `-0.05` until it is clamped during a later update.

If two or more horses satisfy the finish condition during the same update, the index-ascending loop determines their order. A horse is never inserted into more than one finish slot.

## Prize and completion behavior

The selected horse's finish place determines the credit award:

| Place | Credit award |
|---:|---:|
| 1st | 4,000 |
| 2nd | 750 |
| 3rd | 250 |
| 4th | 0 |

The first three awards are added to the bonus-credit accumulator at `0x008EAD08`. When the selected horse reaches its finish slot, the callback invokes its completion path; the fourth-place branch has no credit addition. The other finishers are still recorded in the order array.

## C extraction

`manual_c/spinwin_horse_race.c` provides an analysis-only host-side model for the explicit initialization fields, player selection, one update step, finish-order resolution, and place-to-prize mapping. It takes the four random values as inputs so tests can exercise the original random-dependent transitions deterministically.

The extraction does not draw the race, reproduce the selection hit-test rectangles, play audio, or integrate with the Android runtime. It is not linked into the production recomp build. The state struct is a readable host model, not a packed overlay of guest memory.

## Verification points

The original binary constants and instructions used for the model include:

- `0x00405930`: Game04 callback.
- `0x0040F2B0`: random helper returning a unit double.
- `0x0041D220`: `0.4f` frame-clock increment.
- `0x0041D348` / `0x0041D350`: double constants `0.005` / `0.01` used for speed jitter.
- `0x0041D340` / `0x0041D344`: speed bounds `-0.05f` / `+0.07f`.
- `0x0041D33C` / `0x0041D338`: progress bounds `-50.0f` / `+100.0f`.
- `0x0041D35C` / `0x0041D358`: finish offset `64.0f` / finish threshold `1242.0f`.
- `0x0041D360`: animation-clock wrap value `148.0f`.
- `0x008EAD08`: bonus-credit accumulator.

The C tests cover explicit initialization, selection gating, movement-before-speed-update order, clock wrapping, random speed changes and clamps, both edge corrections including the all-horse slowdown, finish threshold and tie order, all four payout places, and invalid inputs. These tests validate the extracted numeric/state logic only; they do not establish whole-game or Android-runtime equivalence.
