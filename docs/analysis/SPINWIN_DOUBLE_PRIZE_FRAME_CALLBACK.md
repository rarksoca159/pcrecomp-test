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
| 2 | Runs the large presentation path: background blit, glyph layers, a 28-item rotating ring, menu hit regions, formatted credit/spin text, and a final progress-overlay helper. | The separate spinwin_double_prize_frame_render_plan reconstructs deterministic draw requests and hit-region/action identifiers. DirectDraw execution and deeper click-side-effect paths remain outside the planner. |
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

The readable C API no longer accepts a precomputed width. It receives the live text bytes plus the host-side glyph-record array and count, then calls `spinwin_measure_bitmap_text_width` directly with character base `0x57` and letter spacing `0`. The shared metrics helper follows the PE layout: glyph count at font-object `+0x38`, record pointer at `+0x40`, 0x28-byte records, and advance DWORD at each record's `+0x18`. This keeps the extracted callback self-contained while avoiding a guest-address dereference in the analysis-only C code. The callback then preserves the guest's 32-bit addition wrap and signed-integer conversion before the floating-point comparison.

## C extraction boundary

spinwin_double_prize_frame_callback_step handles event 0 and event 1. For event 1 it returns both the nested animation result and the independent progress-timer effects, including the measured string width, exact text/font addresses, glyph base, and spacing argument that the original code passes to sub_004121B0. Its font input is supplied by the host as ordinary text bytes and glyph records. Tests include the base-0x57 mapping, skipped out-of-range glyphs, the 0x118 threshold, and DWORD-wrap behavior.

Event 2 remains marked RENDER_PATH_UNMODELED in spinwin_double_prize_frame_callback_step, because that callback does not execute or compose the separate render planner. The companion spinwin_double_prize_frame_render_plan now emits the deterministic draw requests, text placement, and menu hit/action results documented in SPINWIN_DOUBLE_PRIZE_FRAME_RENDER.md. The fourth control's decision branches are now reconstructed by spinwin_double_prize_resolve_special_control and integrated into the render plan. Actual DirectDraw/font calls, guest memory releases, global writes, and callback invocation must still be performed by a host adapter, so the planner is not a drop-in implementation of the full event-2 callback.

These modules are analysis-only and are not linked into the Android build. The frame-callback tests cover event dispatch, object +4 clearing, update ordering, progress advancement while the animation timer is gated, font measurement, wrap behavior, and guest DWORD arithmetic. The separate render-planner tests cover variant glyphs, ticker and ring geometry, hit regions/action IDs, text measurement and placement, and toggle state. No Android build or device test was performed.
