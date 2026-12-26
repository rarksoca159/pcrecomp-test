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


## Three popup objects and their virtual callbacks

The executable has three distinct static popup objects. Their openers, object storage, occupancy fields and first vtable callbacks are not interchangeable:

| Popup | Opener | Occupancy global | Object storage | Vtable | First callback | Bounds `(x,y,w,h)` |
|---|---:|---:|---:|---:|---:|---:|
| Glyph-0x46 info panel | `sub_00403D60` | `0x008EAD8C` | `0x008EAD88` | `0x0041D25C` | `0x004038D0` | `(166,153,309,174)` |
| Glyph-0x51 notice panel | `sub_00403F30` | `0x008EAC5C` | `0x008EAC58` | `0x0041D290` | `0x00403DF0` | `(166,149,309,182)` |
| Glyph-0x47 title-row panel | `sub_00404340` | `0x008EADDC` | `0x008EADD8` | `0x0041D294` | `0x00403FC0` | `(166,165,309,151)` |

`sub_00403D60` checks `0x008EAD8C` before registering `0x008EAD88`; its constructor body `sub_004038B0` writes vtable `0x0041D25C`, whose first entry is `sub_004038D0`. That callback draws glyph `0x46`, uses the common close box, and passes object `+0x40` as its transition-progress field.

`sub_00403F30` checks `0x008EAC5C` before registering `0x008EAC58`; its constructor body `sub_00403DD0` writes vtable `0x0041D290`. The first entry is `sub_00403DF0` (glyph `0x51` notice panel). The second DWORD at vtable `+0x04` is `sub_00403FC0`; this second entry is not the callback the generic object manager invokes during its normal first-entry dispatch.

`sub_00404340` checks `0x008EADDC` before registering `0x008EADD8`; its constructor body `sub_00403FA0` writes vtable `0x0041D294`, whose first entry is `sub_00403FC0`. This is the glyph-0x47 title-row panel with the three row controls. It is opened by the fourth-control status branch, not by the second event-2 menu button.

The `sub_00403FC0` row behavior remains as reconstructed: hover glyphs `0x4A`, `0x4B`, and `0x4C` for rows at `(62,45,185,20)`, `(62,73,185,20)`, and `(62,101,185,20)`; mode `0x008EAC50 == 2` plus float `0x0041F5BC == 255.0f` gates the row-1 Title path; row 2 performs the unconditional four-object Title cleanup; row 3 closes and clears `0x008EAD30`.

The event-2 frame-render planner's first menu button requests the glyph-0x46 info panel, and its second menu button requests the glyph-0x51 notice panel. The `spinwin_double_prize_popup_callback_step` state model covers the glyph-0x51 notice callback and the glyph-0x47 title-row callback. The glyph-0x46 `sub_004038D0` callback is cataloged separately and is not yet reconstructed in that callback-step helper.

The helper `spinwin_double_prize_popup_open_request` now returns the correct opener address, occupied global, static object address, first virtual callback and rectangle for all three popup kinds. It only describes registration; it does not instantiate an object or dispatch its callback.

## Popup hit-test extraction

The hit-test rules are now reconstructed separately in `spinwin_double_prize_popup_hit_test`, with a composed entry point `spinwin_double_prize_popup_callback_step_from_hit_test` that sends derived hit flags into the previously extracted callback state model.

The helper preserves the original object-active test against 0x008EC48C. The cursor comes from 0x008ECB88 / 0x008ECB8C; object origin and full-panel dimensions come from offsets +0x10, +0x14, +0x18, and +0x1C. The rectangle helper at sub_0040ACB0 uses half-open boundaries, so the left/top edges are included and right/bottom edges are excluded.

| Region | Object-relative rectangle |
|---|---:|
| Notice and title-row panels: close control | (280, 12, 18, 17) |
| Title row 1 | (62, 45, 185, 20) |
| Title row 2 | (62, 73, 185, 20) |
| Title row 3 | (62, 101, 185, 20) |

The click helper sub_0040AC80 accepts a click only when 0x008EC758 is zero, 0x008EC410 is nonzero, and 0x008EC768 is zero. This is distinct from the dismissal edge used by the info panel and title-panel outside-click branch: 0x008EC410 must be zero while 0x008EC768 is nonzero. The notice callback applies that edge globally; the title-row callback applies it only when the full-panel rectangle test is false. The glyph-0x46 panel has its own `spinwin_info_panel_hit_test` / `spinwin_info_panel_callback_step` extraction, because its five control regions and slider interactions differ from the notice/title-row callbacks.

The new helper takes snapshots of those global values and cursor/object fields as inputs. It returns hover/click flags only; the composed helper passes them to the callback planner while leaving Escape and popup state values explicit. It still does not instantiate popup objects, mutate guest globals, perform object cleanup, or call the fade-close routine.

Strict-C11 tests cover each rectangle's half-open edges, all three title rows, inactive-object suppression, the separate click/dismiss gates, full-panel boundary behavior, and the composed callback-step path.


