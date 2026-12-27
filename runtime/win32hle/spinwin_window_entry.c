/*
 * Spin & Win window/startup entries recovered from SpinWin.exe:
 *
 *   0040F630  shutdown completion and error dialog
 *   0040F660  WndProc
 *   0040F8A0  window class/window creation
 *   0040F9D0  WinMain startup
 *   0040FA76  WinMain's message-loop continuation
 *
 * 0040FA76 shares the frame established by 0040F9D0 (saved EBX/EBP/ESI/EDI
 * and the 0x1c-byte local area).  It is therefore implemented as the C helper
 * spinwin_run_message_loop(), called by the readable WinMain replacement,
 * rather than as an independent ABI entry with a fabricated prologue.
 */
#include "win32hle.h"
#include "spinwin_window_entry.h"

#include <stdint.h>

#define IAT_ADJUST_WINDOW_RECT UINT32_C(0x0041D130)
#define IAT_SHOW_CURSOR        UINT32_C(0x0041D144)
#define IAT_PEEK_MESSAGE       UINT32_C(0x0041D160)
#define IAT_TRANSLATE_MESSAGE  UINT32_C(0x0041D164)
#define IAT_DISPATCH_MESSAGE   UINT32_C(0x0041D168)
#define IAT_GET_MESSAGE        UINT32_C(0x0041D16C)
#define IAT_WAIT_MESSAGE       UINT32_C(0x0041D170)
#define IAT_CLOSE_WINDOW       UINT32_C(0x0041D174)
#define IAT_LOAD_ICON          UINT32_C(0x0041D178)
#define IAT_LOAD_CURSOR        UINT32_C(0x0041D17C)
#define IAT_REGISTER_CLASS     UINT32_C(0x0041D180)
#define IAT_GET_DESKTOP_WINDOW UINT32_C(0x0041D15C)
#define IAT_CREATE_WINDOW      UINT32_C(0x0041D188)
#define IAT_SHOW_WINDOW        UINT32_C(0x0041D18C)
#define IAT_UPDATE_WINDOW      UINT32_C(0x0041D190)
#define IAT_SET_FOCUS          UINT32_C(0x0041D194)
#define IAT_BEGIN_PAINT        UINT32_C(0x0041D198)
#define IAT_END_PAINT          UINT32_C(0x0041D19C)
#define IAT_DEF_WINDOW_PROC    UINT32_C(0x0041D1A0)
#define IAT_MESSAGE_BOX        UINT32_C(0x0041D1A4)
#define IAT_POST_QUIT          UINT32_C(0x0041D1A8)
#define IAT_GET_STOCK_OBJECT   UINT32_C(0x0041D028)
#define IAT_SLEEP              UINT32_C(0x0041D0C4)

#define WINDOW_HANDLE          UINT32_C(0x008ECBA4)
#define WINDOW_TITLE           UINT32_C(0x008ECEAC)
#define WINDOW_WIDTH           UINT32_C(0x008ECBA8)
#define WINDOW_HEIGHT          UINT32_C(0x008ECE84)
#define APP_ACTIVE             UINT32_C(0x008ED558)
#define FULLSCREEN_MODE        UINT32_C(0x008ED55C)
#define EXIT_REQUESTED         UINT32_C(0x008ED568)
#define ESCAPE_GATE            UINT32_C(0x00424A14)
#define KEY_STATE              UINT32_C(0x008ECD74)
#define KEY_STATE_RESET        UINT32_C(0x008ECE7C)

#define WINDOW_CLASS_STYLE     UINT32_C(8)
#define WINDOW_STYLE           UINT32_C(0x00CA0000)
#define IDI_APPLICATION        UINT32_C(0x7F00)
#define WHITE_BRUSH            UINT32_C(4)
#define WNDCLASS_SIZE          UINT32_C(40)
#define RECT_SIZE              UINT32_C(16)
#define PAINTSTRUCT_SIZE       UINT32_C(64)
#define MSG_SIZE               UINT32_C(28)
#define FRAME_INTERVAL_MS      UINT32_C(4)

static uint32_t window_read32(uint32_t address)
{
    return hle_vm_accessible(address, 4U) ? MEM32(address) : 0U;
}

