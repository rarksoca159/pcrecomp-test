# Spin & Win — main window, message pump, and frame loop

> This is a manual C-level reconstruction from the supplied `SpinWin.exe` plus the matching address-level recomp output. It is analysis documentation, not a generated Ghidra listing and not compiled into the Android app. Address names and unknown globals are kept where their meaning is not proved.

## Confidence summary

| Recovered item | Address | Evidence |
|---|---:|---|
| WinMain-like routine / main message and frame loop | `0x0040F9D0` | Reads WinMain-style arguments; imports PeekMessageA, GetMessageA, TranslateMessage, DispatchMessageA, WaitMessage, and Sleep |
| Main-window creation | `0x0040F8A0` | Calls LoadIconA, LoadCursorA, GetStockObject, RegisterClassA, AdjustWindowRect, GetDesktopWindow, CreateWindowExA, ShowWindow, UpdateWindow, and SetFocus |
| Game window procedure | `0x0040F660` | Installed in the WNDCLASS; handles WM_PAINT, WM_DESTROY, WM_ACTIVATEAPP, keyboard and mouse-message ranges |
| Frame-clock read | `0x0040F3B0` | Uses QueryPerformanceCounter/QueryPerformanceFrequency, with timeGetTime fallback |
| Active-window flag | guest global `0x008ED558` | Written from WM_ACTIVATEAPP's wParam; main loop waits when it is zero |
| Main HWND | guest global `0x008ECBA4` | Receives CreateWindowExA's return value; later passed to window APIs |
| 4 ms pacing interval | `0x0040FB0C` | Compares elapsed timer value with 4 and calls Sleep(4 - elapsed) when below it |

The meanings of guest globals `0x008ED55C` and `0x008ED568` are **not** established yet. They select later routines / a shutdown branch; they are intentionally not given invented semantic names here.

## 1. Readable reconstruction of `sub_0040F9D0`

The function has a 16-byte callee-cleanup return (`ret 0x10`) and consumes the first and fourth parameters in the same way as a four-argument WinMain entry:

```c
/* Inferred signature: WinMain-like application entry.
 * The original symbol name is not present in the PE.
 */
int WINAPI spinwin_main(
    HINSTANCE instance,
    HINSTANCE previous_instance,
    LPSTR command_line,
    int show_command)
{
    MSG message;
    uint32_t frame_start;
    uint32_t elapsed;

    g_instance_8ECEFC = instance;

    /* Opaque startup helper: arguments observed at the call site are
       0x424C84, 0x4236FC, and 0. */
    int startup_result = sub_0040FB60(0x424C84, 0x4236FC, 0);
    if (startup_result != 0)
        sub_0040FB80((uint32_t)startup_result);

    /* The double is exactly 0.7 (0x3FE6666666666666).
       Keep the callee's meaning unresolved for now. */
    sub_0040F1F0(0.7);
    sub_00413F10();

    /* sub_0040F8A0 registers the WNDCLASS and creates the main window.
       It returns 0 on failure and -1 on success in the observed code. */
    if (sub_0040F8A0(instance, show_command) == 0)
        return 0;

    sub_0040D1D0();
    sub_0040D220();

    if (g_state_8ED55C != 0)
        sub_0040D3A0();
    else
        sub_0040D750();

    sub_0040EED0();
    sub_0040D370();
    sub_00413F50();

    for (;;) {
        /* PM_NOREMOVE is 0. PeekMessage is used as a non-blocking test;
           GetMessage is called only after a message is known to be queued. */
        if (PeekMessageA(&message, NULL, 0, 0, PM_NOREMOVE)) {
            if (GetMessageA(&message, NULL, 0, 0) == 0)
                return (int)message.wParam; /* WM_QUIT exit code */

            TranslateMessage(&message);
            DispatchMessageA(&message);
            continue;
        }

        /* WM_ACTIVATEAPP writes this flag. When inactive, wait for a
           Windows message instead of running the active frame path. */
        if (g_app_active_8ED558 == 0) {
            WaitMessage();
            continue;
        }

        frame_start = sub_0040F3B0();

        sub_004141E0();

        if (g_state_8ED55C != 0)
            sub_0040E9C0();
        else
            sub_0040E9F0();

        sub_0040F000();
        sub_0040EC40();
        sub_0040ED90();

        /* Exact branch condition is known; the flag's semantic name is not. */
        if (g_state_8ED568 != 0) {
            sub_0040F5D0();
            CloseWindow(g_main_hwnd_8ECBA4);
            return 0;
        }

        elapsed = sub_0040F3B0() - frame_start;
        if (elapsed < 4)
            Sleep(4 - elapsed);
    }
}
```

