# sub_004045C0 — fourth-control decision and new-record path

The fourth right-side control in event 2 of sub_004045C0 is hit-tested at object-relative rectangle (560, 385, 59, 20). On hover, glyph 0x2E is drawn at (560, 385). A click requires the same active-object test and left-click gate used by the other menu controls.

After the hit and click checks pass, the original code follows these branches in order.

## 1. Existing status path: sub_00404340

If DWORD 0x0041F5A4 is nonzero, the callback calls sub_00404340 and returns.

sub_00404340 checks pointer 0x008EADDC. If it is null, it creates/registers an object through sub_0040B4D0 using global object storage at 0x008EADD8 and fixed bounds/parameters. If the pointer is already nonzero, it returns without creating another object.

The C helper reports this as SPINWIN_DOUBLE_PRIZE_SPECIAL_CALL_00404340; it does not execute the guest object constructor or registration.

## 2. Alternate input-reset path: sub_0040EFD0(-1)

If 0x0041F5A4 is zero but 0x008EAE7C is nonzero, the callback invokes sub_0040EFD0 with argument -1.

That helper only proceeds when 0x008ED564 is nonzero. It clears that gate, calls sub_0040EED0, then calls the registered callback at 0x008ECEF4 with -1 if the callback pointer is nonzero.

sub_0040EED0 clears a 64-DWORD input-state block beginning at 0x008ECD74 and resets associated input/cursor state globals. The C extraction reports the reset and optional callback request, but does not mutate the original guest input block or invoke the function pointer.

## 3. Top-ten result check: sub_004020B0

When both preceding conditions are false, the code calls:

sub_004020B0(0x008EA718, 0x008EAD34)

The first argument selects a ten-entry score array. The second is the current result value.

The array for mode m begins at 0x008EA608 + 40*m; the helper checks ten signed DWORDs. Its exact comparison is:

| Mode | Qualifies when the current result is… |
|---|---|
| 0–3 | strictly greater than at least one saved value |
| 4 | strictly less than at least one saved value |

Equality does not qualify. The helper returns -1 on the first qualifying entry, otherwise 0. The manual C API accepts the ten values for the selected mode as an input array rather than reading guest addresses.

## 4. No new result: free one object

If sub_004020B0 returns zero, the callback passes pointer 0x008EA590 to sub_00401010 and returns. The planner reports deletes_single_object_8ea590.

## 5. New result: release four objects and show "Prices"

If the result qualifies, the callback releases these pointer globals in the observed order:

1. 0x008EAD24
2. 0x008EACFC
3. 0x008EAD04
4. 0x008EAC40

It then writes -1 to 0x008EAD28 and 0x008EA738, and calls sub_004023E0 with the string at 0x004237F4, which is "Prices".

sub_004023E0 starts that message only when 0x008EA7B0 is zero. When available, it copies "Prices" to 0x008EAC94, clears 0x008EA750, writes -1 to 0x008EA7B0, and clears 0x008EB1B8 and 0x008EB1BC. The four pointer releases and the two -1 writes occur even when the message slot is already busy; only the message-start state is skipped.

The C extraction returns all four release addresses in order, both -1 writes, and whether the Prices-message slot is available. It does not free memory itself.

## Readable C and tests

- spinwin_double_prize_result_qualifies_as_record reproduces sub_004020B0 for modes 0–4 and ten signed scores.
- spinwin_double_prize_resolve_special_control reproduces the ordered status/alternate/record branches and returns explicit cleanup, input-reset, and Prices-banner requests.
- spinwin_double_prize_frame_render_plan calls that resolver when the fourth control is clicked and stores the result in fourth_control_result.

Strict-C11 tests cover strict greater/less comparisons, equality, all ten entries, signed values, invalid modes, the two higher-priority branches, input-reset gating, no-record object release, four-object cleanup ordering, global -1 writes, and busy/available Prices-banner behavior.

The new modules are analysis-only and are not linked into the Android build. The host renderer/runtime must still execute the returned frees, global writes, input reset, callback, and message updates. Controls 1 and 2 remain callback requests to sub_00403D60 and sub_00403F30; their own object callbacks are separate from this fourth-control reconstruction.


## The other two menu callbacks

The first and second right-side buttons do not directly award prizes. They ask the game to create one of two registered UI objects, but only if its object slot is currently empty:

| Button callback | Occupancy pointer | Object storage | Callback entry | Bounds (x, y, w, h) |
|---|---:|---:|---:|---:|
| sub_00403D60 | 0x008EAD8C | 0x008EAD88 | 0x00403DF0 | (166, 153, 309, 174) |
| sub_00403F30 | 0x008EAC5C | 0x008EAC58 | 0x00403FC0 | (166, 149, 309, 182) |