static void window_write32(uint32_t address, uint32_t value)
{
    if (hle_vm_accessible(address, 4U)) MEM32(address) = value;
}

static uint32_t window_call_import(uint32_t iat, int argc,
                                  const uint32_t *argv)
{
    uint32_t target;
    if (!hle_vm_accessible(iat, 4U)) return 0U;
    target = MEM32(iat);
    return target ? hle_call_guest(target, argc, argv) : 0U;
}

static uint32_t window_call_game(uint32_t address, int argc,
                                const uint32_t *argv)
{
    return hle_call_guest(address, argc, argv);
}

SpinWinWindowAction spinwin_window_classify_message(uint32_t message)
{
    switch (message) {
    case 0x0002U: return SPINWIN_WINDOW_DESTROY;       /* WM_DESTROY */
    case 0x0008U: return SPINWIN_WINDOW_KILL_FOCUS;    /* WM_KILLFOCUS */
    case 0x000FU: return SPINWIN_WINDOW_PAINT;         /* WM_PAINT */
    case 0x001CU: return SPINWIN_WINDOW_ACTIVATE;      /* WM_ACTIVATEAPP */
    case 0x0100U:                                     /* WM_KEYDOWN */
    case 0x0104U: return SPINWIN_WINDOW_KEY_DOWN;      /* WM_SYSKEYDOWN */
    case 0x0101U:                                     /* WM_KEYUP */
    case 0x0105U: return SPINWIN_WINDOW_KEY_UP;        /* WM_SYSKEYUP */
    case 0x0200U: return SPINWIN_WINDOW_MOUSE_MOVE;    /* WM_MOUSEMOVE */
    case 0x0201U: return SPINWIN_WINDOW_LEFT_DOWN;     /* WM_LBUTTONDOWN */
    case 0x0202U: return SPINWIN_WINDOW_LEFT_UP;       /* WM_LBUTTONUP */
    case 0x0203U: return SPINWIN_WINDOW_RIGHT_DOWN;    /* WM_RBUTTONDOWN */
    case 0x0204U: return SPINWIN_WINDOW_RIGHT_UP;      /* WM_RBUTTONUP */
    case 0x0205U: return SPINWIN_WINDOW_MIDDLE_DOWN;   /* WM_MBUTTONDOWN */
    case 0x0206U: return SPINWIN_WINDOW_MIDDLE_UP;     /* WM_MBUTTONUP */
    case HLE_WM_TOUCHMOVE: return SPINWIN_WINDOW_TOUCH_MOVE;
    case HLE_WM_TOUCHDOWN: return SPINWIN_WINDOW_TOUCH_DOWN;
    case HLE_WM_TOUCHUP: return SPINWIN_WINDOW_TOUCH_UP;
    default: return SPINWIN_WINDOW_DEFAULT;
    }
}

int spinwin_window_escape_quit(uint32_t virtual_key, uint32_t escape_gate)
{
    return virtual_key == 0x1BU && escape_gate != 0U;
}

uint32_t spinwin_window_frame_delay(uint32_t frame_start, uint32_t now)
{
    const uint32_t elapsed = now - frame_start;
    return elapsed < FRAME_INTERVAL_MS ? FRAME_INTERVAL_MS - elapsed : 0U;
}

static void window_post_quit(void)
{
    const uint32_t args[1] = { 0U };
    (void)window_call_import(IAT_POST_QUIT, 1, args);
}

static void window_shutdown(void)
{
    (void)window_call_game(UINT32_C(0x0040F5D0), 0, NULL);
}

static uint32_t window_default_proc(uint32_t hwnd, uint32_t message,
                                    uint32_t wparam, uint32_t lparam)
{
    const uint32_t args[4] = { hwnd, message, wparam, lparam };
    return window_call_import(IAT_DEF_WINDOW_PROC, 4, args);
}

