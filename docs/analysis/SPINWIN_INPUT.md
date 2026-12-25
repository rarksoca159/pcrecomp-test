# Spin & Win — keyboard and mouse input recovery

> This is a manual C-level reconstruction of the original Windows executable's window procedure, cross-checked against the PE disassembly and the matching recomp output. It is not original source and it is not Ghidra output. Address-based guest globals remain address-based unless their purpose is established by their reads and writes.

## 1. The function is the game's WNDPROC

`sub_0040F8A0` registers `sub_0040F660` as `WNDCLASSA.lpfnWndProc`. The Windows calling convention and the four values consumed by the function match:

```c
LRESULT CALLBACK game_window_proc(
    HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
```

The generated recomp stores these parameters in guest registers / guest stack slots. In the readable reconstruction below, `message`, `wParam`, and `lParam` are used as normal named parameters.

## 2. Message handling recovered from the original PE

| Windows message | Address / branch | Observed behavior |
|---|---:|---|
| `WM_DESTROY` (`0x0002`) | `0x0040F6E3` | Calls `sub_0040F5D0()`, then `PostQuitMessage(0)`. |
| `WM_KILLFOCUS` (`0x0008`) | `0x0040F6D5` | Calls `sub_00414252(-1000, -1)`, then passes the message to `DefWindowProcA`. |
| `WM_PAINT` (`0x000F`) | `0x0040F6A6` | Calls `BeginPaint` and `EndPaint`, then passes the message to `DefWindowProcA`. |
| `WM_ACTIVATEAPP` (`0x001C`) | `0x0040F6F2` | Saves `wParam` to `0x008ED558`; runs different focus/activation helpers for active vs inactive. |
| `WM_KEYDOWN` (`0x0100`) | `0x0040F73D` | Sets the virtual key's state byte to 1; sets `0x008ECE7C = -1`. Escape may trigger shutdown. |
| `WM_KEYUP` (`0x0101`) | `0x0040F77F` | If the key's state byte is nonzero, changes it to 3. |
| `WM_SYSKEYDOWN` (`0x0104`) | `0x0040F73D` | Uses the same key-down state path as `WM_KEYDOWN`. |
| `WM_SYSKEYUP` (`0x0105`) | `0x0040F77F` | Uses the same key-up state path as `WM_KEYUP`. |
| `WM_MOUSEMOVE` (`0x0200`) | `0x0040F86A` | Returns 0 through the common epilogue; it does not call `DefWindowProcA`. |
| `WM_LBUTTONDOWN` (`0x0201`) | `0x0040F7C6` | Optional callback path, acquires window capture, sets `0x008ED554 = -1`. |
| `WM_LBUTTONUP` (`0x0202`) | `0x0040F806` | Clears `0x008ECEA8` and `0x008ED554`, restores cursor/focus helper state, releases capture. |
| `WM_LBUTTONDBLCLK` (`0x0203`) | `0x0040F7BC` | Sets `0x008ECEA8 = -1`, then follows the left-button-down path. |
| `WM_RBUTTONDOWN` (`0x0204`) | `0x0040F831` | Acquires window capture, sets `0x008ECB84 = -1`. |
| `WM_RBUTTONUP` (`0x0205`) | `0x0040F859` | Clears `0x008ECCB4` and `0x008ECB84`, then releases capture. |
| `WM_RBUTTONDBLCLK` (`0x0206`) | `0x0040F827` | Sets `0x008ECCB4 = -1`, then follows the right-button-down path. |

Messages not handled by those cases fall through to `DefWindowProcA(hwnd, message, wParam, lParam)`, except the recognized mouse messages that return directly through the WNDPROC epilogue.

## 3. Key state is a 256-byte table

The key handlers use a byte table beginning at guest address `0x008ECD74`, indexed by `wParam`:

- Key-down (`WM_KEYDOWN` and `WM_SYSKEYDOWN`): when `wParam < 256`, write byte value `1` to `0x008ECD74 + wParam`; also mark `0x008ECE7C = 0xFFFFFFFF`.
- Key-up (`WM_KEYUP` and `WM_SYSKEYUP`): when `wParam < 256`, read the byte; if nonzero, write value `3`.
- Escape (`VK_ESCAPE = 0x1B`): after key-down state is written, the function checks guest flag `0x00424A14`. When the flag is nonzero, it calls `sub_0040F5D0()` and `PostQuitMessage(0)`.

The byte values are proven by the stores. Their complete consumer-side meaning (for example, whether value 3 means a one-frame release edge) still needs to be traced through every reader of the table.

## 4. Mouse-button handling and capture

