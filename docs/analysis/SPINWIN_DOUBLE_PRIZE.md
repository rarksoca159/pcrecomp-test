# Game11 — 2× Prize Multiplier

Callback: `sub_00407480` at `0x00407480` in `SpinWin.exe`.

Readable C:
- [`spinwin_double_prize.h`](manual_c/spinwin_double_prize.h)
- [`spinwin_double_prize.c`](manual_c/spinwin_double_prize.c)
- [`test_spinwin_double_prize.c`](manual_c/test_spinwin_double_prize.c)

## First-time award

On callback event 0, the original first calls `sub_00401010` with the object pointer stored at global `0x004259F8`, then checks the persistent multiplier flag at `0x008EA7C0`.

When the flag is zero:
- It writes `0xFFFFFFFF` (signed −1) to `0x008EA7C0`.
- It displays the string at `0x00423F8C`: `THE 2x ICON DOUBLES YOUR PRIZE THE NEXT GAME.`
- It returns without changing the spin counters or `0x008EAD38`.

The settings/global analysis establishes that zero means no owned multiplier, and any nonzero value means the multiplier is already owned.

## Already-owned branch

When `0x008EA7C0` is nonzero:
- It displays the string at `0x00423F3C`: `YOU ALREADY OWN A 2x MULTIPLIER! THIS ROUND DIDN'T COST YOU A SPIN!`
- It unconditionally writes `0xFFFFFFFF` (signed −1) to `0x008EAD38`.
- It reads the Fortune-mode spin count at `0x008EAD34`. Only when that signed count is greater than zero does it subtract one. Zero and negative values are left unchanged.

The callback contains no explicit mode check before this decrement; it acts directly on `0x008EAD34`. The existing global-state analysis identifies that address as the Fortune-mode spin count. This module therefore preserves the exact conditional update instead of adding an inferred mode guard. It does not alter the ordinary-mode remaining-spin counter `0x0041F5A4`.

## Update event

On callback event 1, the function checks `0x008ED618`. Only the exact value `400` passes the string at `0x00423A38` (`Spin`) to `sub_004136B0`. No multiplier or spin-counter fields are changed by this branch.

## C extraction boundary

The standalone C implementation models the persistent ownership flag, the already-owned marker write, the positive-only Fortune spin decrement, and the event-1 label gate. It returns the original message address and the global address passed to the common pre-branch helper rather than invoking the game's display/helper functions. Sound, text rendering, hit-testing, and animation are not implemented.

The separate multiplier countdown/flag transition is in [the focused `sub_004043A0` extraction](SPINWIN_DOUBLE_PRIZE_TIMER.md). It explains how the display-phase flag toggles and when the pending value is doubled.
The remaining frame/payout lifecycle of that same callback is reconstructed in [the complete 2× Prize animation and payout note](SPINWIN_DOUBLE_PRIZE_ANIMATION.md).

The module is analysis-only, not linked into the Android runtime, and has not been Android-build or device tested. The callback bytes were cross-checked against the supplied `SpinWin.exe` as well as `recomp_0000_part03.c`.