static void window_update_pointer(uint32_t hwnd)
{
    if (window_read32(UINT32_C(0x008ED564)) != 0U &&
        window_read32(UINT32_C(0x008ECF2C)) != 0U) {
        const uint32_t args[1] = { 0U };
        (void)window_call_game(UINT32_C(0x0040EFD0), 1, args);
    }
    {
        const uint32_t args[1] = { hwnd };
        (void)window_call_game(UINT32_C(0x0040D2C0), 1, args);
    }
    window_write32(UINT32_C(0x008ED554), UINT32_MAX);
}

static void window_release_left_pointer(void)
{
    window_write32(UINT32_C(0x008ECEA8), 0U);
    window_write32(UINT32_C(0x008ED554), 0U);
    (void)window_call_game(UINT32_C(0x0040ED50), 0, NULL);
    (void)window_call_game(UINT32_C(0x0040D2F0), 0, NULL);
}

static void window_release_right_pointer(uint32_t hwnd)
{
    const uint32_t args[1] = { hwnd };
    (void)window_call_game(UINT32_C(0x0040D2C0), 1, args);
    window_write32(UINT32_C(0x008ECB84), UINT32_MAX);
    (void)window_call_game(UINT32_C(0x0040ED50), 0, NULL);
}

static void window_handle_pointer(uint32_t hwnd, SpinWinWindowAction action)
{
    switch (action) {
    case SPINWIN_WINDOW_MOUSE_MOVE:
    case SPINWIN_WINDOW_TOUCH_MOVE:
        /* The original WM_MOUSEMOVE path intentionally returns without
         * changing the button state; Android's host updates touch position. */
        break;
    case SPINWIN_WINDOW_LEFT_DOWN:
    case SPINWIN_WINDOW_TOUCH_DOWN:
        window_update_pointer(hwnd);
        break;
    case SPINWIN_WINDOW_LEFT_UP:
    case SPINWIN_WINDOW_TOUCH_UP:
        window_release_left_pointer();
        break;
    case SPINWIN_WINDOW_RIGHT_DOWN:
        window_write32(UINT32_C(0x008ECEA8), UINT32_MAX);
        window_update_pointer(hwnd);
        break;
    case SPINWIN_WINDOW_RIGHT_UP:
        window_release_right_pointer(hwnd);
        break;
    case SPINWIN_WINDOW_MIDDLE_DOWN:
        window_write32(UINT32_C(0x008ECCB4), 0U);
        window_write32(UINT32_C(0x008ECB84), 0U);
        (void)window_call_game(UINT32_C(0x0040D2F0), 0, NULL);
        break;
    case SPINWIN_WINDOW_MIDDLE_UP:
        window_write32(UINT32_C(0x008ECCB4), UINT32_MAX);
        window_release_right_pointer(hwnd);
        break;
    default:
        break;
    }
}