Both creation helpers call sub_0040B4D0 to initialize/register the object. If its occupancy pointer is already nonzero, the callback returns without creating a duplicate.

The first object's event callback, sub_00403DF0, draws glyph 0x51 as its panel/base. It has a close hit region at object-relative (280, 12, 18, 17), with glyph 0x50 on hover and 0x4F otherwise. Its close behavior includes the object fade/close helper sub_00403830; it also reacts to Escape (key 0x1B). The visible code additionally refreshes its associated resource/surface and cursor state.

The second object's event callback, sub_00403FC0, draws glyph 0x47 as its panel/base. It can draw glyph 0x4D from the 0x008EAD30 state and has a similar close hit region. It also contains three additional menu rows at object-relative rectangles (62,45,185,20), (62,73,185,20), and (62,101,185,20), rendered with glyphs 0x4A, 0x4B and 0x4C on hover. Row 1 has a precise gate: it takes the four-object cleanup and "Title" path only when 0x008EAC50 equals 2 and the float at 0x0041F5BC equals 255.0f. Otherwise it releases only 0x008EA590 and writes -1 to 0x008EAD30. Row 2 always releases the four result objects, sets 0x008EAD28 to -1, clears 0x008EAD30 and 0x008EAD10, starts the "Title" message if its slot is free, and fades the panel. Row 3 only fades the panel and clears 0x008EAD30.

The new spinwin_double_prize_popup_open_request helper records the correct object storage, occupancy slot, callback VA and rectangle for each opener. The event-2 render planner now emits this structured popup request after button 1 or 2 is clicked, and marks creation as suppressed when the matching occupancy slot is already filled. The C planner still does not instantiate the guest object or execute its event callback.


## Popup callback details

sub_00403D60 creates the first panel at (166,153) with size 309×174 if 0x008EAD8C is empty. Its event callback is sub_00403DF0. It draws base glyph 0x51, uses a close hit region (280,12,18,17) with 0x50/0x4F hover states, and can fade/close through sub_00403830 on the close-button click, a left-click, or Escape (0x1B). The callback also updates its resource and cursor state.

sub_00403F30 creates the second panel at (166,149) with size 309×182 if 0x008EAC5C is empty. Its event callback is sub_00403FC0. It draws base glyph 0x47 and optional glyph 0x4D when 0x008EAD30 is nonzero. It uses the same close-region shape and contains three menu rows:

| Row | Object-relative rectangle | Hover glyph | Click behavior observed |
|---:|---|---:|---|
| 1 | (62,45,185,20) | 0x4A | Depending on 0x008EAC50 and 0x0041F5BC, either releases the four result objects, sets 0x008EAD28 and 0x008EAD10 to -1, and starts the "Title" message, or releases 0x008EA590 and sets 0x008EAD30 to -1. |
| 2 | (62,73,185,20) | 0x4B | Releases the four result objects, sets 0x008EAD28 to -1 and 0x008EAD30/0x008EAD10 to zero, starts the "Title" message, and fades the panel. |
| 3 | (62,101,185,20) | 0x4C | Fades/closes the panel and clears 0x008EAD30. |

The "Title" message string is at 0x00423A0C and is routed through the same sub_004023E0 message helper as the fourth-control "Prices" message. These row callbacks remain within the original guest callback; the popup request helper only models object creation metadata.


## Readable popup event-step extraction

spinwin_double_prize_popup_callback_step models the deterministic event-2 results for both popup types. It returns base/hover glyphs, whether sub_00403830 should be called, the single-object or four-object release requests, the selected global writes, and the conditional Title-message request. Hit-test results and input edges remain explicit inputs so the helper does not invent the guest cursor or event system.


## Popup hit-test extraction

The hit-test rules are now reconstructed separately in `spinwin_double_prize_popup_hit_test`, with a composed entry point `spinwin_double_prize_popup_callback_step_from_hit_test` that sends derived hit flags into the previously extracted callback state model.

The helper preserves the original object-active test against 0x008EC48C. The cursor comes from 0x008ECB88 / 0x008ECB8C; object origin and full-panel dimensions come from offsets +0x10, +0x14, +0x18, and +0x1C. The rectangle helper at sub_0040ACB0 uses half-open boundaries, so the left/top edges are included and right/bottom edges are excluded.

| Region | Object-relative rectangle |
|---|---:|
| Both panels: close control | (280, 12, 18, 17) |
| Title row 1 | (62, 45, 185, 20) |
| Title row 2 | (62, 73, 185, 20) |
| Title row 3 | (62, 101, 185, 20) |

