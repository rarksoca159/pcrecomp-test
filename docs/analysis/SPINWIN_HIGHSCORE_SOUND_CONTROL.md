# Spin & Win — high-score sound and text-state control

This note reconstructs the auxiliary control near `0x00409F44` in `sub_00409A00`, plus the two helpers it invokes: `sub_00401770` and `sub_0040F350`. It is based on the supplied `SpinWin.exe`, the split instruction-level recomp output, and the import-address map. The readable C module is an analysis-only event planner and is not linked into the Android app.

## Control and activation gates

The clickable region is tested relative to the interaction object at `0x00917F84`:

| Property | Value |
|---|---:|
| Guest hit-test call | `0x00409F55` |
| Local rectangle | `(104, 398, 78, 27)` |
| Hit-test helper | `sub_0040B6B0` |
| Pressed-state helper | `sub_0040B680` |

The action occurs only after the hit test succeeds and the pressed-state helper returns nonzero. The C API receives those two outcomes as booleans; it does not run the original input helpers or render the visual control.

## Activated action order

At `0x00409F8C`, the guest executes these operations in order:

1. Reads the current channel value from `0x008EAD00` and calls `sub_00401070` to stop that channel.
2. Reads the sample handle from `0x008EA5CC` and calls `sub_00401010` to request playback.
3. Calls `sub_00401770` to run the guarded FMOD sample cleanup.
4. Calls `sub_0040F350(NULL)` to update the text-state marker without supplying replacement text.

No screen-label transition or game-mode change occurs in this activated branch; it then continues through the high-score screen update.

## Guarded FMOD cleanup (`sub_00401770`)

The helper first reads `0x004259D8`. If it is zero, it returns without freeing the sample handles and without closing FMOD. If nonzero, it calls the indirect target at `0x0041D1DC` once for each of the 62 sample-handle globals below, in this exact order. The import map identifies `0x0041D1DC` as `fmod.dll::_FSOUND_Sample_Free@4`. After the final free, it jumps through `0x0041D1E0`, identified as `fmod.dll::_FSOUND_Close@0`.

| Order | Global slot | Order | Global slot | Order | Global slot |
|---:|---:|---:|---:|---:|---:|
| 1 | `0x008EA5AC` | 22 | `0x004259F4` | 43 | `0x008EA5D4` |
| 2 | `0x008EA598` | 23 | `0x004259F0` | 44 | `0x008EA5A4` |
| 3 | `0x00425A14` | 24 | `0x00425A00` | 45 | `0x008EA5EC` |
| 4 | `0x008EA5E4` | 25 | `0x004259FC` | 46 | `0x004259B8` |
| 5 | `0x008EA5BC` | 26 | `0x00425A08` | 47 | `0x004259BC` |
| 6 | `0x008EA5C4` | 27 | `0x00425A04` | 48 | `0x004259D0` |
| 7 | `0x008EA5B0` | 28 | `0x00425A0C` | 49 | `0x004259D4` |
| 8 | `0x008EA568` | 29 | `0x00425A10` | 50 | `0x004259E0` |
| 9 | `0x008EA56C` | 30 | `0x008EA5D0` | 51 | `0x004259B4` |
| 10 | `0x008EA578` | 31 | `0x008EA5F0` | 52 | `0x004259B0` |
| 11 | `0x008EA5D8` | 32 | `0x008EA5E0` | 53 | `0x004259C0` |
| 12 | `0x008EA5CC` | 33 | `0x004259F8` | 54 | `0x008EA57C` |
| 13 | `0x008EA5B4` | 34 | `0x008EA594` | 55 | `0x008EA58C` |
| 14 | `0x008EA5B8` | 35 | `0x008EA588` | 56 | `0x008EA5A8` |
| 15 | `0x008EA564` | 36 | `0x008EA580` | 57 | `0x008EA55C` |
| 16 | `0x008EA59C` | 37 | `0x008EA5F8` | 58 | `0x008EA5C8` |
| 17 | `0x008EA584` | 38 | `0x008EA5F4` | 59 | `0x004259E4` |
| 18 | `0x004259CC` | 39 | `0x008EA574` | 60 | `0x008EA5E8` |
| 19 | `0x004259C4` | 40 | `0x008EA570` | 61 | `0x008EA590` |
| 20 | `0x008EA5C0` | 41 | `0x008EA5A0` | 62 | `0x008EA560` |
| 21 | `0x004259E8` | 42 | `0x008EA5DC` | | |

The slot `0x008EA5CC` used for playback is also item 12 in the subsequent free list. Thus, with the cleanup guard set, the code requests playback and then frees that sample as part of the same control action. `0x004259D8` is established by `sub_00401080` as the FMOD initialization guard: it is set to `0xFFFFFFFF` only after successful `FSOUND_Init`, and its two failure paths leave/write zero. `sub_00401770` does not clear it after freeing and closing audio. See [SPINWIN_AUDIO_INIT_GUARD.md](SPINWIN_AUDIO_INIT_GUARD.md) for the version gate, setter, failure branches, and both cleanup call sites.

## Nullable text update (`sub_0040F350`)

The caller pushes zero, so the helper's input pointer is NULL. In this case it skips the string scan and copy to `0x008ECF4C`, then always writes `0xFFFFFFFF` to `0x008ED568`. It does **not** zero or overwrite the existing bytes at `0x008ECF4C`. Other callers pass a non-NULL string; for those calls the helper copies the NUL-terminated string to that buffer before writing the same marker.

The extraction models only the observed NULL case: a write of `UINT32_MAX` to the marker address. It does not invent a semantic name for the marker or treat the string buffer as cleared.

## Readable C extraction and tests

`manual_c/spinwin_highscore_sound_control.c` exposes a deterministic planner. The caller supplies the hit-test outcome, button-gate outcome, cleanup-gate DWORD, current channel value, and the 62 sample-handle values. The result is an ordered list of requests:

- stop the channel and play the sample from `0x008EA5CC`;
- when `0x004259D8` is nonzero, free the sample handles in source order and close FMOD;
- write `UINT32_MAX` to `0x008ED568`.

The event planner does not invoke FMOD or touch the Android runtime. Eight strict-C11 tests cover activation gates, both cleanup-guard outcomes, every sample-free slot and ordering, the play-then-free relationship for `0x008EA5CC`, marker behavior, and control geometry.