### What the loop actually does

- It checks for a queued message with `PeekMessageA(..., PM_NOREMOVE)`.
- If a message exists, `GetMessageA` retrieves it, then the program calls `TranslateMessage` and `DispatchMessageA`.
- When the queue is empty, the program either calls `WaitMessage` (inactive-window path) or runs the active frame/update calls.
- The active path samples the timer before and after its work. If less than 4 milliseconds elapsed, it calls `Sleep(4 - elapsed)`.

That establishes a **4 ms minimum pacing interval**, equivalent to a theoretical 250 iterations per second before accounting for timer granularity, scheduler delay, and the actual work in each iteration. It does not prove the game renders 250 distinct frames per second.

## 2. Readable reconstruction of `sub_0040F8A0` — create the main window

The observed WNDCLASS setup is:

```c
/* Inferred role: register the game window class and create the window. */
int create_main_window(HINSTANCE instance, int show_command)
{
    WNDCLASSA wc = {0};

    wc.style         = 8;  /* CS_DBLCLKS */
    wc.lpfnWndProc   = (WNDPROC)0x0040F660;
    wc.hInstance     = instance;
    wc.hIcon         = LoadIconA(NULL, MAKEINTRESOURCEA(0x7F00));
    wc.hCursor       = LoadCursorA(NULL, MAKEINTRESOURCEA(0x7F00));
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); /* stock-object index 4 */

    /* The same guest buffer address is supplied as class name and caption.
       Its actual string contents are not yet recovered. */
    wc.lpszClassName = (LPCSTR)0x008ECEAC;
    RegisterClassA(&wc);

    /* Client size comes from guest globals. The code adjusts the rectangle
       for style 0x00CA0000 before calculating the outer window dimensions. */
    RECT rect = {
        0, 0,
        (LONG)g_client_width_8ECBA8,
        (LONG)g_client_height_8ECE84
    };
    const DWORD style = 0x00CA0000;
    AdjustWindowRect(&rect, style, FALSE);

    /* Position and outer size are calculated from the adjusted rectangle
       plus guest values at 0x424A0C and 0x424A10. */
    int x = /* recovered arithmetic involving 0x424A0C and rect */;
    int y = /* recovered arithmetic involving 0x424A10 and rect */;
    int width  = rect.right - rect.left;
    int height = rect.bottom - rect.top;

    HWND parent = GetDesktopWindow();
    HWND window = CreateWindowExA(
        0,
        (LPCSTR)0x008ECEAC,
        (LPCSTR)0x008ECEAC,
        style,
        x, y, width, height,
        parent,
        NULL,
        instance,
        NULL);

    g_main_hwnd_8ECBA4 = window;
    if (window == NULL)
        return 0;

    ShowWindow(window, show_command);
    UpdateWindow(window);
    SetFocus(window);

    if (g_state_8ED55C != 0)
        ShowCursor(FALSE);

    return -1;
}
```

The style value `0x00CA0000` is the combination `WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX`. The window-class style value `8` is `CS_DBLCLKS`. The coordinates and class/caption text are still represented by guest addresses because their data flow has not yet been traced back to a reliable source value.

## 3. Readable reconstruction of `sub_0040F660` — window procedure

The registration above proves that `0x0040F660` is the program's WNDPROC. The recovered cases include:

