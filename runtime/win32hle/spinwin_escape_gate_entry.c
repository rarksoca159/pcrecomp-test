/*
 * Spin & Win sub_0040F3A0 — clear the startup Escape-to-quit gate.
 * The window procedure at 0x0040F75E checks this DWORD before shutdown.
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_ESCAPE_QUIT_GATE UINT32_C(0x00424A14)

void sub_0040F3A0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040F3A0));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_ESCAPE_QUIT_GATE, 4U))
        MEM32(SPINWIN_ESCAPE_QUIT_GATE) = 0U;

    mach_leave();

    /* MOV [0x00424A14],0 does not modify the caller's EFLAGS. */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
