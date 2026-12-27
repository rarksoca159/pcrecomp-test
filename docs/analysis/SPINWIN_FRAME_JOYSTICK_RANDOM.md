# Spin & Win — frame input, joystick polling and random-state initialization

This note records the next three consecutive functions reconstructed from the original `SpinWin.exe` and integrated as readable HLE C entries.

## `sub_0040F000` — per-frame input update

The routine polls the desktop cursor with `GetCursorPos`. In windowed mode (`0x008ED55C == 0`) it converts the point with `ScreenToClient(hwnd=0x008ECBA4)`; in fullscreen mode it keeps screen coordinates. If cursor polling fails, the previous point at `0x008ECB88/0x008ECB8C` is preserved. In every case it clears the one-frame input-changed flag at `0x008ECE7C`.

When text entry is inactive (`0x008ED564 == 0`), the 256-byte key table at `0x008ECD74` advances state 1 to 2 and state 3 to 0. Other values are left untouched.

When text entry is active, the priority is Return, Escape, then Backspace:
- Return completes the session with callback result 0.
- Escape completes it with callback result -1.
- Backspace removes one byte when the current length is positive, writes a NUL at the new end, consumes the Backspace state, and returns without processing other keys that frame.
- Otherwise the routine scans virtual keys from 0 through 255. A state-1 key is consumed before checking available buffer space. The key is translated by `sub_0040EF10`; the signed byte must be no greater than `0x008ECEEC` and at least ASCII space. Accepted bytes append in ascending virtual-key order and are followed by a NUL. The maximum-length test preserves one byte for that terminator.

The adapter is `runtime/win32hle/spinwin_frame_input_entry.c`. It calls the existing text-translation and text-completion C entries through temporary guest cdecl frames. Regression coverage exercises cursor coordinate conversion, fullscreen handling, failed polling, key-state transitions, translated text, Backspace priority, and Return callback dispatch.

## `sub_0040F160` — joystick state mask

The parameter is normalized to joystick ID 0 or 1 and passed to WinMM `joyGetPos` with a 16-byte `JOYINFO`. Any nonzero WinMM result produces a zero mask. On success, the function returns:
- bit 0 when X is below `0x36B0` (14,000);
- bit 1 when X is above `0xC350` (50,000);
- bit 2 when Y is below `0x36B0`;
- bit 3 when Y is above `0xC350`;
- bits 4, 5, and 6 for `wButtons` bits 0, 1, and 2.

Both axis comparisons are strict: values exactly 14,000 or 50,000 do not trigger a direction. The WinMM host currently reports `JOYERR_UNPLUGGED` by default, so normal Android operation returns zero unless a joystick provider is added later. The adapter is `runtime/win32hle/spinwin_joystick_poll_entry.c`; tests replace the IAT target with a controlled WinMM shim to cover both unplugged and successful reads.

## `sub_0040F1F0` — pseudo-random table initialization

The input is a cdecl 64-bit floating-point seed. A negative seed is reflected as `0.147328926107 - seed`. A seed at least 1 is repeatedly multiplied by `0.0817835148503` until it is below 1.

The routine then generates 34 values:
```c
value = (sqrt(seed) + 0.147328926107) * 46.1063140045;
seed = value - floor(value);
```

The `floor` is significant. The original calls `sub_00414BB2`, whose PE code sets the x87 control word from global `0x00424D00 = 0x173F`, then calls `FRNDINT`. The rounding-control bits in `0x173F` select round-down; it is not round-to-nearest. The HLE adapter records the same control-word side effect in `g_fpu_cw`.

Each generated double is stored at `0x008ECCC8 + i*4`, so consecutive 8-byte stores overlap by one DWORD. The resulting 17-entry state table is built from the low DWORD of each generated value. At completion the routine clears `0x008ECD54`, sets `0x008ECD58 = 10`, and initializes the 64-bit accumulator at `0x008ECD60` to the double bit pattern `0x3FF8000000000000` (1.5).

The adapter is `runtime/win32hle/spinwin_random_seed_entry.c`. Its selftest checks every one of the 34 written low DWORDs for seed 0.7, the overlapping four-byte stride, the accumulator reset, the x87 control-word side effect, preserved registers, and cdecl stack cleanup.

## Build/test integration

All three generated bodies are now supplied by their corresponding runtime C entries and included in both the Android HLE object target and the DirectDraw/HLE selftest build. The tests invoke the same entry functions used by the runtime, not only analysis-only pseudocode.
