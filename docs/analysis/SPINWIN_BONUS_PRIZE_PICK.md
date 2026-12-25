# Game10 — Bonus Prize Pick

Callback: \`sub_00407370\` at \`0x00407370\` in \`SpinWin.exe\`.

Readable C:
- [\`spinwin_bonus_prize_pick.h\`](manual_c/spinwin_bonus_prize_pick.h)
- [\`spinwin_bonus_prize_pick.c\`](manual_c/spinwin_bonus_prize_pick.c)
- [\`test_spinwin_bonus_prize_pick.c\`](manual_c/test_spinwin_bonus_prize_pick.c)

## Selector behavior

On callback event 0, the original reads transient selector \`0x008EA734\` and copies its integer value to the resource object's float field at \`+0x7C\`. It then applies exactly one matching reward:

| Selector | Added to \`0x008EAC4C\` | Original credit text | UI refresh source |
|---:|---:|---|---:|
| 0 | +100 | \`- 100 CREDITS -\` | \`0x008EA5D0\` |
| 1 | +250 | \`- 250 CREDITS -\` | \`0x008EA5D0\` |
| 2 | +500 | \`- 500 CREDITS -\` | \`0x008EA5F0\` |
| 3 | +750 | \`- 750 CREDITS -\` | \`0x008EA5E0\` |
| Other | 0 | none | none |

The strings are stored at \`0x00423F20\`, \`0x00423F04\`, \`0x00423EE8\`, and \`0x00423ECC\`, respectively. These were read from the supplied PE file. The credit amount is accumulated with the original 32-bit DWORD wrap behavior.

The UI-refresh source column identifies the guest global whose current object pointer is passed to \`sub_00401010\`; the C module returns that guest address to the caller instead of invoking the original helper. The original then passes the credit-text address and a zero argument to \`sub_004028C0\`.

## Update event

On callback event 1, the function checks \`0x008ED618\`. Only the exact value \`500\` causes it to pass the string at \`0x00423A38\` (\`Spin\`) to \`sub_004136B0\`. No credit is added in this event branch.

## C extraction boundary

The standalone C implementation reconstructs the selector copy, four exact credit additions, 32-bit accumulator wrap, selector-specific refresh source, text addresses, and the event-1 progress-500 label request. It reports the original helper inputs to the caller rather than calling the game's display/update helpers.

The C module is analysis-only. It is not linked into the Android runtime, and no Android build/device test was performed for it. The callback was checked against the supplied \`SpinWin.exe\` and the corresponding instruction-level \`recomp_0000_part03.c\` output.
