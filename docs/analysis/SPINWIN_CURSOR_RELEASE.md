# Spin & Win cursor release — `sub_0040ED50`

## Recovered behavior

This zero-argument, cdecl routine leaves the game's custom cursor-motion mode only when at least one of the two cursor consumers is active.

1. It checks the integer target at `0x008ECEF8` and the floating-point target at `0x008ECF38`. If both are zero, it returns without changing cursor state.
2. Otherwise, it clears both target pointers.
3. It restores the system pointer to the saved screen coordinate `(0x008ECE8C, 0x008ECE90)` with `SetCursorPos`.
4. It calls `ShowCursor(-1)`, which is a nonzero/TRUE argument and increments the Win32 cursor-visibility count.
5. It decrements the cursor-capture reference count at `0x008ECF44`. A positive remainder is retained. A zero or negative remainder calls `ReleaseCapture` and resets the counter to zero.

The generated block also contained the body of `sub_0040D2F0` as a tail-jump destination. That shared block performs the decrement / conditional `ReleaseCapture`; the new readable adapter expresses the same behavior directly instead of keeping a second copy of the lifted labels.

## Globals

| Address | Meaning |
| --- | --- |
| `0x008ECEF8` | Integer cursor-motion target pointer |
| `0x008ECF38` | Floating-point cursor-motion target pointer |
| `0x008ECE8C` | Saved screen X coordinate |
| `0x008ECE90` | Saved screen Y coordinate |
| `0x008ECF44` | Cursor-capture reference count |

## Integration and validation

The generated body is replaced by `runtime/win32hle/spinwin_cursor_release_entry.c`. The adapter uses the registered USER32 shims for `SetCursorPos`, `ShowCursor`, and `ReleaseCapture`, preserves the no-argument cdecl return, and mirrors the original zero-floor behavior of the reference counter.

The HLE selftest covers the inactive no-op, an active target with a remaining capture reference, and the final-release case. It also checks pointer clearing, restored coordinates, cursor visibility, return value, and stack cleanup.
