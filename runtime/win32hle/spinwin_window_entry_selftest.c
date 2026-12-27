/*
 * Strict-C11 tests for the recovered window-message and frame-pacing rules.
 * The runtime adapter is compiled alongside this test by the HLE CI job.
 */
#include <stdint.h>
#include <stdio.h>
#include "win32hle.h"
#include "spinwin_window_entry.h"

const recomp_dispatch_entry_t recomp_dispatch_table[] = { { 0U, NULL } };
const uint32_t recomp_dispatch_count = 0U;

static int failures;

static void check(const char *name, int condition)
{
    if (!condition) {
        printf("FAIL: %s\n", name);
        ++failures;
    }
}

int main(void)
{
    check("WM_DESTROY", spinwin_window_classify_message(0x0002U) ==
          SPINWIN_WINDOW_DESTROY);
    check("WM_KILLFOCUS", spinwin_window_classify_message(0x0008U) ==
          SPINWIN_WINDOW_KILL_FOCUS);
    check("WM_PAINT", spinwin_window_classify_message(0x000FU) ==
          SPINWIN_WINDOW_PAINT);
    check("WM_ACTIVATEAPP", spinwin_window_classify_message(0x001CU) ==
          SPINWIN_WINDOW_ACTIVATE);
    check("WM_KEYDOWN", spinwin_window_classify_message(0x0100U) ==
          SPINWIN_WINDOW_KEY_DOWN);
    check("WM_SYSKEYDOWN", spinwin_window_classify_message(0x0104U) ==
          SPINWIN_WINDOW_KEY_DOWN);
    check("WM_KEYUP", spinwin_window_classify_message(0x0101U) ==
          SPINWIN_WINDOW_KEY_UP);
    check("WM_SYSKEYUP", spinwin_window_classify_message(0x0105U) ==
          SPINWIN_WINDOW_KEY_UP);
    check("WM_MOUSEMOVE", spinwin_window_classify_message(0x0200U) ==
          SPINWIN_WINDOW_MOUSE_MOVE);
    check("WM_LBUTTONDOWN", spinwin_window_classify_message(0x0201U) ==
          SPINWIN_WINDOW_LEFT_DOWN);
    check("WM_LBUTTONUP", spinwin_window_classify_message(0x0202U) ==
          SPINWIN_WINDOW_LEFT_UP);
    check("WM_RBUTTONDOWN", spinwin_window_classify_message(0x0203U) ==
          SPINWIN_WINDOW_RIGHT_DOWN);
    check("WM_RBUTTONUP", spinwin_window_classify_message(0x0204U) ==
          SPINWIN_WINDOW_RIGHT_UP);
    check("WM_MBUTTONDOWN", spinwin_window_classify_message(0x0205U) ==
          SPINWIN_WINDOW_MIDDLE_DOWN);
    check("WM_MBUTTONUP", spinwin_window_classify_message(0x0206U) ==
          SPINWIN_WINDOW_MIDDLE_UP);
    check("Android touch move", spinwin_window_classify_message(0x8001U) ==
          SPINWIN_WINDOW_TOUCH_MOVE);
    check("Android touch down", spinwin_window_classify_message(0x8002U) ==
          SPINWIN_WINDOW_TOUCH_DOWN);
    check("Android touch up", spinwin_window_classify_message(0x8003U) ==
          SPINWIN_WINDOW_TOUCH_UP);
    check("unhandled message", spinwin_window_classify_message(0x0123U) ==
          SPINWIN_WINDOW_DEFAULT);
    check("Escape closes only when enabled",
          spinwin_window_escape_quit(0x1BU, 1U) &&
          !spinwin_window_escape_quit(0x1BU, 0U) &&
          !spinwin_window_escape_quit(0x0DU, 1U));
    check("frame delay before target", spinwin_window_frame_delay(100U, 102U) == 2U);
    check("no frame delay at target", spinwin_window_frame_delay(100U, 104U) == 0U);
    check("no frame delay after target", spinwin_window_frame_delay(100U, 109U) == 0U);
    check("frame delay handles timer wrap",
          spinwin_window_frame_delay(UINT32_MAX - 1U, 0U) == 2U);

    if (failures == 0) {
        puts("Spin & Win window-entry tests: 24 passed");
        return 0;
    }
    printf("Spin & Win window-entry tests: %d failed\n", failures);
    return 1;
}
