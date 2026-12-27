/* Live replacements for SpinWin.exe sub_0040EE20, sub_0040EE30, and
 * sub_0040EE40. The first two set/clear the context-state sentinel; the third
 * returns the input-state mask only while that sentinel is clear.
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

/* Return the input-state mask in EAX only while the context-state word is
 * clear. The original also loads the mask into ECX and leaves the final AND
 * flags visible to the caller.
 */
void sub_0040EE40(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t context_state = 0U;
    uint32_t input_mask = 0U;

    RECOMP_ENTER(UINT32_C(0x0040EE40));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_CONTEXT_STATE_SENTINEL, 4U))
        context_state = MEM32(SPINWIN_CONTEXT_STATE_SENTINEL);
    if (hle_vm_accessible(UINT32_C(0x008ECE7C), 4U))
        input_mask = MEM32(UINT32_C(0x008ECE7C));

    {
        const uint32_t gate = context_state == 0U ? UINT32_MAX : 0U;
        g_ecx = input_mask;
        g_eax = gate & input_mask;

        /* Preserve the original AND operands for lazy flag evaluation. */
        _flag_a = gate;
        _flag_b = input_mask;
    }
    _cf = 0U;
    _flag_k = FK_TEST;

    mach_leave();

    /* Plain RET: no stack arguments are removed. */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
