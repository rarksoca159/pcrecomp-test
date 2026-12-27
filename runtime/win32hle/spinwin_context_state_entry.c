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


#define SPINWIN_INPUT_STATE_BYTES UINT32_C(0x008ECD74)
#define SPINWIN_INPUT_CONTEXT_GATE UINT32_C(0x008ECB80)
#define SPINWIN_INPUT_ACTIVE_GATE UINT32_C(0x008ED564)

static int spinwin_input_queries_enabled(void)
{
    if (!hle_vm_accessible(SPINWIN_INPUT_CONTEXT_GATE, 4U) ||
        !hle_vm_accessible(SPINWIN_INPUT_ACTIVE_GATE, 4U))
        return 0;

    return MEM32(SPINWIN_INPUT_CONTEXT_GATE) == 0U &&
           MEM32(SPINWIN_INPUT_ACTIVE_GATE) == 0U;
}

static int spinwin_input_state_byte(uint32_t entry_esp, uint8_t *state)
{
    uint32_t index;
    uint32_t address;

    if (entry_esp > UINT32_MAX - 4U ||
        !hle_vm_accessible(entry_esp + 4U, 4U))
        return 0;

    index = MEM32(entry_esp + 4U);
    if (index > UINT32_MAX - SPINWIN_INPUT_STATE_BYTES)
        return 0;

    address = SPINWIN_INPUT_STATE_BYTES + index;
    if (!hle_vm_accessible(address, 1U))
        return 0;

    *state = MEM8(address);
    return 1;
}

/* True only for a newly-set input-state byte (value 1). The assembly's final
 * DEC EAX returns -1 for value 1 and zero for every other byte value.
 */
void sub_0040EE60(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint8_t state = 0U;

    RECOMP_ENTER(UINT32_C(0x0040EE60));
    mach_enter();

    if (spinwin_input_queries_enabled() &&
        spinwin_input_state_byte(entry_esp, &state)) {
        const int is_new = state == 1U;
        const uint32_t before_dec = is_new ? 0U : 1U;

        g_eax = is_new ? UINT32_MAX : 0U;

        /* Exact final instruction state: NEG EAX followed by DEC EAX. DEC
         * preserves the carry flag produced by NEG (set when state != 1).
         */
        _flag_a = before_dec;
        _flag_b = 1U;
        _cf = is_new ? 0U : 1U;
        _flag_k = FK_DEC;
    } else {
        /* Either global gate is active: the original returns via XOR EAX,EAX. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    mach_leave();

    /* One cdecl argument remains for the caller to remove. */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* True for input-state byte values 1 or 2; all other values return zero. */
void sub_0040EE90(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint8_t state = 0U;

    RECOMP_ENTER(UINT32_C(0x0040EE90));
    mach_enter();

    if (spinwin_input_queries_enabled() &&
        spinwin_input_state_byte(entry_esp, &state) &&
        (state == 1U || state == 2U)) {
        g_eax = UINT32_MAX;
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        /* The generated code returns through XOR EAX,EAX on every false path. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    mach_leave();

    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* Clear the 256-byte input-state table and the associated state words. The
 * original preserves EDI, zeros EAX and ECX, and leaves the XOR flags set.
 */
void sub_0040EED0(void)
{
    const uint32_t entry_esp = g_esp;
    static const uint32_t clear_words[] = {
        UINT32_C(0x008ECE7C),
        UINT32_C(0x008EE678),
        UINT32_C(0x008EEE90),
        UINT32_C(0x008EE67C),
        UINT32_C(0x008EEE94),
        UINT32_C(0x008ED554),
        UINT32_C(0x008ECEA8),
        UINT32_C(0x008ECB84),
        UINT32_C(0x008ECCB4)
    };
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x0040EED0));

    /* REP STOSD follows XOR EAX,EAX without changing arithmetic flags. */
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

    mach_enter();

    if (hle_vm_accessible(SPINWIN_INPUT_STATE_BYTES, UINT32_C(0x100))) {
        for (uint32_t i = 0U; i < UINT32_C(0x40); ++i)
            MEM32(SPINWIN_INPUT_STATE_BYTES + i * 4U) = 0U;
    }

    for (size_t i = 0U; i < sizeof clear_words / sizeof clear_words[0]; ++i) {
        if (hle_vm_accessible(clear_words[i], 4U))
            MEM32(clear_words[i]) = 0U;
    }

    g_eax = 0U;
    g_ecx = 0U;

    mach_leave();

    /* EDI is unchanged (the assembly pushes and restores it); RET is cdecl. */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
