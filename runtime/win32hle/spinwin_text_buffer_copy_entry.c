/*
 * Spin & Win sub_0040F350 — copy an optional NUL-terminated name into the
 * fixed text buffer and mark the text-state record dirty.
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_TEXT_BUFFER       UINT32_C(0x008ECF4C)
#define SPINWIN_TEXT_STATE_MARKER UINT32_C(0x008ED568)
#define SPINWIN_TEXT_SCAN_LIMIT   UINT32_C(0x00100000)

void sub_0040F350(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    uint32_t source = 0U;
    uint32_t length = 0U;
    int terminated = 0;

    RECOMP_ENTER(UINT32_C(0x0040F350));
    mach_enter();

    if (entry_esp <= UINT32_MAX - 4U &&
        hle_vm_accessible(entry_esp + 4U, 4U))
        source = MEM32(entry_esp + 4U);

    if (source == 0U) {
        /* TEST EDI,EDI is the last flag-writing instruction on this path.
         * The original leaves EAX and ECX untouched for a NULL string. */
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        while (length < SPINWIN_TEXT_SCAN_LIMIT &&
               source <= UINT32_MAX - length) {
            const uint32_t address = source + length;
            if (!hle_vm_accessible(address, 1U))
                break;
            if (MEM8(address) == 0U) {
                terminated = 1;
                break;
            }
            ++length;
        }

        if (terminated && length < UINT32_MAX) {
            const uint32_t byte_count = length + 1U;
            if (SPINWIN_TEXT_BUFFER <= UINT32_MAX - byte_count &&
                hle_vm_accessible(SPINWIN_TEXT_BUFFER, byte_count)) {
                /* REP MOVSD followed by REP MOVSB moves forward with DF=0.
                 * Keep that byte order even for overlapping guest ranges. */
                for (uint32_t i = 0U; i < byte_count; ++i)
                    MEM8(SPINWIN_TEXT_BUFFER + i) = MEM8(source + i);

                g_eax = byte_count;
                g_ecx = byte_count & 3U;
                _flag_a = byte_count;
                _flag_b = 3U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        }
    }

    if (hle_vm_accessible(SPINWIN_TEXT_STATE_MARKER, 4U))
        MEM32(SPINWIN_TEXT_STATE_MARKER) = UINT32_MAX;

    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();

    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
