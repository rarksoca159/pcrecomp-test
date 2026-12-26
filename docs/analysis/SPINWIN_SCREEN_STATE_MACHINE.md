# Spin & Win — screen state machine and resource flow

This note reconstructs the screen-name resolver, graphics-resource selection, screen-entry dispatcher, deferred Loading gate, and the two per-frame dispatch phases from the supplied PE32 executable (image base 0x00400000). The matching readable-C module is an analysis-only event planner; it does not execute guest code or mutate the Android runtime.

## Screen-name resolver — sub_00407E60

The resolver first writes selector 3 to 0x008EAC50, then obtains the active resource name through sub_0040CF60. It compares that name against five embedded strings using the executable's case-insensitive string-comparison helper:

| Selector | Resource name | String address |
|---:|---|---:|
| 0 | Loading | 0x00424118 |
| 1 | Trial | 0x00423744 |
| 2 | Spin | 0x00423A38 |
| 4 | Title | 0x00423A0C |
| 5 | Prices | 0x004237F4 |
| 3 | Default / no match | — |

If the active name pointer is null, the selector remains 3 and the board-index global is not touched. If the resolved selector is still 3 and a name exists, the routine first writes -1 to 0x008EAD1C. For names at least six bytes long, it sign-extends bytes at offsets 4 and 5 and calculates:

    board_index = byte[4] * 10 + byte[5] - 0x210

There is no digit validation. Consequently, Game01 yields 1, Game12 yields 12, and other characters are processed arithmetically rather than rejected. A name shorter than six bytes leaves the board index at -1.

## Resource-file selection — sub_0040A500

The resource loader calls the resolver, clears both resource-handle globals (0x008EA710 and 0x008EA600), and loads the files selected by the resulting screen value through sub_0040C510.

| Selector | Screen | Resource path | Destination handle global |
|---:|---|---|---:|
| 0 | Loading | Graphics/Loading.gfx | 0x008EA710 |
| 1 | Trial | Graphics/Trial.gfx | 0x008EA710 |
| 1 | Trial | Graphics/Trial2.gfx | 0x008EA600 |
| 2 or 3 | Spin / Game | Graphics/Backdrop.gfx | 0x008EA710 |
| 2 or 3 | Spin / Game | Graphics/Sprites.gfx | 0x008EA600 |
| 4 | Title | Graphics/TitleBG.gfx | 0x008EA710 |
| 4 | Title | Graphics/Title.gfx | 0x008EA600 |
| 5 | Prices | Graphics/PricesBG.gfx | 0x008EA710 |
| 5 | Prices | Graphics/Prices.gfx | 0x008EA600 |

The selector-3 fallback deliberately shares the Backdrop/Sprites resource pair with selector 2. The separate board index chooses a later board-specific object; it does not select another pair of .gfx files here.

## Screen-entry dispatcher — sub_0040A600

Every entry first resolves the current name, then clears four per-entry globals in this order:

1. 0x008EAD08
2. 0x008EAC3C
3. 0x008EACE0
4. 0x008EB1C0

The selector-specific work follows those resets:

| Selector | Entry work after the four resets |
|---:|---|
| 0 — Loading | Calls sub_00407F50, which writes 0 to completed-resource counter 0x008EADCC. |
| 1 — Trial | Calls sub_00407FE0. |
| 2 — Spin | Creates the shared graphic object using handle 0x008EA720, calls sub_00402390, then creates the Spin object from handle 0x008EAC2C at (133, 165). If raw global 0x008EAD20 equals -1, it then calls sub_004023B0 and clears 0x008EAD20 to zero. |
| 3 — Game | Creates the shared graphic object using handle 0x008EA720, calls sub_00402390, then creates one board object if 0x008EAD1C is in 1..12. |
| 4 — Title | Calls sub_004099A0, then sub_00402390, then sub_004023B0. |
| 5 — Prices | Calls sub_00408310, then sub_00402390, then sub_004023B0. |

The twelve board-index-to-handle mappings are:

| Board | Handle global | Board | Handle global |
|---:|---:|---:|---:|
| 1 | 0x008EACF4 | 7 | 0x008EAD2C |
| 2 | 0x008EAE88 | 8 | 0x008EA744 |
| 3 | 0x008EAD18 | 9 | 0x008EACE4 |
| 4 | 0x008EA728 | 10 | 0x008EA724 |
| 5 | 0x008EA7BC | 11 | 0x008EA7B8 |
| 6 | 0x008EAC48 | 12 | 0x008EAC44 |

