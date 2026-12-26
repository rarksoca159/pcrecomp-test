# Spin & Win input update (`sub_0040F000`)

## Cursor polling

The function first calls the imported `GetCursorPos` with a stack-local POINT. If the call fails, the two stored cursor globals remain unchanged and execution continues.

When the fullscreen flag at `0x008ED55C` is zero, it calls `ScreenToClient` with the HWND stored at `0x008ECBA4`. In fullscreen mode it skips that conversion. It then copies the POINT values to:

- `0x008ECB88`: cursor X
- `0x008ECB8C`: cursor Y

The return value from `ScreenToClient` is not checked; the code stores the POINT regardless. The C model therefore receives the coordinates as they stand after that API call rather than gating the write on its BOOL result.

At `0x0040F047`, it clears `0x008ECE7C` every update, even when cursor polling fails.

## Normal keyboard update

When `0x008ED564 == 0`, the function walks all 256 virtual-key entries in ascending order. It applies exactly:

| Old byte | New byte |
|---:|---:|
| 1 | 2 |
| 3 | 0 |
| Anything else | unchanged |

This is the same per-frame transition already isolated in `spinwin_advance_key_states`. The keyboard table itself is populated by the WNDPROC key-down/key-up handlers; `sub_0040F000` does not poll all key states with `GetAsyncKeyState` or an equivalent API.

## Text-input mode

A nonzero `0x008ED564` switches the update into a separate text-entry path. It does not run the normal 1→2 / 3→0 key-state transition.

The three special keys are tested in strict priority order and each one returns from this update immediately:

1. **Return (virtual key 0x0D):** calls `sub_0040EFD0(0)`, clears the Return state byte, and returns.
2. **Escape (0x1B):** calls `sub_0040EFD0(-1)`, clears the Escape state byte, and returns.
3. **Backspace (0x08):** when the signed text length at `0x008ECEF0` is positive, decrements it and writes a NUL at the new end of the buffer pointed to by `0x008ECF48`; it always clears the Backspace state and returns.

The accept/cancel helper `sub_0040EFD0` clears `0x008ED564`, calls `sub_0040EED0` (the 256-byte key-table plus nine-DWORD reset), then calls the callback at `0x008ECEF4` only when that pointer is nonzero. Return passes callback argument 0; Escape passes -1.

If none of the special keys is pressed, the function scans virtual keys 0..255. Each entry equal to 1 is cleared before further processing. It then checks the text limit: signed `text_length` must be strictly below signed `text_max_length - 1`, preserving one byte for the terminating NUL. Only keys below this limit are passed to `sub_0040EF10`.

That translation is now reconstructed by `spinwin_translate_virtual_key` (`sub_0040EF10`). For each eligible key the helper calls, in order, `GetKeyboardLayout(0)`, `GetKeyboardState`, `MapVirtualKeyExA(vk, 0, hkl)`, and `ToAsciiEx(vk, scanCode, keyState, &word, 0, hkl)`. If `GetKeyboardState` fails, it returns zero immediately. A zero scan code does not stop the final call. The `ToAsciiEx` return is checked only for equality with zero; any nonzero value proceeds to the WORD check. Only WORD results from `0x0000` through `0x00FF` are returned in AL. The update then applies its signed-byte maximum check at `0x008ECEEC` and rejects values below ASCII space (`0x20`). Accepted bytes are written at the current length, followed by a NUL, and the length is incremented. Key scanning is in ascending virtual-key order.

## Text-input setup

The input globals used here are initialized by `sub_0040EF80`. See [the complete setup reconstruction](SPINWIN_TEXT_INPUT_SETUP.md) for the original five arguments, NUL scan and the mouse-move option. The portable setup helper writes those fields into the same `SpinWinInputUpdateState` consumed below.

## C reconstruction boundary

`spinwin_input_update_step` models the cursor result, keyboard-state transitions, special-key priority, text-length guard, and text-buffer writes. The cursor calls remain adapter inputs. Text translation is wired to the separate `spinwin_translate_virtual_key` module, whose four Win32 API calls are injectable function pointers so their exact order, arguments, and failure paths can be tested without requiring Windows.

Callback invocation, WNDPROC delivery, and Win32 API calls remain requests/adapters; the module does not call guest callbacks or mutate fixed guest virtual addresses. Host-side buffer bounds are checked to avoid out-of-range host writes; when a malformed state would make the guest write unsafe, the model reports a suppressed write while preserving the counter transition.

The extraction is analysis-only. It is not connected to the generated recomp C or the Android runtime.

## Evidence

- Original PE: Library `SpinWin.exe`, guest address `0x0040F000`.
- Generated recomp translation: `recomp_0000_part06.c`, `sub_0040F000`.
- Neighboring helpers: `sub_0040EED0` (reset), `sub_0040EFD0` (text accept/cancel), `sub_0040EF10` (key-to-ASCII translation), and `sub_0040EF80` (text-input setup).
- Imported API addresses confirmed in the PE import table: `GetCursorPos` at IAT `0x0041D140`, `ScreenToClient` at `0x0041D148`, `ToAsciiEx` at `0x0041D14C`, `GetKeyboardState` at `0x0041D150`, `GetKeyboardLayout` at `0x0041D154`, and `MapVirtualKeyExA` at `0x0041D1AC`.

## Strict C11 test

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_input_reset.c spinwin_key_translation.c \
  spinwin_input_update.c test_spinwin_input_update.c \
  -o test_spinwin_input_update
./test_spinwin_input_update
```

The test covers windowed/fullscreen cursor handling, failed cursor polling, normal key-state transitions, Return/Escape callback arguments and reset behavior, special-key priority, Backspace, printable-character translation, ascending scan order, the reserved NUL byte, signed-byte filtering, and null adapter inputs.


The exact `sub_0040EF10` API adapter is also tested independently:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_key_translation.c test_spinwin_key_translation.c \
  -o test_spinwin_key_translation
./test_spinwin_key_translation
```
