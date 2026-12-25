# 2× Prize multiplier countdown — sub_004043A0

Focused numeric extraction from `sub_004043A0` at `0x004043A0` in `SpinWin.exe`.

Readable C:
- [`spinwin_double_prize_timer.h`](manual_c/spinwin_double_prize_timer.h)
- [`spinwin_double_prize_timer.c`](manual_c/spinwin_double_prize_timer.c)
- [`test_spinwin_double_prize_timer.c`](manual_c/test_spinwin_double_prize_timer.c)

## Gate and delay

The original first checks `0x008EACE0`. If it is zero, the callback returns without changing state. If it is nonzero, the routine checks `0x008EAC38`: a positive value is decremented and the function returns immediately, before touching the multiplier countdown.

## Multiplier countdown and ownership flag

When the delay is not positive, the routine reads `0x008EA7A8`. A nonpositive value falls through to the rest of the animation/update routine, which is outside this focused module. For a positive value, it decrements the counter and stores the result back.

The ownership flag at `0x008EA7C0` is then set from the decremented value:

| Decremented countdown | Ownership flag |
|---|---|
| 320 or less | `0` |
| Above 320 and (`countdown & 0x3F`) is 32 or less | `0` |
| Above 320 and (`countdown & 0x3F`) is greater than 32 | `0xFFFFFFFF` |

This is a repeating 64-step phase while the timer is above 320. The timer code uses the raw flag, so the C module preserves the exact bit-pattern test rather than assigning a separate animation meaning.

## One-time doubling point

When the decremented countdown is exactly `0x140` (320), the original also doubles the DWORD at `0x008EAD08` using `lea eax, [edx + edx]`, writes it back, then calls `sub_00401010` with the pointer stored at global `0x004259B4`. The timer is already at 320 and the next update follows the other branch, so this numeric doubling occurs at that one countdown transition.

The module performs the same unsigned 32-bit wrap for the doubling and returns `0x004259B4` as the common-helper input. It intentionally leaves the other update branches and the helper side effect to the caller.

## C extraction boundary

The focused timer module models only the leading gate/delay and positive multiplier-countdown branch. The remainder of `sub_004043A0`, including its frame milestones, credit payout, and completion path, is now covered by [the complete animation/payout reconstruction](SPINWIN_DOUBLE_PRIZE_ANIMATION.md).

The timer module itself still returns the original common-helper request to its caller and does not draw UI.

The code is analysis-only and not linked into the Android runtime. No Android build or device test was performed.