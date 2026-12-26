/* Live replacement for SpinWin.exe sub_0040E9C0. */
#include "win32hle.h"
#include "spinwin_flip_retry.h"

#include <stdint.h>

#define SPINWIN_FLIP_ACTIVE_GLOBAL UINT32_C(0x008ECE80)
#define SPINWIN_PRIMARY_SURFACE_GLOBAL UINT32_C(0x008ECF18)
#define SPINWIN_FLIP_VTABLE_OFFSET UINT32_C(0x2C)
#define SPINWIN_E_FAIL_INVALID_ARGUMENT UINT32_C(0x80070057)

void sub_0040E9C0(void)
{
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t entry_esp = g_esp;
    uint32_t result = 0U;
    uint32_t active_backbuffer = 0U;

    RECOMP_ENTER(UINT32_C(0x0040E9C0));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_FLIP_ACTIVE_GLOBAL, 4U)) {
        active_backbuffer = MEM32(SPINWIN_FLIP_ACTIVE_GLOBAL);
        result = active_backbuffer;
        if (active_backbuffer != 0U) {
            if (hle_vm_accessible(SPINWIN_PRIMARY_SURFACE_GLOBAL, 4U)) {
                const uint32_t surface = MEM32(SPINWIN_PRIMARY_SURFACE_GLOBAL);
                uint32_t vtable = 0U;
                uint32_t flip = 0U;

                if (surface != 0U && hle_vm_accessible(surface, 4U)) {
                    vtable = MEM32(surface);
                }
                if (vtable != 0U &&
                    hle_vm_accessible(vtable, SPINWIN_FLIP_VTABLE_OFFSET + 4U)) {
                    flip = MEM32(vtable + SPINWIN_FLIP_VTABLE_OFFSET);
                }

                if (flip != 0U) {
                    const uint32_t args[3] = { surface, 0U, 0U };
                    g_ecx = vtable;
                    do {
                        result = hle_call_guest(flip, 3, args);
                    } while (spinwin_flip_should_retry(result));
                } else {
                    result = SPINWIN_E_FAIL_INVALID_ARGUMENT;
                }
            } else {
                result = SPINWIN_E_FAIL_INVALID_ARGUMENT;
            }
        }
    }

    mach_leave();

    g_eax = result;
    if (result == 0U) {
        _flag_a = 0U;
        _flag_b = 0U;
        _flag_k = FK_TEST;
        _cf = 0U;
    } else {
        _flag_a = result;
        _flag_b = SPINWIN_FLIP_WAS_STILL_DRAWING;
        _flag_k = FK_CMP;
        _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    }
    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}