The click helper sub_0040AC80 accepts a click only when 0x008EC758 is zero, 0x008EC410 is nonzero, and 0x008EC768 is zero. This is distinct from the dismissal edge used by the info panel and title-panel outside-click branch: 0x008EC410 must be zero while 0x008EC768 is nonzero. The info callback applies that edge globally; the title callback applies it only when the full-panel rectangle test is false.

The new helper takes snapshots of those global values and cursor/object fields as inputs. It returns hover/click flags only; the composed helper passes them to the callback planner while leaving Escape and popup state values explicit. It still does not instantiate popup objects, mutate guest globals, perform object cleanup, or call the fade-close routine.

Strict-C11 tests cover each rectangle's half-open edges, all three title rows, inactive-object suppression, the separate click/dismiss gates, full-panel boundary behavior, and the composed callback-step path.


## Popup close-animation starter: sub_00403830

`sub_00403830(object, progress_pointer)` is a close-animation starter, not the popup-object destructor. It returns without action if either argument is null. It then compares the float at `progress_pointer` against `0.0f`; negative values and unordered/NaN values return unchanged. For zero (including negative zero) or positive progress, it releases the pointer in global `0x008EA5D4` through `sub_00401010`, then stores the exact float bit pattern `0xBC23D70A` (`-0.01f`) at the progress pointer.

The two callbacks pass different object fields:

| Popup | Caller | Progress field |
|---|---:|---:|
| Info panel | `sub_00403DF0` | object `+0x38` |
| Title panel | `sub_00403FC0` | object `+0x38` |

The startup initialization table associates global `0x008EA5D4` with the path `Audio/Scratch.ogg`. `sub_00403830` requests release of that handle but does not clear the global pointer. Its negative progress sentinel prevents the same object from releasing it again on subsequent close requests. The function does not free the popup object itself.

The adjacent drawing helper `sub_004035E0` consumes the same progress field. It returns for values at or above `1.0f`; otherwise it treats negative progress as progress plus `1.0f`, clamps to `[0,1]`, and derives the popup scale with `0.5 * (sin(progress * pi + pi/2) + 1)` before rendering. This is evidence that the `-0.01f` value is an animation-state marker, not a direct object-destruction command.

The new `spinwin_double_prize_popup_begin_close` API reports the progress-field offset, release request for `0x008EA5D4`, and the `-0.01f` write. It does not perform the release or mutate guest state. Tests cover null pointers, both popup offsets, negative and zero values, NaN, repeat-close behavior, and the exact release/write request.


## Popup animation update and registry removal

Both popup event callbacks (`sub_00403DF0` and `sub_00403FC0`) pass `this + 0x38` to `sub_00403480`. The title panel does not use `+0x40`; that offset is used by a different callback near `0x00403905`.

`sub_00403480` uses the frame delta from global `0x00917780` and the float constant at `0x0041D258` (`0.02f`). For nonnegative progress it adds `delta * 0.02f`, clamping values greater than `1.0f` to `1.0f`. For negative or unordered progress it subtracts the same amount. If the updated value is strictly below `-1.0f` (or unordered), it writes exactly `-1.0f` and calls `sub_0040B570` with the popup object. An exact result of `-1.0f` does not unregister until a later update moves it below the threshold.

The frame-delta value is prepared by `sub_00413830`: it computes a timer difference divided by four, keeps ordinary values in the range 1..32, and resets the timestamp when the clock wraps or the measured delta exceeds 32. `sub_00403480` consumes the already-prepared integer; the manual C helper accepts it as an explicit input instead of recreating the platform timer.

`sub_0040B570` is the unregister operation. It scans the 32 DWORD slots beginning at `0x008EC6D4`, clears every slot equal to the object, then makes one forward pass. When a slot is empty and the immediately following slot is non-null, it moves that one pointer left. This preserves pointer order; in malformed snapshots containing multiple separated holes, the single pass can leave a gap rather than repeatedly compacting the array. It finally writes zero to object field `+0x04`.

The manager `sub_0040B880` takes a 32-pointer snapshot from that registry and dispatches the object's callback only when both the pointer and its `+0x04` registration field are nonzero. Therefore clearing the registry entry and `+0x04` stops future frame dispatch. It does not free the object's storage: the two popup objects are static structures at `0x008EAD88` and `0x008EAC58`, and their opener functions use the `+0x04` field (`0x008EAD8C` / `0x008EAC5C`) as the occupied/registered check.

The readable helper `spinwin_double_prize_popup_lifecycle_step` returns the new progress value and the post-unregister 32-entry registry snapshot. It reports the `+0x04 = 0` write but never mutates guest memory or frees an object. Tests cover the opening/closing rate, strict `-1.0` threshold, NaN/unordered comparisons, duplicate references, and stable registry compaction.