/* 0040F630: finish display shutdown, show the saved error text, and post quit. */
void sub_0040F630(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t message_args[4];

    RECOMP_ENTER(UINT32_C(0x0040F630));
    mach_enter();
    message_args[0] = window_read32(WINDOW_HANDLE);
    message_args[1] = UINT32_C(0x008ECBAC);
    message_args[2] = UINT32_C(0x00424C7C);
    message_args[3] = 0U;
    window_shutdown();
    (void)window_call_import(IAT_MESSAGE_BOX, 4, message_args);
    window_post_quit();
    g_eax = 0U;
    g_esp = entry_esp + 4U; /* plain RET */
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040F660: the game's Win32 window procedure. */
void sub_0040F660(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t hwnd, message, wparam, lparam;
    SpinWinWindowAction action;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040F660));
    mach_enter();
    hwnd = window_read32(entry_esp + 4U);
    message = window_read32(entry_esp + 8U);
    wparam = window_read32(entry_esp + 12U);
    lparam = window_read32(entry_esp + 16U);
    action = spinwin_window_classify_message(message);

    switch (action) {
    case SPINWIN_WINDOW_DESTROY:
        window_shutdown();
        window_post_quit();
        result = window_default_proc(hwnd, message, wparam, lparam);
        break;

    case SPINWIN_WINDOW_KILL_FOCUS: {
        const uint32_t args[2] = { UINT32_C(0xFFFFFC18), UINT32_MAX };
        (void)window_call_game(UINT32_C(0x00414252), 2, args);
        result = window_default_proc(hwnd, message, wparam, lparam);
        break;
    }

    case SPINWIN_WINDOW_PAINT: {
        const uint32_t mark = hle_scratch_mark();
        const uint32_t paint = hle_scratch(PAINTSTRUCT_SIZE);
        if (paint != 0U) {
            const uint32_t args[2] = { hwnd, paint };
            (void)window_call_import(IAT_BEGIN_PAINT, 2, args);
            (void)window_call_import(IAT_END_PAINT, 2, args);
        }
        hle_scratch_release(mark);
        result = window_default_proc(hwnd, message, wparam, lparam);
        break;
    }

    case SPINWIN_WINDOW_ACTIVATE: {
        window_write32(APP_ACTIVE, wparam);
        if (wparam != 0U) {
            const uint32_t args[2] = { UINT32_C(0xFFFFFC18), 0U };
            (void)window_call_game(UINT32_C(0x00414252), 2, args);
            (void)window_call_game(UINT32_C(0x0040D220), 0, NULL);
        } else {
            const uint32_t args[2] = { UINT32_C(0xFFFFFC18), UINT32_MAX };
            (void)window_call_game(UINT32_C(0x00414252), 2, args);
            (void)window_call_game(UINT32_C(0x0040D290), 0, NULL);
        }
        (void)window_call_game(UINT32_C(0x0040EED0), 0, NULL);
        result = window_default_proc(hwnd, message, wparam, lparam);
        break;
    }

    case SPINWIN_WINDOW_KEY_DOWN:
        if (wparam < 0x100U &&
            hle_vm_accessible(KEY_STATE + wparam, 1U)) {
            MEM8(KEY_STATE + wparam) = 1U;
            window_write32(KEY_STATE_RESET, UINT32_MAX);
        }
        if (spinwin_window_escape_quit(wparam, window_read32(ESCAPE_GATE))) {
            window_shutdown();
            window_post_quit();
        }
        result = window_default_proc(hwnd, message, wparam, lparam);
        break;

    case SPINWIN_WINDOW_KEY_UP:
        if (wparam < 0x100U &&
            hle_vm_accessible(KEY_STATE + wparam, 1U) &&
            MEM8(KEY_STATE + wparam) != 0U)
            MEM8(KEY_STATE + wparam) = 3U;
        result = 0U; /* The original WM_KEYUP branch consumes the message. */
        break;

    case SPINWIN_WINDOW_MOUSE_MOVE:
    case SPINWIN_WINDOW_LEFT_DOWN:
    case SPINWIN_WINDOW_LEFT_UP:
    case SPINWIN_WINDOW_RIGHT_DOWN:
    case SPINWIN_WINDOW_RIGHT_UP:
    case SPINWIN_WINDOW_MIDDLE_DOWN:
    case SPINWIN_WINDOW_MIDDLE_UP:
    case SPINWIN_WINDOW_TOUCH_MOVE:
    case SPINWIN_WINDOW_TOUCH_DOWN:
    case SPINWIN_WINDOW_TOUCH_UP:
        window_handle_pointer(hwnd, action);
        result = 0U;
        break;

    default:
        result = window_default_proc(hwnd, message, wparam, lparam);
        break;
    }

    g_eax = result;
    g_esp = entry_esp + 20U; /* WndProc is stdcall with four arguments. */
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040F8A0: register the WNDCLASSA and create the game window. */
void sub_0040F8A0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t instance, show_cmd, mark, local;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040F8A0));
    mach_enter();
    instance = window_read32(entry_esp + 4U);
    show_cmd = window_read32(entry_esp + 8U);
    mark = hle_scratch_mark();
    local = hle_scratch(WNDCLASS_SIZE + RECT_SIZE);

    if (local != 0U) {
        const uint32_t rect = local + WNDCLASS_SIZE;
        const uint32_t load_icon_args[2] = { 0U, IDI_APPLICATION };
        const uint32_t load_cursor_args[2] = { 0U, IDI_APPLICATION };
        const uint32_t stock_args[1] = { WHITE_BRUSH };
        const uint32_t register_args[1] = { local };

        MEM32(local + 0U) = WINDOW_CLASS_STYLE;
        MEM32(local + 4U) = UINT32_C(0x0040F660);
        MEM32(local + 8U) = 0U;
        MEM32(local + 12U) = 0U;
        MEM32(local + 16U) = instance;
        MEM32(local + 20U) = window_call_import(IAT_LOAD_ICON, 2, load_icon_args);
        MEM32(local + 24U) = window_call_import(IAT_LOAD_CURSOR, 2, load_cursor_args);
        MEM32(local + 28U) = window_call_import(IAT_GET_STOCK_OBJECT, 1, stock_args);
        MEM32(local + 32U) = 0U;
        MEM32(local + 36U) = WINDOW_TITLE;
        (void)window_call_import(IAT_REGISTER_CLASS, 1, register_args);

        MEM32(rect + 0U) = 0U;
        MEM32(rect + 4U) = 0U;
        MEM32(rect + 8U) = window_read32(WINDOW_WIDTH);
        MEM32(rect + 12U) = window_read32(WINDOW_HEIGHT);
        {
            const uint32_t adjust_args[3] = { rect, WINDOW_STYLE, 0U };
            (void)window_call_import(IAT_ADJUST_WINDOW_RECT, 3, adjust_args);
            const uint32_t desktop = window_call_import(IAT_GET_DESKTOP_WINDOW, 0, NULL);
            const uint32_t left = MEM32(rect + 0U);
            const uint32_t top = MEM32(rect + 4U);
            const uint32_t width = MEM32(rect + 8U) - left;
            const uint32_t height = MEM32(rect + 12U) - top;
            const uint32_t create_args[12] = {
                0U, WINDOW_TITLE, WINDOW_TITLE, WINDOW_STYLE,
                window_read32(UINT32_C(0x00424A0C)),
                window_read32(UINT32_C(0x00424A10)),
                width, height, desktop, 0U, instance, 0U
            };
            const uint32_t hwnd = window_call_import(IAT_CREATE_WINDOW, 12, create_args);
            window_write32(WINDOW_HANDLE, hwnd);
            if (hwnd != 0U) {
                const uint32_t show_args[2] = { hwnd, show_cmd };
                const uint32_t hwnd_args[1] = { hwnd };
                const uint32_t cursor_args[1] = { 0U };
                (void)window_call_import(IAT_SHOW_WINDOW, 2, show_args);
                (void)window_call_import(IAT_UPDATE_WINDOW, 1, hwnd_args);
                (void)window_call_import(IAT_SET_FOCUS, 1, hwnd_args);
                if (window_read32(FULLSCREEN_MODE) != 0U)
                    (void)window_call_import(IAT_SHOW_CURSOR, 1, cursor_args);
                result = UINT32_MAX;
            }
        }
    }

    hle_scratch_release(mark);
    g_eax = result;
    g_esp = entry_esp + 4U; /* The caller removes the two cdecl arguments. */
    _flag_a = result;
    _flag_b = result;
    _cf = 0U;
    _flag_k = FK_TEST;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FA76: the WinMain continuation which drains messages and drives frames. */
