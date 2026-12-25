# Game01 Bonus Ladder: lamp timing and five-rung rewards

## Source callback

The Game01 resource callback is 0x00404C90. Its event argument selects initialization, update/input, or drawing work:

- Event 0 installs the instruction message and writes the lamp phase values.
- Event 1 advances the lamp phase, plays the active rung's lamp sound at the phase wrap, hit-tests the board, checks whether the lamp phase is in the green window, and awards the current rung on a valid click.
- Event 2 draws the ladder and lamp presentation. The standalone C extraction does not reproduce drawing.

The catalog identifies the activity as Bonus Ladder. Its embedded instructions tell the player to click the left mouse button when a green lamp is lit. The stated top prize is 3,100 credits.

## State fields

Offsets are relative to the Game01 game-object pointer.

| Offset | Observed role |
|---:|---|
| +0xB8 | Current rung index; event 1 compares it against 0, 1, 2, 3 and 4. The event-0 path does not write it, so the fresh object is expected to be zero-initialized. |
| +0xBC | Lamp phase accumulator. Event 0 initializes it to the float bit pattern 0x3F7D70A4 (0.99). |
| +0xC0 | Per-frame phase increment. Event 0 initializes it to 0x3B83126F (0.004). Each successful non-final rung adds the float constant at 0x0041D2C8 to this value. |
| +0x7C | Enclosing object result/timing field; written on the insufficient-credit guard and consumed by the generic object scheduler. Not part of the extracted ladder rules. |

The game uses a fresh object; event 0 does not explicitly clear +0xB8.

## Lamp timing

On each active event-1 update, the callback performs:

1. Add +0xC0 to +0xBC.
2. Compare the new phase against the float constant at 0x0041D20C.
3. If the phase is at or above that constant, subtract the constant once to wrap the phase.
4. On a wrap, play the sound selected by the current rung (global sound handles at 0x008EA594, 0x008EA588, 0x008EA580, 0x008EA5F8, or 0x008EA5F4).

After the pointer hit-test, it compares the phase against the float constant at 0x0041D214. A click is accepted only while the phase is strictly less than this green-window threshold. Equality is not green. A click outside the hit-test area or outside the green interval awards nothing.

The values at 0x0041D20C, 0x0041D214 and 0x0041D2C8 are referenced as data constants in the instruction-level output; this extraction keeps them explicit parameters rather than guessing their numeric values. The phase start and base step are literal immediate values written by event 0 and are decoded exactly as 0.99 and 0.004.

## Five-rung reward sequence

The game adds the following amounts to the bonus-credit accumulator at 0x008EAD08 when the click lands in the green interval:

| Rung index | Award |
|---:|---:|
| 0 | 100 |
| 1 | 250 |
| 2 | 500 |
| 3 | 750 |
| 4 | 1,500 |

The first four awards increment the rung index and add the data constant at 0x0041D2C8 to the frame increment, making subsequent lamp cycles faster. Rung 4 adds 1,500 credits and invokes the completion helper without advancing to another rung. The five awards total 3,100 credits, matching the embedded instruction text.

The game callback also checks the global state at 0x008EACE0 before advancing and has a guard that sets the enclosing object's +0x7C field when the global at 0x008ED618 is below 500. Those outer scheduling/eligibility effects are not represented as ladder mechanics in the standalone module.

## Readable C extraction

- spinwin_bonus_ladder_init sets rung 0 and the two event-0 timer values.
- spinwin_bonus_ladder_advance_frame reproduces the phase increment and single subtraction on wrap; the original period is supplied as the constant at 0x0041D20C.
- spinwin_bonus_ladder_is_lamp_green preserves the strict phase < green-window comparison using 0x0041D214.
- spinwin_bonus_ladder_click preserves the board-hit gate, lamp-off no-award path, five rung awards, phase-speed increase after each of the first four awards, and completion after the final award.

The manual C files are analysis-only. They are not linked into the Android build. Board hit-testing, drawing, audio, the global eligibility checks, object scheduling, and completion helper remain external. No Android build or device verification is implied.

## Evidence addresses

- 0x00404C90 — Game01 callback.
- 0x0040B6B0 — board rectangle hit-test.
- 0x0040B680 — interaction-object hit-test.
- 0x0041D20C — phase wrap period constant.
- 0x0041D214 — green-window threshold constant.
- 0x0041D2C8 — per-rung frame-step increase.
- 0x008EAD08 — bonus-credit accumulator.
