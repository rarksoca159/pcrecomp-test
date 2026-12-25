# sub_004045C0 — 2× Prize frame callback and progress timer

Callback: sub_004045C0 at 0x004045C0 in the supplied SpinWin.exe.

Readable C:
- spinwin_double_prize_frame_callback.h
- spinwin_double_prize_frame_callback.c
- test_spinwin_double_prize_frame_callback.c
- The sub_004043A0 animation and payout reconstruction: SPINWIN_DOUBLE_PRIZE_ANIMATION.md

## Callback arguments and event dispatch

The first argument is the callback object and the second argument is the event code. The function compares the second argument against three values:

| Event | Original behavior | Extraction |
|---|---|---|
| 0 | Writes zero to the first argument's DWORD at offset +4, then returns. | Implemented. |
| 1 | Calls sub_004043A0, then sub_00402810, then returns. | Both state updates are composed in the order observed. |
| 2 | Runs the large presentation path: object/font lookups, numerous drawing calls, credit/spin text formatting, and a final viewport/presentation helper. | Identified but not implemented in this state-only module. |
| Other | Returns without taking one of those branches. | Implemented as an ignored event. |

The event-0 branch is not a global reset. It only clears the callback object's +4 field. The C API represents that exact field as a uint32_t pointer so it does not need to know the surrounding guest object layout.

## Event 1 call order

The binary calls sub_004043A0 first and always calls sub_00402810 after it returns. This ordering matters: sub_004043A0 can return early because its timer gate or delay is active, but the separate progress timer still advances on that same event-1 callback.

The first call is represented by the existing spinwin_double_prize_animation_step module. The two shared helper return values are passed through explicitly, as in that module's API.

## sub_00402810 — independent progress timer

This helper updates the DWORD-backed floating-point value at 0x008EA758:

    progress_8ea758 += 0.4f; /* constant at 0x0041D220 */

The constant bytes in the executable decode to the IEEE-754 single-precision value 0.4f.

If global 0x008EADD0 is zero, the helper stops after incrementing. If it is nonzero, the helper calls sub_004121B0 with:
- text buffer: 0x008EA82C;
- font/context object: 0x008EA600;
- glyph base: 0x57;
- final extra argument: 0.

sub_004121B0 returns a font-metric text-width value. The caller adds 0x118 (280) as a 32-bit DWORD, interprets the resulting bits as a signed integer with FILD, and compares that value against the progress float. When the progress value is greater than the resulting limit, it resets 0x008EA758 to zero.

The C API therefore accepts the measured text-width result as an input rather than guessing the font layout or reimplementing the glyph-metric helper. It preserves the guest's 32-bit addition wrap and signed-integer conversion before the floating-point comparison.

## C extraction boundary

spinwin_double_prize_frame_callback_step handles event 0 and event 1. For event 1 it returns both the nested animation result and the independent progress-timer effects, including the exact text/font addresses and glyph-base argument that the original code passes to sub_004121B0.

Event 2 is deliberately marked RENDER_PATH_UNMODELED. It is not a no-op in the original executable: it performs substantial presentation work and also touches presentation state. The C module does not claim to reproduce that path, and it must not be used as a drop-in replacement for the whole callback until event 2 is extracted separately.

This module is analysis-only and is not linked into the Android build. Its strict-C11 tests cover event dispatch, object +4 clearing, update ordering, progress advancement while the animation timer is gated, optional text measurement, wrap behavior, guest DWORD arithmetic, and the unimplemented rendering marker. No Android build or device test was performed.