The Spin-only gate at 0x008EAD20 is distinct from the Game board index at 0x008EAD1C. A Spin entry may process the gate and clear it; a Game entry does not use that gate. An invalid Game board index does not fall back to the Spin branch and does not cause a board-object creation.

The sub_00412B40 calls construct/register entries in the pooled resource-object table (count at 0x008ED5E0, records based at 0x008EF728, with a 0x140-byte stride), resolve or attach the associated named resource, initialize the object fields, and invoke its initializer callback. The planner represents these as CREATE_GRAPHIC_OBJECT events. It does not allocate the guest objects, register them, or draw a surface itself.

## Deferred Loading work — sub_00407F60

The Loading update is called from the primary frame phase. It returns while the signed completed-resource counter 0x008EADCC is 4 or less. Once the count is greater than four:

1. If 0x008EACDC is zero, it calls FMOD initialization through sub_00401080.
2. Immediately after that call, it writes -1 to 0x008EACDC, without testing whether FMOD initialization succeeded. This is a one-shot attempt gate, not the FMOD success guard at 0x004259D8.
3. If the signed frame-time value at 0x008ED618 is greater than 0x4E2 (1250), it calls sub_004136B0 with the Title string address 0x00423A0C.

That last call sets the active label/resource name; it is not a direct write to 0x008EAC50. Name resolution and resource loading remain separate stages. The Loading drawing callback sub_00407FA0 draws the current loading content and increments 0x008EADCC once per callback.

## The two frame phases

### Primary phase — sub_0040A890

The function increments 0x008EA7B4, calls shared update sub_0040A180, then dispatches by selector:

| Selector | Calls after shared update |
|---:|---|
| 0 — Loading | sub_00407F60 |
| 1 — Trial | sub_0040A900 (currently an immediate return) |
| 2 — Spin | sub_00402440 |
| 3 — Game | sub_00402440 |
| 4 — Title | sub_004099F0, then sub_00402440 |
| 5 — Prices | sub_004087E0, then sub_00402440 |

### Secondary phase — callback tail of sub_0040A910

Before the selector-specific tail, sub_0040A910 has shared Spin/Game-only work for selectors 2 and 3. The separate shared Spin/Game hover-animation extraction now reconstructs its 0x008EAD3C progress update, mode-specific sprite draw request, both pointer regions and root-object hover gate. The screen-state planner below continues to model the later selector-specific callback tail:

| Selector | Callback tail |
|---:|---|
| 0 — Loading | sub_00407FA0 |
| 1 — Trial | sub_00408020 |
| 2 — Spin | sub_00403190, then sub_004024B0 |
| 3 — Game | sub_00403190, then sub_004024B0 |
| 4 — Title | sub_00409A00, sub_00403190, then sub_004024B0 |
| 5 — Prices | sub_004088D0, sub_00403190, then sub_004024B0 |

The primary and secondary functions are called from separate points in the main frame loop (0x00413C19 and 0x00413DD1, respectively). They are not a single selector switch.

## Readable-C extraction and limits

manual_c/spinwin_screen_state_machine.c exposes separate planners for name resolution, resource-file lookup, screen entry, deferred Loading work, and the two frame phases. Plans are ordered events with original guest addresses, raw arguments, and global destinations. This makes the call sequence testable without treating unknown helper routines as understood implementations.

The string comparator is modeled for ASCII case folding; locale-specific behavior outside ASCII is not reproduced. Guest addresses are retained as constants. sub_00402390, sub_004023B0, sub_00402440, sub_004024B0, and the screen callbacks remain address-labelled requests in this module. The shared Spin/Game block is extracted separately by spinwin_shared_screen_hover_step; that module returns the sub_00413120 sprite draw request rather than executing it. No Android runtime files are changed or linked to these analysis modules.

Build and run the strict-C11 tests from manual_c:

    cc -std=c11 -Wall -Wextra -Werror -pedantic \
      spinwin_screen_state_machine.c test_spinwin_screen_state_machine.c \
      -o test_spinwin_screen_state_machine
    ./test_spinwin_screen_state_machine

The current test file contains 21 tests covering name parsing, resource mapping, every screen-entry branch, the separate Spin gate, Loading thresholds and one-shot behavior, and both frame-dispatch phases.
