/* Spin & Win sub_0040F3B0 — high-resolution elapsed milliseconds. */
#include "win32hle.h"
#include <stdint.h>

#define TIMER_INIT UINT32_C(0x00424A18)
#define TIMER_FREQ UINT32_C(0x008ECB98)
#define TIMER_BASE UINT32_C(0x008ECE98)
#define IAT_QPC UINT32_C(0x0041D0D4)
#define IAT_QPF UINT32_C(0x0041D0D8)
#define IAT_TIMEGETTIME UINT32_C(0x0041D1B4)

static uint32_t timer_import(uint32_t iat, int argc, const uint32_t *argv)
{
    uint32_t fn;
    if (!hle_vm_accessible(iat, 4U)) return 0U;
    fn = MEM32(iat);
    return fn ? hle_call_guest(fn, argc, argv) : 0U;
}

void sub_0040F3B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t counter, scratch_mark;

    RECOMP_ENTER(UINT32_C(0x0040F3B0));
    mach_enter();
    scratch_mark = hle_scratch_mark();
    counter = hle_scratch(8U);

    if (hle_vm_accessible(TIMER_INIT, 4U) && MEM32(TIMER_INIT) != 0U) {
        const uint32_t frequency_args[1] = { TIMER_FREQ };
        const uint32_t base_args[1] = { TIMER_BASE };
        uint32_t ok = 0U;
        if (hle_vm_accessible(TIMER_FREQ, 8U))
            ok = timer_import(IAT_QPF, 1, frequency_args);
        if (ok == 0U) {
            g_eax = timer_import(IAT_TIMEGETTIME, 0, NULL);
            g_esi = saved_esi;
            hle_scratch_release(scratch_mark);
            mach_leave();
            _flag_a = entry_esp - 8U;
            _flag_b = 8U;
            _cf = (uint32_t)((_flag_a + 8U) < _flag_a);
            _flag_k = FK_ADD;
            g_esp = entry_esp + 4U;
            RECOMP_FLAGS_OUT();
            return;
        }
        (void)timer_import(IAT_QPC, 1, base_args);
        MEM32(TIMER_INIT) = 0U;
    }

    if (counter && hle_vm_accessible(counter, 8U) &&
        hle_vm_accessible(TIMER_BASE, 8U) &&
        hle_vm_accessible(TIMER_FREQ, 8U)) {
        const uint32_t now_args[1] = { counter };
        (void)timer_import(IAT_QPC, 1, now_args);
        const uint64_t now = (uint64_t)MEM32(counter) |
            ((uint64_t)MEM32(counter + 4U) << 32);
        const uint64_t base = (uint64_t)MEM32(TIMER_BASE) |
            ((uint64_t)MEM32(TIMER_BASE + 4U) << 32);
        const uint64_t frequency = (uint64_t)MEM32(TIMER_FREQ) |
            ((uint64_t)MEM32(TIMER_FREQ + 4U) << 32);
        if (frequency != 0U) {
            const uint64_t scaled = (now - base) * UINT64_C(1000);
            const int64_t quotient = (int64_t)scaled / (int64_t)frequency;
            g_eax = (uint32_t)quotient;
            g_edx = (uint32_t)((uint64_t)quotient >> 32);
        } else {
            g_eax = 0U;
            g_edx = 0U;
        }
    } else {
        g_eax = 0U;
        g_edx = 0U;
    }

    g_esi = saved_esi;
    hle_scratch_release(scratch_mark);
    mach_leave();
    _flag_a = entry_esp - 8U;
    _flag_b = 8U;
    _cf = (uint32_t)((_flag_a + 8U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
