# Spin & Win — Game12 Matching Doors

> Analysis-only reconstruction of the core data, two-door matching, special
> +2 match, and three-option reward control in callback `sub_004075A0` at
> `0x004075A0`. It is not linked into the Android build.

## Matching board initialization

The helper `sub_00407500` constructs the sixteen global values at
`0x008EA75C` as eight pairs:

`0,0, 1,1, 2,2, 3,3, 4,4, 5,5, 6,6, 7,7`

For Memory mode (2) and Fortune mode (4), the pair at original indices 4
and 5 is replaced with the special value 13 before shuffling. The helper
then performs 128 independent pair-swaps. Each index is obtained by scaling
a unit random value to the 16-position range and truncating it. This is not
Fisher–Yates.

The helper also clears the sixteen DWORD state values at `0x008EAF08`.
The callback's initialization uses those values to decide whether a new deck
must be generated. The per-position state is 0 when available; selecting a
door sets it to `0xFFFFFFFF`. A mismatch later restores the two positions
to zero, while a match keeps both processed so the pair stays revealed.

## Two-door interaction

The callback keeps the first and second selected position in object fields
`+0xD0` and `+0xD4`, initialized to -1.

- The first valid door is stored in `+0xD0`.
- The second valid door is stored in `+0xD4`.
- Equal values enter the match animation path at `+0xD8`.
- Different values enter the mismatch animation path at `+0xDC`.
- Both positions are immediately marked nonzero in the global
  `0x008EAF08` state array and their parallel animation timers at
  `0x008EAD48` are reset.
- After the mismatch animation, the two positions are cleared back to zero
  and the raw object counter at `+0xCC` is decremented.
- Matched positions remain processed. The callback scans the full 16-entry
  state array; when every position is processed, it starts the end sequence.

The original `+0xCC` counter starts at 3 in Memory mode and 8 in all other
modes. The mismatch animation decrements it. This C extraction preserves
that raw counter and its update; it does not relabel it as a proven lives or
attempts field.

## Special +2 pair and extra spins

In modes 0, 1, and 3, the pair whose value is 2 remains in the deck. When
the player matches that pair, the callback sets global `0x008EA7AC` to
`0xFFFFFFFF`. Modes 2 and 4 replace that pair with value 13, so they do not
contain this +2 pair.

At full-board completion, if `0x008EA7AC` is nonzero, the callback writes
1 to the transient result selector `0x008EA734`. The separate Game09
Spin Reward callback interprets selector 1 as two additional spins. The
matching-door C module reports this as `extra_spins = 2`; it does not
directly mutate the saved spin counters.

## Three-option reward control

The callback also exposes three option hit-regions. Their hit-test geometry
is outside this C module; the caller supplies the option number after
hit-testing. The option code stores the selected option in object `+0xC4`
and starts the timer at `+0xC8`:

| Option | Initial timer | Numeric action when timer reaches `0x100` |
|---:|---:|---|
| 0 | `0x2FF` | Adds 3 ordinary spins, except in Fortune mode (4) |
| 1 | `0x2FF` | Adds credits: 2,500 in mode 0; 1,500 in mode 2; 3,500 in other modes |
| 2 | `0x1FF` | No numeric award in this timer branch; the callback displays a separate message |

Each event-1 update decrements a positive option timer. The reward is applied
once when the decremented value is exactly `0x100`. The C helper returns the
numeric side effect to the caller using separate spin and credit accumulators.
It does not reproduce the option hit rectangles, message text, drawing, or
audio.

## Readable C extraction

- [`spinwin_matching_doors.h`](manual_c/spinwin_matching_doors.h) — state,
  statuses, and API.
- [`spinwin_matching_doors.c`](manual_c/spinwin_matching_doors.c) — deck
  initialization, two-pick matching, mismatch recovery, +2 result, and
  three-option award timing.
- [`test_spinwin_matching_doors.c`](manual_c/test_spinwin_matching_doors.c)
  — tests pair preservation, mode-specific special pair, matches, mismatches,
  +2 spin outcome, option timing, and mode-specific credit awards.

## Deliberate boundaries

This C module receives a door index or option number after the original
screen hit-test. It does not reproduce the original rectangle geometry,
animation floats, sound calls, text rendering, or host presentation. It also
does not implement the common Game09 callback; the +2 result is reported as
two spins for the caller to pass through that separate handler.

The option control is modeled separately from the matching-board picks
because the original callback stores it in different fields (`+0xC4` and
`+0xC8`). The numeric rewards are directly traced, but their UI labels are
not inferred from nearby strings.

This is a readable logic extraction for future reimplementation, not a
runtime integration. The instruction-level Android recomp path is unchanged.
