# sub_004045C0 event-2 rendering — 2× Prize frame

The event-2 branch of sub_004045C0 performs a sequence of background blits, bitmap-glyph draws, mouse hit tests, formatted text draws, and a final sub_00402870 progress-overlay call. The original binary is SpinWin.exe.

The readable extraction is spinwin_double_prize_frame_render_plan. It emits ordered render requests and control-hit results; it does not call DirectDraw or invoke the menu callbacks. This makes the visual layout independently testable without claiming to replace the entire event-2 callback.

## Background surface

The callback first calls sub_0040DFB0 with:
- destination origin (0, 0);
- source surface record from [0x008EA710 + 0x1C];
- source origin (0, 0);
- width from 0x008ECBA8;
- height from 0x008ECE84.

The planner returns this as the first background-blit request. The host still supplies the actual source-surface interface and blit implementation.

## Glyph layers

The frame variant at 0x008EA604 selects one of two four-glyph layers. Variant 1 draws glyphs 0x39–0x3C; variant 2 draws 0x3D–0x40. Both use these coordinates in draw order:

| Glyph slot | X | Y |
|---:|---:|---:|
| 0 | 52 | 78 |
| 1 | 327 | 78 |
| 2 | 52 | 78 |
| 3 | 52 | 346 |

Values greater than 2 are reset to zero after this branch. Other values are left unchanged.

The callback next draws glyph 0x11 at (0x008EAD44 + 156, 134).

The ticker at 0x008EA7B4 draws glyph trunc(counter / 50) + 0x35 at (216, 5) while the counter is below 80. Values greater than 1000 are reset to zero.

After the toggle-badge branch it always draws a mode marker, glyph `0x30 + 0x008EA718`, at `(3, 452)`, before processing the right-side menu controls.

## Rotating 28-glyph ring

The callback reads 28 DWORD glyph values from 0x008EAE8C. Each displayed glyph is the stored value plus one. The initial angle is:

\[
(0x008EAF58 - 0x008EACE8) \times 2\pi
\]

After each glyph the angle advances by the executable's 1/28 constant. The coordinate formulas recovered from the argument-push order are:

\[
x = 228 + 196\sin(\theta)
\]
\[
y = 253 + 196\cos(\theta)
\]

Each ring glyph uses 0.5 for both glyph size-adjust arguments; all other glyph draws in this callback use zero for those arguments. The first ring point at zero phase is therefore (228, 449).

## Toggle badge and menu hit regions

The toggle badge uses 0x008EB1C0 and the low seven bits of 0x008ED618:
- if the show flag is zero, glyph 0x2A is drawn at (467, 325);
- if the show flag is nonzero and (counter & 0x7F) > 64, glyph 0x2B is drawn at (467, 325);
- when that animated branch sees 0x008EACF8 == 0, it requests release of the pointer slot at 0x00425A14 and writes -1 to the toggle state; when the existing state is already nonzero, that branch leaves it unchanged;
- when the show flag is nonzero but the phase is 64 or below, the toggle state is cleared to zero and no badge glyph is drawn.
- when the show flag is zero, the branch draws glyph 0x2A and leaves the toggle state untouched.

The hit-test helper sub_0040B6B0 first requires the input object to match the active object at 0x008EC48C. It adds the tested rectangle offsets to the object's X/Y fields at +0x10/+0x14, then checks cursor globals 0x008ECB88/0x008ECB8C using half-open right/bottom edges.

The four tested rectangles are:

| Control | Object-relative rectangle | Hover glyph | Click result represented by C |
|---|---|---|---|
| 0 | (467, 325, 86, 86) | none beyond the toggle badge | only hit-tested when the show-toggle flag is nonzero; click sets the 0x008EB1C4 = -1 request flag |
| 1 | (560, 330, 59, 20) | glyph 0x2C at (560, 330) | request for sub_00403D60 and its info-panel creation descriptor |
| 2 | (560, 357, 59, 20) | glyph 0x2D at (560, 357) | request for sub_00403F30 and its title-panel creation descriptor |
| 3 | (560, 385, 59, 20) | glyph 0x2E at (560, 385) | resolves the status/input-reset/new-record branch documented in [the fourth-control notes](SPINWIN_DOUBLE_PRIZE_SPECIAL_CONTROL.md) |

The left_click_is_active input represents the original click gate (0x008EC758 == 0, 0x008EC410 == 0, and 0x008EC768 != 0). Control 0 is additionally gated by the show-toggle flag; controls 1–3 are not. The C planner reports the callback/action to dispatch; it does not execute it. For control 1 and 2, it also includes a structured popup request with the guest object slot, callback VA, bounds, and occupied-slot suppression.

## Status and credit text

The callback draws one centered status label, followed by the credit balance:

- If 0x008EAC3C is nonzero, the pending-credit label is formatted from 0x008EAD08 with %d, centered at (230, 363), character base 12. It blinks off while 0x008EACE0 is nonzero, 0x008EAF54 is below 384, and (0x008EAF54 & 0x7F) is greater than 64; the balance and multiplier glyph remain visible.
- Otherwise, when 0x008EA718 < 4, read the status value at 0x0041F5A4 and format it as "%d;" when the value is 1, or "%d:" otherwise; center at (228, 363) and use character base 12.
- When 0x008EA718 >= 4, format spins remaining from 0x008EAD34 using %d= when the value is 1, or %d< otherwise; center at (228, 363) and use character base 12.
- If 0x008EA7C0 is nonzero, draw multiplier glyph 0x2F at (214, 390).
- Format the balance at 0x008EAC4C using %d; measure it with sub_004121B0 using character base 2 and zero spacing, then draw it right-aligned at X 618 - signed_width, Y 286.

The text planner reuses spinwin_measure_bitmap_text_width and preserves the original signed interpretation of the returned DWORD for centering/right alignment.

The event finishes by calling sub_00402870, which draws the independent progress indicator. The planner represents this as the final progress-overlay request.

## Extraction boundary

The planner reconstructs the background parameters, all sub_00413120 glyph requests (including the mode marker), the rotating-ring math, text formatting/placement, all four hit rectangles, and the first three control callback identifiers. When control 3 is clicked, it calls the separate state resolver for the status/alternate/record branches and exposes its requested object releases and global writes in fourth_control_result. It does not execute the background blit, font renderer, sub_00402870, frees, or guest callbacks.

The event-2 case in spinwin_double_prize_frame_callback_step remains marked RENDER_PATH_UNMODELED because that callback still does not compose or invoke the planner. The first two controls now return structured panel-open requests, and the fourth control returns the separately reconstructed state/cleanup decision. The fourth control's decision logic is modeled separately, and the first two menu callbacks now return structured popup-creation requests. The host-side object creation, DirectDraw execution, frees, global writes and callback dispatch remain outside this analysis-only C module.

All new code is analysis-only and is not linked into the Android build. Strict-C11 tests cover variant glyphs, ticker bounds/reset, ring phase and positions, half-open hit regions, first three callback requests, fourth-control decision integration, text selection/measurement/placement, and toggle phase/state behavior. No Android build or device test was performed.
