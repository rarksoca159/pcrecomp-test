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
