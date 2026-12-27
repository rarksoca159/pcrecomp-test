# Spin & Win cursor-delta helper: `sub_0040EC40`

## Recovered behavior

This no-argument frame helper reads the current cursor position and applies its
horizontal displacement from the screen center to up to two optional guest
values.

- If `0x008ECEF8` points to an integer, it adds
  `(cursor_x - screen_width / 2) * *(int32_t *)0x008ECF24` using 32-bit
  wrapping arithmetic, then clamps to the signed bounds at
  `0x008ECCBC` and `0x008ECF28`.
- It then recenters the cursor at the screen midpoint.
- If `0x008ECF38` points to a float, it reads the cursor again, adds the
  horizontal displacement times the float scale at `0x008ECF3C`, and clamps
  to the float lower and upper bounds at `0x008ECCB8` and `0x008ECCAC`, respectively.
- It recenters the cursor again after the float path.

The two paths are independent and sequential. When both pointers are
non-null, the second cursor read observes the result of the first recentering.
The integer and float values therefore must not be updated from a shared
cached cursor position.

Screen width and height are read from `0x008ECBA8` and `0x008ECE84`.
The original CDQ/SUB/SAR center calculation divides signed values by two,
rounding toward zero. The function has no arguments and uses a plain cdecl
return.

## HLE integration and tests

`runtime/win32hle/spinwin_cursor_delta_entry.c` reuses the existing
`GetCursorPos` and `SetCursorPos` USER32 shims. The DirectDraw HLE self-test
covers integer and float accumulation/clamping, cursor recentering, both paths
active together, and cdecl stack cleanup.
