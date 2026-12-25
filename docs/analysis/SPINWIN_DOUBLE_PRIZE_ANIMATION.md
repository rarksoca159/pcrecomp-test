# `sub_004043A0` — 2× Prize animation and payout state machine

Callback: `sub_004043A0` at `0x004043A0` in the supplied `SpinWin.exe`. This extraction covers the entire callback's numeric state/control flow; calls into the game's UI/object helpers are returned as requests instead of being executed.

Readable C:
- [`spinwin_double_prize_animation.h`](manual_c/spinwin_double_prize_animation.h)
- [`spinwin_double_prize_animation.c`](manual_c/spinwin_double_prize_animation.c)
- [`test_spinwin_double_prize_animation.c`](manual_c/test_spinwin_double_prize_animation.c)
- [The reusable multiplier countdown module](manual_c/spinwin_double_prize_timer.c)

## Initialization — `sub_00404370`

The companion setup routine sets `0x008EACE0` to `0xFFFFFFFF`, resets the frame counter `0x008EAF54` and completion delay `0x008EAE80` to zero, stores its argument in `0x008EAC38`, clears the multiplier countdown `0x008EA7A8`, and sets the final-refresh guard `0x008EA74C` to one. It does not clear the pending credit amount, current credit balance, multiplier ownership flag, or the result handle. The C initializer preserves those untouched fields.

## Entry gates and multiplier countdown

Each update first checks `0x008EACE0`; zero returns immediately. A positive delay at `0x008EAC38` is decremented and returns. Otherwise, a positive multiplier countdown at `0x008EA7A8` is decremented and updates the ownership flag at `0x008EA7C0` using the 64-step phase documented in [the focused timer reconstruction](SPINWIN_DOUBLE_PRIZE_TIMER.md). When the countdown reaches exactly 320, the pending DWORD at `0x008EAD08` is doubled and the common helper is called with the object pointer stored at `0x004259B4`. The update returns while that timer is active. The combined animation module reuses the standalone timer C function for this branch.

## Frame counter and completion delay

When the multiplier countdown is nonpositive, the callback increments `0x008EAF54` once per update.

If the signed completion delay at `0x008EAE80` is positive, it decrements and skips the later frame/payout branches. When the value reaches zero, the routine requests the `Spin` label from the string at `0x00423A38`.

## Milestones before payout

- While the frame counter is below 384, a counter whose low seven bits equal 125 triggers the common object helper using global `0x008EA57C`.
- At frame 559, if the multiplier flag `0x008EA7C0` is nonzero and the pending credit DWORD `0x008EAD08` is signed-positive, the callback sets the multiplier countdown to 640 and calls the common helper with global `0x008EA560`.
- At frame 560, a positive pending-credit amount causes the common helper to be called with global `0x008EA5C4`; that helper's return value is stored at `0x008EAD24`, and the callback displays `... COUNTING ...` from `0x00423A24`. If the pending amount is not positive, it instead displays `NO CREDITS WON` from `0x00423A14`.

## Credit payout after frame 560

On each later update, if the frame counter's low five bits are zero, the common helper is called with global `0x008EA5B0`. The routine then performs exactly three payout passes:

1. If `0x008EAD08` is not signed-positive, set the completion delay `0x008EAE80` to 400 for that pass.
2. Otherwise, add one to current credits at `0x008EAC4C` and subtract one from pending credits at `0x008EAD08`.
3. Call `sub_0040B690` with `ECX = MEM32(0x00917F84)`. If its return value is nonzero and pending credits are still positive, transfer one additional credit in the same pass.
4. Any pass that transfers a credit clears the refresh guard `0x008EA74C` to zero.

The `sub_0040B690` helper returns the value at `0x008EC768` when `0x008EC48C` equals the supplied `0x00917F84` object pointer; otherwise it returns zero. The standalone C API takes that helper return as an explicit input and records how many times the original helper would be called. This avoids baking the global object-context test into the payout logic.

After the three passes, when `0x008EAE80` equals 400 and `0x008EA74C` is zero, the callback calls the common object helper with global `0x008EA5BC`, calls `sub_00401070` with the saved result handle at `0x008EAD24`, and sets the guard back to one. The completion-delay branch continues counting down on later updates; when it reaches zero, the `Spin` label is requested.

## Text and helper requests returned by the C module

The module returns the exact string addresses and the object-global addresses passed to `sub_00401010`. For the final handle update, it reports the `sub_00401070` argument. It does not call those helpers or perform text rendering, animation drawing, or audio. The timer helper at `0x004259B4` is reported separately by the nested timer result.

## Scope and verification

The state transitions, branch ordering, three-pass payout, signed-positive tests, 32-bit credit accumulator wrap, and helper call conditions are modeled in ordinary C. Inputs representing the two shared helper results are explicit; this makes the module independently testable without assuming the rest of the runtime.

The module is analysis-only and is not linked into the Android build. The strict-C11 tests exercise setup, gate ordering, timer re-arm, both frame-560 messages, periodic helper calls, payout with and without the context gate, final handle refresh, and the `Spin` label countdown. No Android build or device test was performed.