### Capture is reference-counted

The helper `sub_0040D2C0(hwnd)` implements the acquire side:

```c
void acquire_mouse_capture(HWND hwnd)
{
    if (g_capture_refcount_8ECF44 <= 0)
        SetCapture(hwnd);

    ++g_capture_refcount_8ECF44;
}
```

The helper `sub_0040D2F0()` implements the release side:

```c
void release_mouse_capture(void)
{
    --g_capture_refcount_8ECF44;

    if (g_capture_refcount_8ECF44 <= 0) {
        ReleaseCapture();
        g_capture_refcount_8ECF44 = 0;
    }
}
```

This is important: the original application deliberately tracks nested capture users. A replacement should not blindly call `ReleaseCapture` on every button-up without preserving this count.

### Left button

The recovered left-button paths use these operations:

```c
case WM_LBUTTONDBLCLK:
    g_left_double_click_8ECEA8 = -1;
    /* fall through to the left-down path */

case WM_LBUTTONDOWN:
    if (g_mouse_callback_enabled_8ED564 != 0 &&
        g_mouse_callback_object_8ECF2C != 0) {
        sub_0040EFD0(0);
    }

    acquire_mouse_capture(hwnd);
    g_left_button_state_8ED554 = -1;
    return 0;

case WM_LBUTTONUP:
    g_left_double_click_8ECEA8 = 0;
    g_left_button_state_8ED554 = 0;
    sub_0040ED50(); /* cursor position/visibility restoration path */
    release_mouse_capture();
    return 0;
```

The flags above are descriptive labels based on the address-specific stores; they are not claimed to be the original variable names.

### Right button

```c
case WM_RBUTTONDBLCLK:
    g_right_double_click_8ECCB4 = -1;
    /* fall through to the right-down path */

case WM_RBUTTONDOWN:
    acquire_mouse_capture(hwnd);
    g_right_button_state_8ECB84 = -1;
    return 0;

case WM_RBUTTONUP:
    g_right_double_click_8ECCB4 = 0;
    g_right_button_state_8ECB84 = 0;
    release_mouse_capture();
    return 0;
```

The original handler does not directly inspect `lParam` in these button cases. Additional input/cursor work is delegated to the helper calls and other code paths.

### Mouse movement

Native `WM_MOUSEMOVE` maps to jump-table entry 0, which reaches the WNDPROC epilogue and returns 0. It does not call `DefWindowProcA` or visibly update the mouse coordinates in this handler. Do not invent an input-coordinate update here; trace any other caller or helper that consumes the cursor globals before changing it.

## 5. Focus and cursor behavior

`WM_ACTIVATEAPP` writes the active flag `0x008ED558`. Its two branches call:

```c
if (wParam != 0) {
    sub_00414252(-1000, 0);
    sub_0040D220();
    sub_0040EED0();
} else {
    sub_00414252(-1000, -1);
    sub_0040D290();
    sub_0040EED0();
}
```

`WM_KILLFOCUS` calls `sub_00414252(-1000, -1)` before `DefWindowProcA`.

The left-button-up helper `sub_0040ED50` restores the cursor location from guest globals `0x008ECE8C` and `0x008ECE90`, calls `SetCursorPos`, calls `ShowCursor(-1)`, and then releases capture via the shared capture-count helper. The exact conditions under which those stored cursor coordinates are refreshed should be traced before changing the cursor behavior.

## 6. Original Windows input vs the Android touch bridge

The supplied Windows executable contains the native mouse-message range `0x0200` through `0x0206`. It does **not** contain the private Android messages.

The existing split recomp source has an `#ifdef __ANDROID__` adaptation in the WNDPROC:

- `0x8001` — private touch-move message; routes through the same indexed pointer-control table as the mouse-move slot.
- `0x8002` — private touch-down message; routes through the left-button-down slot.
- `0x8003` — private touch-up message; routes through the left-button-up slot.

This mapping is a change made by the Android recomp project, not recovered from `SpinWin.exe`. Keep it separate when comparing original Windows behavior with the Android host.

## 7. Practical feature-editing boundary

A normal source-level input module could expose a small interface like:

```c
void game_input_key_down(unsigned key);
void game_input_key_up(unsigned key);
void game_input_left_down(void);
void game_input_left_up(void);
void game_input_right_down(void);
void game_input_right_up(void);
void game_input_focus_changed(bool active);
```

That is a proposed clean interface, not a claim that the original game had these function names. It should only replace the matching guest behavior after call sites, global-state consumers, and the existing Android bridge are reconciled. Until then, leave the generated recomp files as the executable reference.
