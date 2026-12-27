# Spin & Win virtual-key translation (`sub_0040EF10`)

## Original routine

Guest function `0x0040EF10` converts one virtual-key code (the caller's stack argument at `[ESP+4]`) into a single-byte result in `AL`.

The original PE disassembly and generated translation agree on the following API sequence:

| Order | Imported API | Guest IAT slot | Arguments |
|---:|---|---:|---|
| 1 | `GetKeyboardLayout` | `0x0041D154` | thread ID `0` |
| 2 | `GetKeyboardState` | `0x0041D150` | pointer to a local 256-byte keyboard-state buffer |
| 3 | `MapVirtualKeyExA` | `0x0041D1AC` | virtual key, map type `0`, keyboard layout |
| 4 | `ToAsciiEx` | `0x0041D14C` | virtual key, mapped scan code, keyboard-state buffer, pointer to a WORD, flags `0`, keyboard layout |

The layout returned by `GetKeyboardLayout(0)` is reused in both later calls.

### Exact branch behavior

1. The helper obtains the current thread's keyboard layout.
2. It calls `GetKeyboardState`. If that API returns zero, the helper returns `AL=0` immediately. Neither scan-code mapping nor ASCII translation is attempted.
3. It calls `MapVirtualKeyExA(vk, 0, hkl)`. The zero map type is `MAPVK_VK_TO_VSC`. The function does not test the returned scan code; a zero scan code is passed to `ToAsciiEx`.
4. It calls `ToAsciiEx(vk, scanCode, keyState, &word, 0, hkl)`. The output WORD is initialized to zero in the guest's stack frame before this call.
5. A zero `ToAsciiEx` return causes `AL=0`. The test is equality-to-zero, not a positive-count test; any nonzero signed return continues to the output-word check.
6. The guest masks the local output to 16 bits and accepts it only when the resulting value is at most `0x00FF`. Otherwise it returns `AL=0`. An accepted WORD is returned as its low byte.

The generated instructions include a signed-less-than branch after masking with `0xFFFF`; because the mask zero-extends the WORD into EAX, that branch cannot be taken. The effective range check is therefore the subsequent `<= 0xFF` comparison.

The function does not itself reject control characters or high-bit bytes in the accepted one-byte range. The caller `sub_0040F000` sign-extends the returned AL and then rejects characters below `0x20` or above the configured signed maximum at `0x008ECEEC`.

## Readable C module

- `spinwin_key_translation.h/.c` exposes `spinwin_translate_virtual_key`.
- `SpinWinKeyboardApi` is an injectable host adapter for the four imported APIs. It preserves the original arguments and call order without requiring Win32 headers in the portable analysis build.
- A missing API callback is treated as a host-adapter error and returns zero without making partial calls.
- The helper returns zero for the guest's three failure conditions: failed keyboard-state retrieval, zero `ToAsciiEx` count, or a WORD larger than `0x00FF`.

The complete input-update reconstruction now calls this helper for each fresh virtual key that survives the text-length check. Its integration test uses mock API functions, while the separate helper test validates the precise API sequence and argument values.

## Evidence

- Original PE: Library `SpinWin.exe`, x86 code at `0x0040EF10`.
- Raw disassembly: `llvm-objdump -d --x86-asm-syntax=intel --start-address=0x0040EF10 --stop-address=0x0040EF80`.
- Generated recomp: `android/app/src/main/cpp/reconstructed/c/recomp_0000_split/recomp_0000_part06.c`, function `sub_0040EF10`.
- Caller: `sub_0040F000`, which passes the current virtual-key index and consumes the returned AL.
- Downstream filter: signed-byte comparison against `0x20` and the configured maximum at `0x008ECEEC`.

## Strict C11 tests

Run the helper test:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_key_translation.c test_spinwin_key_translation.c \
  -o test_spinwin_key_translation
./test_spinwin_key_translation
```

Run the integrated input-update test:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_input_reset.c spinwin_key_translation.c \
  spinwin_input_update.c test_spinwin_input_update.c \
  -o test_spinwin_input_update
./test_spinwin_input_update
```

The helper tests cover API order, thread ID, mapping mode, shared keyboard layout, 256-byte keyboard-state propagation, early return when keyboard-state retrieval fails, a zero scan code, zero and negative nonzero `ToAsciiEx` returns, WORD boundary values, and missing/null adapters.

The portable helper remains available for focused strict-C11 testing. The live runtime replacement is now wired through the Win32 HLE shims in `runtime/win32hle/spinwin_text_input_entry.c`. Its regression test sends committed text through the actual `GetKeyboardLayout`, `GetKeyboardState`, `MapVirtualKeyExA`, and `ToAsciiEx` shims.
