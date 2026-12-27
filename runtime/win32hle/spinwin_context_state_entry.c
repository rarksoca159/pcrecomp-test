/* Live replacement for SpinWin.exe sub_0040EE20.
 *
 * Sets the context-state word at 0x008ECB80 to its all-bits-one sentinel.
 * This is intentionally a pure state write: the original routine does not
 * alter any general register or arithmetic flags.
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_CONTEXT_STATE_SENTINEL UINT32_C(0x008ECB80)

void sub_0040EE20(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040EE20));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_CONTEXT_STATE_SENTINEL, 4U))
        MEM32(SPINWIN_CONTEXT_STATE_SENTINEL) = UINT32_MAX;

    mach_leave();

    /* Plain RET: preserve all guest registers and flags, pop only the return
     * address, and leave argument cleanup to the caller (there are no args). */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* Clears the same context-state word. Callers select this path when their
 * context pointer is null; the routine is otherwise as inert as the setter.
 */
void sub_0040EE30(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040EE30));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_CONTEXT_STATE_SENTINEL, 4U))
        MEM32(SPINWIN_CONTEXT_STATE_SENTINEL) = 0U;

    mach_leave();

    /* Plain RET: no arguments are removed. */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