static uint32_t spinwin_run_message_loop(void)
{
    const uint32_t mark = hle_scratch_mark();
    const uint32_t message = hle_scratch(MSG_SIZE);
    uint32_t result = 0U;

    if (message == 0U) {
        hle_scratch_release(mark);
        return 0U;
    }

    for (;;) {
        const uint32_t peek_args[5] = { message, 0U, 0U, 0U, 0U };
        if (window_call_import(IAT_PEEK_MESSAGE, 5, peek_args) != 0U) {
            for (;;) {
                const uint32_t get_args[4] = { message, 0U, 0U, 0U };
                if (window_call_import(IAT_GET_MESSAGE, 4, get_args) == 0U) {
                    result = window_read32(message + 8U); /* WM_QUIT.wParam */
                    hle_scratch_release(mark);
                    return result;
                }
                {
                    const uint32_t msg_args[1] = { message };
                    (void)window_call_import(IAT_TRANSLATE_MESSAGE, 1, msg_args);
                    (void)window_call_import(IAT_DISPATCH_MESSAGE, 1, msg_args);
                }
                if (window_call_import(IAT_PEEK_MESSAGE, 5, peek_args) == 0U)
                    break;
            }
        }

        if (window_read32(APP_ACTIVE) == 0U) {
            (void)window_call_import(IAT_WAIT_MESSAGE, 0, NULL);
            continue;
        }

        {
            const uint32_t frame_start =
                window_call_game(UINT32_C(0x0040F3B0), 0, NULL);
            uint32_t now;
            uint32_t delay;
            (void)window_call_game(UINT32_C(0x004141E0), 0, NULL);
            if (window_read32(FULLSCREEN_MODE) != 0U)
                (void)window_call_game(UINT32_C(0x0040E9C0), 0, NULL);
            else
                (void)window_call_game(UINT32_C(0x0040E9F0), 0, NULL);
            (void)window_call_game(UINT32_C(0x0040F000), 0, NULL);
            (void)window_call_game(UINT32_C(0x0040EC40), 0, NULL);
            (void)window_call_game(UINT32_C(0x0040ED90), 0, NULL);

            if (window_read32(EXIT_REQUESTED) != 0U) {
                const uint32_t close_args[1] = { window_read32(WINDOW_HANDLE) };
                window_shutdown();
                (void)window_call_import(IAT_CLOSE_WINDOW, 1, close_args);
                hle_scratch_release(mark);
                return 0U;
            }

            now = window_call_game(UINT32_C(0x0040F3B0), 0, NULL);
            delay = spinwin_window_frame_delay(frame_start, now);
            if (delay != 0U) {
                const uint32_t sleep_args[1] = { delay };
                (void)window_call_import(IAT_SLEEP, 1, sleep_args);
            }
        }
    }
}

