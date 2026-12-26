# Spin & Win — high-score start, resume, and exit controls

This note isolates the saved-session controls and the exit-to-Title action inside `sub_00409A00`. It is a reconstruction from the supplied `SpinWin.exe` and the matching instruction-level recomp output. The readable C module is analysis-only; it is not linked into the Android build.

## Hit regions

Each rectangle is passed to `sub_0040B6B0` relative to the root interaction object at `0x00917F84`. The hit test requires that object to be the current interaction target (`0x008EC48C`) and applies a half-open rectangle. `sub_0040B680` then applies the button-state gate.

| Guest call site | Local rectangle `(x, y, width, height)` | Action/effect |
|---:|---:|---|
| `0x00409A8A` | `(25, 194, 142, 115)` | Resume the saved session when the saved-game marker is nonzero. |
| `0x00409B2A` | `(55, 310, 90, 20)` | Alternate/new-game control shown on the saved-session path; clears the saved-game marker. |
| `0x0040A09A` | `(286, 391, 249, 12)` | Exit to the Title label. |

The action argument to the C extraction represents the combined hit-test and pressed-state result. It does not poll the mouse or call the original UI helpers.

## Resume saved session

The branch at `0x00409A54` reads `0x008EAD10`. A zero value skips the resume-specific controls. A nonzero value enters the saved-session path.

When the resume region is activated, the code tests `0x0041F5AC` using a signed greater-than-zero comparison:

- **Positive:** call `sub_004031C0(0)`, request `FSOUND_PlaySound(-1, sample)` with the sample handle at `0x008EA57C`, stop the channel stored at `0x008EAD00`, then pass the embedded `Spin` string (`0x00423A38`) to `sub_004023E0`.
- **Zero or negative:** stop the channel at `0x008EAD00`, request playback of the button sample at `0x008EA5B0`, then call `sub_00401ED0`. That helper writes `2` to `0x008EA72C` and passes the embedded `Trial` string (`0x00423744`) to `sub_004136B0`.

The meaning of `0x0041F5AC` is not established by the executable analysis. This extraction preserves its observed signed `> 0` branch without assigning it a guessed license, trial-count, or entitlement meaning.

## Alternate/new-game control

This control is reached only from the nonzero saved-marker branch. When activated, the guest performs these operations in order:

1. Request playback of the sample handle at `0x008EA5E8`.
2. Clear the saved-game marker at `0x008EAD10`.
3. Request playback of the button sample at `0x008EA5B0`.

The code then continues through the rest of the high-score screen update. The C module emits these operations as ordered events; it does not initiate a new game itself.

## Exit to Title

The exit region is checked near the end of the function. On activation the guest:

1. Writes zero to `0x008EA738`.
2. Requests playback of the button sample at `0x008EA5B0`.
3. Passes the embedded `Title` string (`0x004237F4`) to `sub_004023E0`.
4. Calls the common screen housekeeping helper `sub_00402960` and returns.

The `sub_00402960` call is also made when the exit control is not activated. The C result therefore reports that housekeeping request for both outcomes, but only emits the state/audio/Title events for an activated exit.

## Readable C extraction

`manual_c/spinwin_highscore_navigation.c` provides a deterministic action planner for:

- saved-session resume and its two distinct `0x0041F5AC` outcomes;
- clearing the saved-session marker through the alternate/new-game control;
- exit-to-Title and its unconditional housekeeping request.

The result is an ordered event list containing the original sample handles, sound channel, guest string addresses, and guest function-call requests. It does not call FMOD, invoke `sub_004031C0`, modify guest memory, or transition the running game.

Ten strict-C11 tests cover request ordering, positive/zero/negative branch values, save-marker availability and clearing, exit flag clearing, the always-requested housekeeping call, exact hit rectangles, and invalid/no-activation handling.
