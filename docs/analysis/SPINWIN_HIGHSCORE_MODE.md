# Spin & Win — high-score screen mode selector

This note isolates the five-mode selection controls inside `sub_00409A00`. It is a behavior reconstruction from the supplied `SpinWin.exe` and its instruction-level recomp output, not original source. The standalone C module is analysis-only and is not linked into the Android build.

## Modes and embedded descriptions

The screen uses `0x008EA718` as the selected game-mode index. The confirmed values and description strings passed to `sub_004028C0` are:

| Mode value | Mode | Description string VA |
|---:|---|---:|
| 0 | Original Classic | `0x00424450` |
| 1 | Stairway | `0x00424400` |
| 2 | Memory | `0x00424394` |
| 3 | Marathon | `0x00424518` |
| 4 | Fortune | `0x004244B0` |

The five strings are embedded in the PE's data section. Their descriptions agree with the mode names and rules recovered in [the settings-global note](SPINWIN_SETTINGS_GLOBALS.md).

## Interactive regions

The code calls `sub_0040B6B0` with local rectangles relative to the UI object pointer at `0x00917F84`. The helper first requires that object to be the current interaction target (`0x008EC48C`), then checks the cursor against the half-open rectangle using the object's `+0x10/+0x14` origin and the supplied local rectangle. `sub_0040B680` separately applies the button-state gate.

| Guest call site | Local rectangle `(x, y, width, height)` | Action |
|---:|---:|---|
| `0x00409B8E` | `(24, 190, 144, 28)` | Confirm the selected basic mode, but only when `0x0041F5A0` is nonzero. |
| `0x00409C04` | `(42, 218, 110, 21)` | Advance the basic-mode selector and immediately apply the newly selected mode. |
| `0x00409CA4` | `(24, 251, 144, 28)` | Select Marathon (mode 3). |
| `0x00409D3F` | `(24, 299, 144, 28)` | Select Fortune (mode 4). |

## State transitions

### Three basic modes

`0x008EAF50` is the three-choice index. On an activated cycle control, the PE increments this DWORD, then performs a **signed** `new_index > 2` test; values greater than 2 wrap to 0. The routine resets `0x0041F5A0` to 0, writes `-1` to the pending selection field `0x008EAE84` and transition guard `0x008EA714`, and later consumes the pending flag.

The pending-selection block maps index 0 to Original Classic, 1 to Stairway, and every other value to Memory. It writes the selected mode to `0x008EA718`, copies the corresponding embedded description into the display text buffer through `sub_004028C0`, requests one mode-selection sound, resets `0x008EA714` to `-1`, and sets the high-score highlight rank `0x0041F5A8` to `-1`.

The cycle click itself also requests a sound before that mode-transition sound, so the full cycle path issues two `FSOUND_PlaySound(-1, sample)` requests using sample handle `0x008EA5E4`.

The separate confirmation region is gated by `0x0041F5A0 != 0`. When activated, it clears that result field, marks the mode selection pending, and reaches the same basic-mode commit path. It likewise produces a click sound and a mode-transition sound.

### Marathon and Fortune

The Marathon row writes action result 1 to `0x0041F5A0`; the Fortune row writes 2. Each row changes mode only when the selected mode differs from its target, or when the raw transition-guard field `0x008EA714` is zero. A change copies the matching description, requests one sound, sets the guard to `-1`, and invalidates the high-score highlight rank. Clicking the already selected direct mode while the guard is nonzero leaves the mode and rank unchanged, although the action-result field is still written.

## Readable C extraction

`manual_c/spinwin_highscore_mode.c` provides:

- an explicit five-mode enum and description lookup;
- a deterministic state transition for each of the four click actions;
- the original guest string addresses and sound-request count/channel/sample;
- no pointer polling, rendering, guest-memory access, or FMOD call.

The `activated` argument stands for the combined result of the original hover-region and button-state helpers. The module reports sound requests rather than playing audio itself.

Strict-C11 tests cover the three-mode wrap, signed increment behavior, confirmation gating, Marathon/Fortune direct selection, same-mode transition-guard behavior, description addresses, and invalid/no-activation handling.
