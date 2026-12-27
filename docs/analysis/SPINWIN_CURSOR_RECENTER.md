# Spin & Win cursor recenter — `sub_0040ED90`

## Recovered behavior

This zero-argument cdecl helper recenters the pointer while preserving its displacement from the client-area midpoint.

1. It checks the tracking gate at `0x008ECE88`. A zero value exits without changing the pointer or output deltas.
2. It gets the current screen cursor position using `GetCursorPos`.
3. It converts that point to the client coordinate system of the window at `0x008ECBA4` with `ScreenToClient`.
4. It calculates the signed midpoint using the dimensions at `0x008ECBA8` (width) and `0x008ECE84` (height). The original CDQ/SUB/SAR sequence divides signed dimensions by two, truncating toward zero.
5. It stores `clientX - width/2` at `0x008ECF34` and `clientY - height/2` at `0x008ECF30`.
6. It replaces the temporary point with the client midpoint, converts it back to screen coordinates using `ClientToScreen`, then moves the pointer there with `SetCursorPos`.

The temporary POINT is eight bytes. The adapter allocates it in guest scratch memory so the Win32 shims receive a valid guest pointer, while preserving the original cdecl stack behavior.

## Globals

| Address | Meaning |
| --- | --- |
| `0x008ECE88` | Nonzero cursor-tracking gate |
| `0x008ECBA4` | Window handle used for coordinate conversion |
| `0x008ECBA8` | Client width |
| `0x008ECE84` | Client height |
| `0x008ECF34` | Signed horizontal displacement from center |
| `0x008ECF30` | Signed vertical displacement from center |

## Integration and validation

The generated body is replaced by `runtime/win32hle/spinwin_cursor_recenter_entry.c`. It calls the existing USER32 HLE implementations of `GetCursorPos`, `ScreenToClient`, `ClientToScreen`, and `SetCursorPos`.

The regression test uses a real borderless HLE window at a nonzero screen origin. It checks the disabled gate, positive and negative deltas, actual client/screen conversion, pointer recentering, return registers, and cdecl stack cleanup.
