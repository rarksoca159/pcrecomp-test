# Game09 — Spin Reward

Callback: \`sub_00407270\` at \`0x00407270\` in \`SpinWin.exe\`.

Readable C:
- [\`spinwin_spin_reward.h\`](manual_c/spinwin_spin_reward.h)
- [\`spinwin_spin_reward.c\`](manual_c/spinwin_spin_reward.c)
- [\`test_spinwin_spin_reward.c\`](manual_c/test_spinwin_spin_reward.c)

## Selector behavior

On callback event 0, the original reads the transient selector at \`0x008EA734\`, copies its integer value to the resource object's float field at \`+0x7C\`, and dispatches:

| Selector | Original on-screen message | \`0x0041F5A4\` | \`0x008EAD34\` |
|---:|---|---:|---:|
| 0 | \`YOU WON AN EXTRA SPIN\` | +1 | −1 |
| 1 | \`YOU WON TWO EXTRA SPINS\` | +2 | −2 |
| 2 | \`YOU LOST YOUR SPIN\` | −1 | unchanged |
| Other | none | unchanged | unchanged |

The executable's string bytes at \`0x00423EA8\`, \`0x00423E84\`, and \`0x00423E64\` confirm the three messages. After the selector dispatch, event 0 clamps \`0x008EAD34\` to zero if its signed value is negative. It does not clamp \`0x0041F5A4\` in this callback.

The C state deliberately keeps the two numeric fields address-named. Their use elsewhere in the game is shared with other reward and matching callbacks, and this extraction does not assign a broader gameplay meaning to them.

## Update event

On callback event 1, the function checks \`0x008ED618\`. Only the exact value \`400\` enters the completion branch: it writes \`0xFFFFFFFF\` (signed −1) to \`0x008EAD38\` and passes the string at \`0x00423A38\` (\`Spin\`) to the game's label helper. Other event values and other progress values do not change state.

## C extraction boundary

The standalone module reconstructs the state writes, signed 32-bit counter wrap behavior, negative clamp, object \`+0x7C\` selector copy, and the event-1 completion gate. It reports the original message choice to the caller rather than invoking the game's display helpers (\`sub_00401010\`, \`sub_004028C0\`, and \`sub_004136B0\`). Hit-testing, rendering, and audio are not implemented here.

The code is analysis-only. It is not linked into the Android runtime, and no Android build/device test was performed for this module. The original PE routine was checked against both the supplied executable and the corresponding \`recomp_0000_part03.c\` output.
