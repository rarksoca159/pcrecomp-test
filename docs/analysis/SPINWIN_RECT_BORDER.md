# Spin & Win — one-pixel rectangle border

> Reconstructed from `SpinWin.exe` at `0x0040DF50`.

## `sub_0040DF50`

The function takes five cdecl arguments: `x`, `y`, `width`, `height`, and `color`. It draws the outline by calling `sub_0040DE30` exactly four times, in this order:

1. Top: `(x, y, width, 1, color)`.
2. Left: `(x, y, 1, height, color)`.
3. Bottom: `(x, y + height - 1, width, 1, color)`.
4. Right: `(x + width - 1, y, 1, height, color)`.

The `+ height - 1` and `+ width - 1` calculations use 32-bit x86 arithmetic, so they wrap modulo 2^32. The function does not validate zero or negative-looking dimensions before making the calls. It also does not inspect any helper result: all four calls are made, then it returns `0xFFFFFFFF` unconditionally.

## Readable C and runtime integration

- `manual_c/spinwin_rect_border.c` contains the portable edge-call sequence.
- `runtime/win32hle/spinwin_rect_border_entry.c` replaces the generated function and delegates each edge to the live `sub_0040DE30` adapter using `hle_call_guest`.
- The generated body is removed from `recomp_0000_part05.c`; the existing dispatch-table entry and declaration continue to point at `sub_0040DF50`.
- Five strict-C11 tests check edge order and geometry, one-pixel and zero-sized rectangles, 32-bit wraparound, and invalid host-backend arguments.

Android APK and physical-device testing are not part of this change.
