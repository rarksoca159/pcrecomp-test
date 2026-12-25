# Spin & Win — prize-result dispatch and mode tables

This note follows the wheel-spin completion path in sub_004029B0. It separates the 28-position per-mode lookup, the 16-way result-to-resource switch, and the interaction callbacks that apply rewards. Resource names are proven literals; the visual meaning of every numbered graphic is not guessed from its filename.

## Sector lookup and orientation

At spin completion, the routine first computes and normalizes the final sector index into 0–27. It then reads the active mode's 28-DWORD result table backwards:

result_code = mode_results[27 - final_sector]

In the executable this is implemented from the buffer at 0x008EAE8C by forming 0x008EAEF8 - (sector * 4). The selected result code must be 0 through 15; a larger value takes the default path without selecting a resource.

The five source tables are copied into the runtime array by the mode setup routine at 0x004031C0:

| Mode | Mode name | Source table |
|---:|---|---:|
| 0 | Original Classic | 0x0041F5C4 |
| 1 | Stairway | 0x0041F634 |
| 2 | Memory | 0x0041F6A4 |
| 3 | Marathon | 0x0041F714 |
| 4 | Fortune | 0x0041F784 |

The following tables list the actual result code for each normalized sector index 0–27, already reversing the original source-array order to match the final sector lookup:

| Sector | Mode 0 | Mode 1 | Mode 2 | Mode 3 | Mode 4 |
|---:|---:|---:|---:|---:|---:|
| 0 | 2 | 7 | 0 | 2 | 7 |
| 1 | 7 | 14 | 1 | 7 | 0 |
| 2 | 3 | 3 | 2 | 3 | 10 |
| 3 | 1 | 3 | 3 | 1 | 2 |
| 4 | 15 | 5 | 2 | 15 | 3 |
| 5 | 0 | 9 | 1 | 0 | 2 |
| 6 | 12 | 3 | 0 | 12 | 6 |
| 7 | 9 | 3 | 1 | 9 | 0 |
| 8 | 2 | 4 | 2 | 2 | 5 |
| 9 | 5 | 10 | 3 | 5 | 2 |
| 10 | 1 | 2 | 2 | 1 | 11 |
| 11 | 11 | 2 | 1 | 11 | 0 |
| 12 | 3 | 6 | 0 | 3 | 9 |
| 13 | 6 | 12 | 13 | 6 | 1 |
| 14 | 1 | 2 | 0 | 1 | 10 |
| 15 | 13 | 2 | 1 | 13 | 3 |
| 16 | 0 | 8 | 2 | 0 | 14 |
| 17 | 10 | 15 | 3 | 10 | 0 |
| 18 | 3 | 1 | 2 | 3 | 15 |
| 19 | 15 | 1 | 1 | 15 | 1 |
| 20 | 14 | 9 | 0 | 14 | 6 |
| 21 | 9 | 10 | 1 | 9 | 2 |
| 22 | 1 | 1 | 2 | 1 | 5 |
| 23 | 8 | 1 | 3 | 8 | 1 |
| 24 | 2 | 11 | 2 | 2 | 11 |
| 25 | 4 | 13 | 1 | 4 | 2 |
| 26 | 0 | 0 | 0 | 0 | 9 |
| 27 | 6 | 0 | 13 | 6 | 1 |

Modes 0 and 3 use identical 28-entry tables. Modes 1, 2, and 4 have distinct layouts.

## Sixteen result codes

The jump table is at 0x00403144; its entries point to handlers between 0x00402DD2 and 0x00402EE0. Each handler passes the following literal resource name to sub_004136B0, which resolves the resource through the resource manager and stores the selected resource pointer in 0x008EEE8C.

| Result code | Handler | Resource literal | Additional write |
|---:|---:|---|---|
| 0 | 0x00402DD2 | Game12 | 0x008EA734 = 0 |
| 1 | 0x00402DE8 | Game12 | 0x008EA734 = 1 |
| 2 | 0x00402DF2 | Game12 | 0x008EA734 = 2 |
| 3 | 0x00402DFC | Game12 | 0x008EA734 = 3 |
| 4 | 0x00402E16 | Game01 | No selector write |
| 5 | 0x00402E26 | Game02 | No selector write |
| 6 | 0x00402E36 | Game03 | No selector write |
| 7 | 0x00402E46 | Game04 | No selector write |
| 8 | 0x00402E56 | Game05 | No selector write |
| 9 | 0x00402E66 | Game06 | No selector write |
| 10 | 0x00402E76 | Game07 | No selector write |
| 11 | 0x00402E86 | Game08 | No selector write |
| 12 | 0x00402E96 | Game09 | 0x008EA734 = 0 |
| 13 | 0x00402EAC | Game09 | 0x008EA734 = 1 |
| 14 | 0x00402EC6 | Game09 | 0x008EA734 = 2 |
| 15 | 0x00402EE0 | Game11 | No selector write |