```c
LRESULT CALLBACK game_window_proc(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_PAINT: {
        PAINTSTRUCT paint;
        BeginPaint(window, &paint);
        EndPaint(window, &paint);
        break; /* the recovered function then calls DefWindowProcA */
    }

    case WM_DESTROY:
        sub_0040F5D0();
        PostQuitMessage(0);
        break;

    case WM_ACTIVATEAPP:
        g_app_active_8ED558 = (uint32_t)wParam;

        if (wParam != 0) {
            sub_00414252(-1000, 0);
            sub_0040D220();
            sub_0040EED0();
        } else {
            sub_00414252(-1000, -1);
            sub_0040D290();
            sub_0040EED0();
        }
        break;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wParam < 256) {
            g_key_state_8ECD74[wParam] = 1;
            g_keyboard_state_changed_8ECE7C = 0xFFFFFFFF;
        }
        if (wParam == VK_ESCAPE && g_escape_action_enabled_424A14 != 0) {
            sub_0040F5D0();
            PostQuitMessage(0);
        }
        break;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (wParam < 256 && g_key_state_8ECD74[wParam] != 0)
            g_key_state_8ECD74[wParam] = 3;
        break;

    default:
        /* Includes the game's remaining mouse and window messages. */
        break;
    }

    return DefWindowProcA(window, message, wParam, lParam);
}
```

The message comparisons support the Win32 meanings above: `WM_DESTROY = 0x0002`, `WM_PAINT = 0x000F`, `WM_ACTIVATEAPP = 0x001C`, `WM_KEYDOWN = 0x0100`, `WM_KEYUP = 0x0101`, `WM_SYSKEYDOWN = 0x0104`, and `WM_SYSKEYUP = 0x0105`. The original callback also handles additional keyboard/mouse cases not expanded in this first readable pass.

**Android-only code already present in the repository:** under `#ifdef __ANDROID__`, the generated WNDPROC file adds keyboard diagnostic logging and maps private touch messages `0x8001` through `0x8003` into the game's pointer-control path. Those logging and private touch-message additions are project/runtime modifications; they are not instructions recovered from the supplied Windows executable.

## 4. Timer evidence and pacing

`sub_0040F3B0` reads a timer using the imported APIs:

- `QueryPerformanceFrequency` at IAT VA `0x0041D0D8`
- `QueryPerformanceCounter` at IAT VA `0x0041D0D4`
- `timeGetTime` at IAT VA `0x0041D1B4`

It initializes the high-resolution counter path when available and has a `timeGetTime` fallback. The result is used on both sides of the frame/update work. The main function then compares the elapsed value with the literal `4` and calls `Sleep(4 - elapsed)` only when needed.

**Practical implication:** the original loop is already paced around a 4 ms minimum interval. That is a 250 Hz upper bound on the loop's intended cadence, not a promise of 250 FPS. Rendering or update work that takes longer than 4 ms will naturally run slower.

## 5. Remaining unknowns and next target

The high-level order is now grounded, but the purpose of the routines below is not yet proven:

- `sub_0040D3A0` / `sub_0040D750` — alternative startup paths selected by `0x008ED55C`.
- `sub_0040E9C0` / `sub_0040E9F0`, `sub_0040F000`, `sub_0040EC40`, `sub_0040ED90` — active update work.
- `sub_004141E0` — active-loop helper.
- `sub_0040F5D0` — shared shutdown/cleanup path also called by WM_DESTROY and the Escape-key path.

The WNDPROC's keyboard, mouse-button, focus, and capture paths are documented separately in [SPINWIN_INPUT.md](SPINWIN_INPUT.md). The active frame's cursor sampling, key-state consumption, text translation, and relative-mouse recentering are documented in [SPINWIN_FRAME_INPUT.md](SPINWIN_FRAME_INPUT.md). The next high-value target is the remaining active-loop update work.

No generated recomp source or Android build file was changed in this step. The existing instruction-level files remain the runtime's build inputs.
