# Spin & Win text-input setup (`sub_0040EF80`)

## Recovered parameters

The routine is a cdecl-style function with five stack arguments. The caller cleans up `0x14` bytes after the call.

| Argument | Entry stack slot | Value stored / purpose |
|---|---:|---|
| 1 | `[ESP+4]` | Pointer to the caller-owned text buffer |
| 2 | `[ESP+8]` | Maximum text length |
| 3 | `[ESP+0x0C]` | Completion callback address |
| 4 | `[ESP+0x10]` | Maximum accepted character value |
| 5 | `[ESP+0x14]` | Option tested by the WNDPROC mouse-move branch |

## Exact operations

At `0x0040EF85`, the function sets ECX to `0xFFFFFFFF`, and EAX to zero. It then:

1. Writes `0xFFFFFFFF` to `0x008ED564`, activating text input.
2. Stores the supplied buffer pointer in `0x008ECF48`.
3. Runs `repne scasb` against that buffer, searching for the first NUL byte.
4. Stores argument 2 at `0x008ECE74`.
5. Computes the existing string length by `NOT ECX` then `DEC ECX`, and stores it at `0x008ECEF0`. The NUL byte is not counted.
6. Stores argument 4 at `0x008ECEEC`.
7. Stores argument 3 at `0x008ECEF4`.
8. Stores argument 5 at `0x008ECF2C`.
9. Restores EDI and returns. The caller removes the five arguments from the stack.

The routine does **not** clear or initialize the supplied buffer. It expects a valid NUL-terminated byte string. It also does not invoke the callback during setup.

## Fifth argument: finish on mouse move

The fifth argument is stored at `0x008ECF2C`. The window procedure reads it in the `WM_MOUSEMOVE` branch (`0x0040F7C6)): when text input is active and this option is nonzero, it calls `sub_0040EFD0(0)` to finish text input. A zero option leaves text entry active on that event.

The supplied caller `sub_00402310` passes zero for this option.

## Verified caller: `sub_00402310`

The original executable performs these operations before calling setup:

- Calls `sub_0040EED0` to reset the input globals and all 256 key-state bytes.
- Sets `0x008EACF0` to `0xFFFFFFFF`.
- Pushes the following five arguments in reverse order:
  - `0` (finish-on-mouse-move option)
  - `0xFF` (maximum character)
  - `0x004022C0` (completion callback)
  - `12` (maximum text length)
  - `0x008EAEFC` (text buffer)
- Writes a NUL byte to the first byte of `0x008EAEFC` before calling `sub_0040EF80`.
- Clears `0x008EACEC` before the call.
- Calls `sub_0040EF80`, then releases its five stack arguments.

This means the initial text length for this caller is zero. The setup function itself remains generic and preserves the text already present in any other supplied buffer.

The completion callback at `0x004022C0` receives the callback argument later passed by `sub_0040EFD0`; this setup routine only stores its address.

## Portable C model

`spinwin_text_input_setup` writes the equivalent fields into `SpinWinInputUpdateState`, allowing the resulting state to be fed directly into the existing `spinwin_input_update_step` model.

The PE has no buffer-capacity argument and scans until it encounters a NUL byte. The portable C function takes an extra host-side `buffer_capacity` bound, rejects unterminated or invalid buffers, and leaves state unchanged on those adapter errors. On a valid buffer it computes precisely the byte count before the NUL and does not modify the buffer.

The fifth argument is retained as the address-named option field `text_finish_on_mouse_move_8ecf2c`; its effect in the WNDPROC is documented above.

## Evidence

- Original PE: Library `SpinWin.exe`, guest function `0x0040EF80`.
- Recomp translation: `recomp_0000_part06.c`, function `sub_0040EF80`.
- Caller: `recomp_0000_part00.c`, function `sub_00402310`.
- Option use: `sub_0040F660`, the WNDPROC; `WM_MOUSEMOVE` path at `0x0040F7C6` / `0x0040F7CF`.

## Strict C11 test

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_input_setup.c test_spinwin_text_input_setup.c \
  -o test_spinwin_text_input_setup
./test_spinwin_text_input_setup
```

The six tests cover the empty caller buffer, pre-existing text, all stored fields, the fifth-argument option, buffer immutability, unterminated input rejection, and null/zero-capacity arguments.

Runtime integration is provided by `runtime/win32hle/spinwin_text_input_entry.c`, with the generated bodies for `sub_0040EF80` and `sub_0040EFD0` replaced by the live HLE adapter.

## Text-input completion: `sub_0040EFD0`

The completion helper checks `0x008ED564`. If the session is inactive, it returns without resetting input state or invoking the callback. If active, it clears that flag, clears the 256-byte key-state table and the nine reset DWORDs documented in [SPINWIN_INPUT_RESET.md](SPINWIN_INPUT_RESET.md), then loads the callback at `0x008ECEF4`.

When the callback pointer is nonzero, it invokes that guest function with the single cdecl argument supplied to `sub_0040EFD0`. The caller uses `0` for acceptance and `-1` for cancellation. After the callback, the helper restores ECX to the argument value and returns the callback's EAX and arithmetic flags. A null callback still completes the reset but skips the indirect call.

The live HLE adapter uses `hle_call_guest` for this callback boundary. Its selftest covers inactive, active-with-callback, and active-with-null-callback paths, including reset side effects and callback argument/result propagation.