## Popup close-animation starter: sub_00403830

`sub_00403830(object, progress_pointer)` is a close-animation starter, not the popup-object destructor. It returns without action if either argument is null. It then compares the float at `progress_pointer` against `0.0f`; negative values and unordered/NaN values return unchanged. For zero (including negative zero) or positive progress, it calls `sub_00401010` with the sample handle in global `0x008EA5D4`, then stores the exact float bit pattern `0xBC23D70A` (`-0.01f`) at the progress pointer. The thunk chain shows `sub_00401010` pushes channel `-1` and the sample handle before calling FMOD `FSOUND_PlaySound`; this is playback, not a release/free.

The two callbacks pass different object fields:

| Popup | Caller | Progress field |
|---|---:|---:|
| Glyph-0x46 info panel | `sub_004038D0` | object `+0x40` |
| Glyph-0x51 notice panel | `sub_00403DF0` | object `+0x38` |
| Glyph-0x47 title-row panel | `sub_00403FC0` | object `+0x38` |

The startup initialization table associates global `0x008EA5D4` with the path `Audio/Scratch.ogg`. `sub_00403830` plays that sample but does not clear the global pointer or free the sample. Its negative progress sentinel prevents the same close sound from playing again on subsequent close requests. The function does not free the popup object itself.

The adjacent drawing helper `sub_004035E0` consumes the same progress field. It returns for values at or above `1.0f`; otherwise it treats negative progress as progress plus `1.0f`, clamps to `[0,1]`, and derives the popup scale with `0.5 * (sin(progress * pi + pi/2) + 1)` before rendering. This is evidence that the `-0.01f` value is an animation-state marker, not a direct object-destruction command.

The `spinwin_double_prize_popup_begin_close` API reports the popup-specific progress-field offset, playback request for sample handle `0x008EA5D4`, and the `-0.01f` write. It does not play the sound or mutate guest state. Tests cover null pointers, both popup offsets, negative and zero values, NaN, repeat-close behavior, and the exact release/write request.




## Glyph-0x46 info-panel callback: sub_004038D0

The manual C extraction `spinwin_info_panel_callback_step` describes the five controls on the info panel at `0x008EAD88`. The panel uses the progress field at object `+0x40`; its static bounds are `(166,153,309,174)`. Its result includes the exact glyph draw origins: base glyph `0x46` at `(object_x-1, object_y-1)`, close glyph `0x4F/0x50` at base `+(280,12)`, display-mode glyph `0x48` at base `+(120,110)`, and accept glyph `0x4E` at base `+(102,139)`. The two slider marker glyphs `0x49` retain their separately calculated positions based on the current slider fractions.

| Control | Object-relative rectangle | Behavior |
|---|---:|---|
| Close | `(280,12,18,17)` | Glyph `0x50` on hover, otherwise `0x4F`; release-edge click requests close |
| SFX slider | `(120,45,169,16)` | Maps pointer X to 0..255, calls `FSOUND_SetSFXMasterVolume`, stores to `0x0041F070` |
| Music slider | `(120,80,169,16)` | Maps pointer X to 0..255, calls `FSOUND_SetVolume` for handles at `0x008EAC54` and `0x008EACD4` |
| Display mode | `(120,110,19,19)` | Reads desktop `BITSPIXEL` with `GetDeviceCaps(hdc,12)`; toggles only when return value is signed-greater-than 15 |
| Accept | `(102,139,93,20)` | Hover draws glyph `0x4E`; release edge plays accept sound and requests close |

Both sliders have separate object state fields (`+0x3C` and `+0x38`) and use the original press, held, and release gates. While held, each writes its clamped normalized fraction to `0x0041F5B4` or `0x0041F5B8`, then truncates fraction × 255 for the FMOD volume call. Marker glyph `0x49` is drawn after those writes using the updated fraction. The display toggle requests `sub_0040F520(24,0)` when `0x008ED55C` is nonzero, otherwise `sub_0040F520(16,-1)`; the toggle is skipped for desktop depths of 15 bpp or less.

The panel's intro, slider-release, accept, and close sounds all go through `sub_00401010`, which is FMOD `FSOUND_PlaySound(-1, sample)`. The associated sample-handle globals are `0x008EA5DC`, `0x008EA5E4`, `0x008EA5B0`, and `0x008EA5D4`, respectively. They are not freed by those call sites. The close path writes `-0.01f` to object `+0x40`; the intro path clears that progress field to zero. The callback does not clear its pending-show flag at object `+0x08`; after the virtual callback returns, the generic manager `sub_0040B880` writes zero to `object + 0x08` at `0x0040B910`. That manager-side write makes the intro request one-shot.