Resource path literals are also present in the UI-object setup code: Graphics/Game09.gfx, Graphics/Game10.gfx, Graphics/Game11.gfx, and Graphics/Game12.gfx. The filenames identify the resource objects, not necessarily the user-facing prize description.

The auxiliary selector 0x008EA734 is a transient runtime DWORD. It is not one of the serialized settings.bin fields. Only the result handlers listed above assign it; other result handlers leave its previous value untouched. The code should therefore preserve this distinction instead of resetting it for all 16 cases.

## Reward callbacks that consume the auxiliary selector

The object setup routine at 0x0040A3D0 registers separate callbacks for the Game09, Game10, and Game11 resource objects:

| Object name | Resource path | Callback |
|---|---|---:|
| _Game09 | Graphics/Game09.gfx | 0x00407270 |
| _Game10 | Graphics/Game10.gfx | 0x00407370 |
| _Game11 | Graphics/Game11.gfx | 0x00407480 |
| _Game12 | Graphics/Game12.gfx | 0x004075A0 |

The code at 0x00407270 reads 0x008EA734 to decide the Game09 spin-count reward:

| Selector | Change to spins remaining (0x0041F5A4) | Fortune spin-count change (0x008EAD34) | Display string |
|---:|---:|---:|---|
| 0 | +1 | -1 | YOU WON AN EXTRA SPIN |
| 1 | +2 | -2 | YOU WON TWO EXTRA SPINS |
| 2 | -1 | No corresponding change | YOU LOST YOUR SPIN |
| 3 | No branch in this callback | No branch | No message in this callback |

The callback clamps the Fortune spin count to zero if it becomes negative. The selector-0 and selector-1 paths play the same reward sound; selector 2 uses a different sound. These operations describe callback behavior, not an assumption that every Game12 or Game09 result invokes that callback immediately.

The separate 0x00407370 callback reads the same selector as a credit reward:

| Selector | Credits added to 0x008EAC4C | Display string |
|---:|---:|---|
| 0 | 100 | - 100 CREDITS - |
| 1 | 250 | - 250 CREDITS - |
| 2 | 500 | - 500 CREDITS - |
| 3 | 750 | - 750 CREDITS - |

The callback uses different FMOD sample handles for the two lower and two higher reward tiers. The Game10 credit callback is registered during object setup, but the 16-entry wheel result table above does not directly select the Game10 resource.

The Game11 callback at 0x00407480 checks the saved raw DWORD at 0x008EA7C0. If it is zero, it displays THE 2x ICON DOUBLES YOUR PRIZE THE NEXT GAME. and writes 0xFFFFFFFF to the flag. If it is already nonzero, it displays YOU ALREADY OWN A 2x MULTIPLIER! THIS ROUND DIDN'T COST YOU A SPIN! and decrements the Fortune spin count. This confirms the Game11 double-prize/multiplier interaction.

For the broader resource registry—eight side games plus the Game09–Game12 special handlers—see [the Game01–Game12 callback catalog](SPINWIN_MINIGAME_CALLBACKS.md). This distinguishes the wheel's resource selection from the callback that later responds to player interaction.

## Readable C extraction

The table-driven mapping is implemented in [spinwin_prize_dispatch.h](manual_c/spinwin_prize_dispatch.h) and [spinwin_prize_dispatch.c](manual_c/spinwin_prize_dispatch.c), with tests in [test_spinwin_prize_dispatch.c](manual_c/test_spinwin_prize_dispatch.c).

The C function accepts a mode (0–4), a normalized sector (0–27), and returns the actual 0–15 result code, resource basename, and whether the original result handler writes the transient selector. It does not perform resource loading or execute callback side effects. Those remain separate host integration work.

The original instruction-level game runtime remains unchanged.