/* 0040F9D0: WinMain initialization followed by the 0040FA76 message loop. */
void sub_0040F9D0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t instance, show_cmd;
    uint32_t exit_code = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040F9D0));
    mach_enter();
    instance = window_read32(entry_esp + 4U);
    show_cmd = window_read32(entry_esp + 16U);
    window_write32(UINT32_C(0x008ECEFC), instance);

    {
        const uint32_t settings_args[3] = {
            UINT32_C(0x00424C84), UINT32_C(0x004236FC), 0U
        };
        const uint32_t settings = window_call_game(UINT32_C(0x0040FB60),
                                                   3, settings_args);
        if (settings != 0U) {
            const uint32_t parse_args[1] = { settings };
            (void)window_call_game(UINT32_C(0x0040FB80), 1, parse_args);
        }
    }

    window_write32(UINT32_C(0x008ED590), UINT32_MAX);
    {
        const uint32_t speed_args[2] = { UINT32_C(0x66666666),
                                         UINT32_C(0x3FE66666) };
        (void)window_call_game(UINT32_C(0x0040F1F0), 2, speed_args);
    }
    (void)window_call_game(UINT32_C(0x00413F10), 0, NULL);

    {
        const uint32_t create_args[2] = { instance, show_cmd };
        if (window_call_game(UINT32_C(0x0040F8A0), 2, create_args) != 0U) {
            (void)window_call_game(UINT32_C(0x0040D1D0), 0, NULL);
            (void)window_call_game(UINT32_C(0x0040D220), 0, NULL);
            if (window_read32(FULLSCREEN_MODE) != 0U)
                (void)window_call_game(UINT32_C(0x0040D3A0), 0, NULL);
            else
                (void)window_call_game(UINT32_C(0x0040D750), 0, NULL);
            (void)window_call_game(UINT32_C(0x0040EED0), 0, NULL);
            (void)window_call_game(UINT32_C(0x0040D370), 0, NULL);
            (void)window_call_game(UINT32_C(0x00413F50), 0, NULL);
            exit_code = spinwin_run_message_loop();
        }
    }

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_eax = exit_code;
    g_esp = entry_esp + 20U; /* WinMain is stdcall with four arguments. */
    _flag_a = exit_code;
    _flag_b = exit_code;
    _cf = 0U;
    _flag_k = FK_TEST;
    mach_leave();
    RECOMP_FLAGS_OUT();
}
