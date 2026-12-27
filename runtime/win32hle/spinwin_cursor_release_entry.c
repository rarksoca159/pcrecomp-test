/* Live replacement for SpinWin.exe sub_0040ED50.
 *
 * Leaves the custom relative-cursor mode when either cursor-motion target is
 * active: clear both targets, restore the saved screen position, show the
 * system cursor, and drop the cursor-capture reference count. The final
 * ReleaseCapture happens only when that count reaches zero or below.
 */
#include "win32hle.h"

#include <stdint.h>
#include <string.h>

#define SPINWIN_CURSOR_INT_TARGET   UINT32_C(0x008ECEF8)
#define SPINWIN_CURSOR_FLOAT_TARGET UINT32_C(0x008ECF38)
#define SPINWIN_CURSOR_RESTORE_X    UINT32_C(0x008ECE8C)
#define SPINWIN_CURSOR_RESTORE_Y    UINT32_C(0x008ECE90)
#define SPINWIN_CURSOR_CAPTURE_REF  UINT32_C(0x008ECF44)

static int32_t spinwin_cursor_release_i32(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

void sub_0040ED50(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;
    uint32_t cursor_x = 0U;

    RECOMP_ENTER(UINT32_C(0x0040ED50));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_CURSOR_INT_TARGET, 4U) &&
        hle_vm_accessible(SPINWIN_CURSOR_FLOAT_TARGET, 4U)) {
        const uint32_t integer_target =
            MEM32(SPINWIN_CURSOR_INT_TARGET);
        const uint32_t float_target =
            MEM32(SPINWIN_CURSOR_FLOAT_TARGET);

        g_ecx = integer_target;
        if (integer_target == 0U && float_target == 0U) {
            /* The original exits when both cursor consumers are inactive. */
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;
        } else if (hle_vm_accessible(SPINWIN_CURSOR_RESTORE_X, 4U) &&
                   hle_vm_accessible(SPINWIN_CURSOR_RESTORE_Y, 4U) &&
                   hle_vm_accessible(SPINWIN_CURSOR_CAPTURE_REF, 4U)) {
            const uint32_t set_cursor = hle_resolve("SetCursorPos");
            const uint32_t show_cursor = hle_resolve("ShowCursor");
            const uint32_t release_capture = hle_resolve("ReleaseCapture");
            const uint32_t cursor_y = MEM32(SPINWIN_CURSOR_RESTORE_Y);
            const uint32_t show_args[1] = { UINT32_MAX };

            cursor_x = MEM32(SPINWIN_CURSOR_RESTORE_X);
            g_ecx = cursor_x;

            /* The branch's final compare is non-equal in either active case. */
            _flag_a = integer_target != 0U ? integer_target : float_target;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;

            MEM32(SPINWIN_CURSOR_INT_TARGET) = 0U;
            MEM32(SPINWIN_CURSOR_FLOAT_TARGET) = 0U;

            if (set_cursor != 0U) {
                const uint32_t args[2] = { cursor_x, cursor_y };
                RECOMP_FLAGS_OUT();
                (void)hle_call_guest(set_cursor, 2, args);
                RECOMP_FLAGS_IN();
            }
            if (show_cursor != 0U) {
                RECOMP_FLAGS_OUT();
                (void)hle_call_guest(show_cursor, 1, show_args);
                RECOMP_FLAGS_IN();
            }

            {
                const uint32_t next_count =
                    MEM32(SPINWIN_CURSOR_CAPTURE_REF) - 1U;
                MEM32(SPINWIN_CURSOR_CAPTURE_REF) = next_count;
                _flag_a = next_count;
                _flag_b = next_count;
                _cf = 0U;
                _flag_k = FK_TEST;

                if (spinwin_cursor_release_i32(next_count) > 0) {
                    result = next_count;
                } else {
                    if (release_capture != 0U) {
                        RECOMP_FLAGS_OUT();
                        result = hle_call_guest(release_capture, 0, NULL);
                        RECOMP_FLAGS_IN();
                    }
                    MEM32(SPINWIN_CURSOR_CAPTURE_REF) = 0U;
                }
            }
        }
    }

    mach_leave();

    g_ecx = cursor_x != 0U ? cursor_x : g_ecx;
    g_eax = result;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
