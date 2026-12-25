# Spin & Win — prize-wheel spin update

> Manual reconstruction from the original PE32 instruction stream. The companion C module extracts the wheel's deterministic numeric core; it does not reproduce the complete UI/audio/prize callback.

## Main routine and update stages

The wheel event/update routine begins at `sub_004029B0`. It receives an operation value and a pointer to the wheel/UI object; the object's float at offset `+0x7C` is also used as a separate UI phase. The routine contains start/stop checks, spin-count and Fortune-goal handling, animation updates, sound calls, and prize-result dispatch. The analysis-only C module intentionally isolates the numeric calculations described below.

The persisted wheel fields are:

| Guest address | Meaning |
|---|---|
| `0x0041F5B0` | Current sector index |
| `0x008EA740` | Advance distance selected for this spin |
| `0x008EAF58` | Base rotation fraction, in turns |
| `0x0041F5BC` | Spin interpolation progress |
| `0x008EACE8` | Temporary interpolation offset, in turns |

The oscillator and its direction are runtime globals:

| Guest address | Meaning |
|---|---|
| `0x008EAD44` | Oscillator value |
| `0x008EAC30` | Direction flag: 0 rising, 1 falling |

A fresh-game setup initializes sector 13, base rotation 0, progress 1, offset 0, oscillator 0, and rising direction.

## Selecting the wheel advance

When a spin begins, the routine converts `0x008EAD44` to an integer through `sub_004142EC`. That helper temporarily sets the x87 rounding-control bits to truncate toward zero, executes `FISTP`, and restores the prior control word.

For the normal nonnegative oscillator range, the following instruction sequence is equivalent to signed integer division by five:

`advance = trunc(oscillator) / 5 + 8`

There is one explicit exception: an exact calculated result of 28 is replaced with 29. Thus:

| Oscillator | Calculation | Advance |
|---:|---|---:|
| 0 | 0 / 5 + 8 | 8 |
| 5 | 5 / 5 + 8 | 9 |
| 99 | 99 / 5 + 8 | 27 |
| 100 | 100 / 5 + 8 = 28, special case | 29 |
| 140 | 140 / 5 + 8 | 36 |

The advance is stored at `0x008EA740` and later subtracted from the sector index. The calculation site does not call a random-number generator; the selected result depends on the current oscillator phase.

## Easing and displayed rotation

The spin progress at `0x0041F5BC` is incremented by the float constant `0.001` per update while it is below 1.0. When the increment reaches or passes 1.0, the completion path snaps progress to exactly 1.0.

While the spin is in progress, the code calculates the interpolation offset at `0x008EACE8`:

`offset = advance * sin(progress * pi / 2) * (1 / 28)`

The binary uses the single-precision constants at:

- `0x0041D218`: π/2
- `0x0041D244`: 1/28
- `0x0041D248`: 0.001
- `0x0041D250`: 2π

The display path subtracts the offset from the base rotation at `0x008EAF58`, multiplies by 2π, then derives the wheel's position for drawing. Since the offset is a fraction of a full turn, the conversion to radians happens only at the drawing/position calculation.

At completion, the routine stores `base_rotation - final_offset` as the new base rotation, clears the temporary offset to zero, and leaves progress at 1.0.

## Final sector calculation and result table

At spin completion, the code calculates:

`sector = (previous_sector - advance) modulo 28`

The original x86 sequence uses a multiply/shift division sequence to bring negative results back into the 0–27 range. The manual C helper uses a signed modulo operation with correction for negative remainders, giving the same normalized sector for valid wheel inputs.

The active mode's 28-DWORD prize/result table occupies `0x008EAE8C` through `0x008EAEF8`. The callback indexes this table in reverse address order from the normalized sector. A table value from 0 through 15 dispatches through the switch table at `0x00403144`; larger values take the no-result/default path. That dispatch triggers the original game-specific UI/audio effects and is deliberately outside the numeric C helper.

## Oscillator update

Once the spin progress is complete, the update routine advances the oscillator at `0x008EAD44` by 1.4:

- Direction 0: add 1.4; when the value reaches or exceeds 140, clamp to 140 and set direction to 1.
- Direction 1: subtract 1.4; when the value reaches or falls below 0, clamp to 0 and set direction to 0.

This creates a deterministic back-and-forth value used by the next spin's advance calculation. The wheel does not sample randomness at the advance-selection instruction site.

## Readable C extraction

The analysis-only implementation is:

- [spinwin_wheel_math.h](manual_c/spinwin_wheel_math.h)
- [spinwin_wheel_math.c](manual_c/spinwin_wheel_math.c)
- [test_spinwin_wheel_math.c](manual_c/test_spinwin_wheel_math.c)

It reconstructs five numeric operations: advance calculation, eased offset, 0.001 progress stepping, final rotation/sector update, and oscillator bounce. Tests cover the 28→29 special case, truncation toward zero, interpolation endpoints/midpoint, progress completion, negative-sector wrapping, and oscillator endpoints.

This is not a drop-in replacement for `sub_004029B0`. The original routine also coordinates spin-count exhaustion, the Fortune 50,000-credit completion condition, object phase transitions, prize dispatch, and FMOD/UI side effects. Those remain in the instruction-level runtime until separately reconstructed.