The outside-dismissal branch follows `sub_0040B6F0` exactly: that helper returns false both when the info-panel object is not the current object at `0x008EC48C` and when the cursor is outside the object's full-panel rectangle. The caller does not add a second active-object check; when the helper returns false, it requests the close animation if `0x008EC410 == 0` and `0x008EC768 != 0`. This is why an inactive info-panel callback can still request dismissal on that input edge, even when the cursor is geometrically inside its rectangle. This branch does not test `0x008EC758`. The Escape input passed to the C model is the result of `sub_0040EE60(0x1B)`, which is suppressed while either `0x008ECB80` or `0x008ED564` is nonzero; it is not an unfiltered raw-key snapshot.

The C extraction returns render/input/audio/display requests. It does not invoke FMOD, call the display-mode helper, draw glyphs, or mutate guest memory; it remains analysis-only and is not wired into the Android runtime.


## Shared popup transition outline: sub_004035E0

All three popup callbacks call `sub_004035E0` with the object and its animation-progress pointer. The glyph-0x46 info panel passes `this + 0x40`; the glyph-0x51 notice and glyph-0x47 title-row panels pass `this + 0x38`.

The helper returns for null pointers or progress `>= 1.0f`. For other values it applies the x87 normalization sequence: negative values are increased by 1.0, then values below zero are clamped to zero; unordered/NaN values follow the negative branch and clamp to zero. It calculates:

`scale = 0.5 * (sin(progress * 3.1415927 + 1.5707964) + 1.0)`

The constants are the binary32 values stored at `0x0041D21C`, `0x0041D218`, and `0x0041D214`. Scaled width/height are truncated toward zero by `sub_004142EC`; the destination center is object origin plus the truncated half-size.

The renderer issues six `sub_0040DF50(x,y,width,height,color)` calls. That helper emits four one-pixel edges through `sub_0040DE30`, which intersects each edge with the current clip rectangle and performs a DirectDraw color-fill Blt. The six outlines are:

| Call | RGB | Offset from center | Dimensions from original-minus-scaled |
|---:|---:|---:|---:|
| 1 | (160,100,16) | (0,0) | (+1,+1) |
| 2 | (216,152,72) | (1,1) | (−1,−1) |
| 3 | (216,152,72) | (2,2) | (−3,−3) |
| 4 | (216,152,72) | (3,3) | (−5,−5) |
| 5 | (160,100,16) | (4,4) | (−7,−7) |
| 6 | (0,0,0) | (5,5) | (−9,−9) |

The packed colors use `sub_00410200`, already represented by `spinwin_pack_rgb_for_depth`. `sub_0040DE30` also retries `DDERR_WASSTILLDRAWING` and restores the surface on `DDERR_SURFACELOST`; those platform interactions are not part of the transition-render request model.

The new `spinwin_double_prize_transition_render` module returns the normalized progress, easing scale, truncated geometry, and all six outline calls. It is analysis-only and does not issue DirectDraw operations.

## Popup animation update and registry removal

The glyph-0x46 info callback `sub_004038D0` passes `this + 0x40` to `sub_00403480`. The glyph-0x51 notice callback `sub_00403DF0` and glyph-0x47 title-row callback `sub_00403FC0` pass `this + 0x38`.

`sub_00403480` uses the frame delta from global `0x00917780` and the float constant at `0x0041D258` (`0.02f`). For nonnegative progress it adds `delta * 0.02f`, clamping values greater than `1.0f` to `1.0f`. For negative or unordered progress it subtracts the same amount. If the updated value is strictly below `-1.0f` (or unordered), it writes exactly `-1.0f` and calls `sub_0040B570` with the popup object. An exact result of `-1.0f` does not unregister until a later update moves it below the threshold.

The frame-delta value is prepared by `sub_00413830`: it computes a timer difference divided by four, keeps ordinary values in the range 1..32, and resets the timestamp when the clock wraps or the measured delta exceeds 32. `sub_00403480` consumes the already-prepared integer; the manual C helper accepts it as an explicit input instead of recreating the platform timer.

`sub_0040B570` is the unregister operation. It scans the 32 DWORD slots beginning at `0x008EC6D4`, clears every slot equal to the object, then makes one forward pass. When a slot is empty and the immediately following slot is non-null, it moves that one pointer left. This preserves pointer order; in malformed snapshots containing multiple separated holes, the single pass can leave a gap rather than repeatedly compacting the array. It finally writes zero to object field `+0x04`.

The manager `sub_0040B880` takes a 32-pointer snapshot from that registry and dispatches the object's callback only when both the pointer and its `+0x04` registration field are nonzero. Therefore clearing the registry entry and `+0x04` stops future frame dispatch. It does not free the object's storage: the three popup objects are static structures at `0x008EAD88`, `0x008EAC58`, and `0x008EADD8`. Their opener helpers use the adjacent `+0x04` globals (`0x008EAD8C`, `0x008EAC5C`, and `0x008EADDC`) as their occupied/registered checks.

The readable helper `spinwin_double_prize_popup_lifecycle_step` returns the new progress value and the post-unregister 32-entry registry snapshot. It reports the `+0x04 = 0` write but never mutates guest memory or frees an object. Tests cover the opening/closing rate, strict `-1.0` threshold, NaN/unordered comparisons, duplicate references, and stable registry compaction.
