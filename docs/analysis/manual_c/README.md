# Spin & Win manual C recovery (analysis-only)

These small C files convert a few well-understood instruction-level functions into ordinary C so their behavior can be modified and tested independently.

They are **not** the original source, are not Ghidra output, and are not included in the Android build. The production recomp still uses the generated files under `android/app/src/main/cpp/reconstructed/c/recomp_0000_split/`.

## Recovered functions

| Manual C function | Original guest function | Evidence |
|---|---:|---|
| `spinwin_hit_test` | `sub_0040AB20` | Reverse scans 32 object pointers; rectangle fields at `+0x10`, `+0x14`, `+0x18`, `+0x1C`; returns first hit. |
| `spinwin_advance_key_states` | part of `sub_0040F000` | Key state 1 becomes 2; key state 3 becomes 0. |
| `spinwin_is_new_key_press` | `sub_0040EE60` | Returns true only for state 1, unless interaction gate or text-input mode is set. |
| `spinwin_update_clip_bounds` | `sub_0040D310` | Applies negative-edge filtering and client-bound clamping. |

## Build the small local test

From this directory:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_interaction.c test_spinwin_interaction.c \
  -o test_spinwin_interaction
./test_spinwin_interaction
```

The tests cover overlapping-object priority, half-open rectangle edges, key-state transitions, key-press gating, and clip-bound clamping. They validate this isolated reconstruction only; they do not verify equivalence of the entire game or Android runtime.

## Important limits

- The object type is inferred only through the fields read by the hit-test. Other fields are still unknown.
- The functions take normal host pointers and arrays. They do not directly dereference guest virtual addresses or replace the runtime memory model.
- The code uses widened arithmetic for rectangle edges to avoid C signed-overflow undefined behavior. The original x86 code wraps 32-bit arithmetic; the two should be compared with normal in-game dimensions before integrating.
- `SpinWinClipBounds` preserves values that the original function does not overwrite when given negative inputs.
