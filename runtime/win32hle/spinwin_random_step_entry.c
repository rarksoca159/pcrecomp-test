/*
 * Spin & Win sub_0040F2B0 — advance the 17-entry additive PRNG and return
 * its next [0,1) value on the x87 stack.
 */
#include "win32hle.h"

#include <stdint.h>
#include <string.h>

#define SPINWIN_RANDOM_TABLE       UINT32_C(0x008ECCC8)
#define SPINWIN_RANDOM_COUNTER     UINT32_C(0x008ECD54)
#define SPINWIN_RANDOM_LIMIT       UINT32_C(0x008ECD58)
#define SPINWIN_RANDOM_VALUE_LO    UINT32_C(0x008ECD60)
#define SPINWIN_RANDOM_VALUE_HI    UINT32_C(0x008ECD64)
#define SPINWIN_RANDOM_SLOTS       UINT32_C(17)

static uint32_t spinwin_ror32(uint32_t value, unsigned int count)
{
    return (value >> count) | (value << (32U - count));
}

void sub_0040F2B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    uint32_t counter;
    uint32_t limit;
    uint32_t low_word = 0U;
    uint32_t high_word = 0U;
    uint32_t random_high = 0U;
    uint32_t random_low = 0U;
    uint32_t value_address = 0U;

    RECOMP_ENTER(UINT32_C(0x0040F2B0));
    mach_enter();

    counter = MEM32(SPINWIN_RANDOM_COUNTER);
    limit = MEM32(SPINWIN_RANDOM_LIMIT);
    if (counter < SPINWIN_RANDOM_SLOTS &&
        limit < SPINWIN_RANDOM_SLOTS) {
        const uint32_t counter_address =
            SPINWIN_RANDOM_TABLE + counter * 8U;
        const uint32_t limit_address =
            SPINWIN_RANDOM_TABLE + limit * 8U;

        if (hle_vm_accessible(counter_address, 8U) &&
            hle_vm_accessible(limit_address, 8U) &&
            hle_vm_accessible(SPINWIN_RANDOM_COUNTER, 4U) &&
            hle_vm_accessible(SPINWIN_RANDOM_LIMIT, 4U) &&
            hle_vm_accessible(SPINWIN_RANDOM_VALUE_LO, 8U)) {
            const uint32_t counter_low = MEM32(counter_address);
            const uint32_t counter_high = MEM32(counter_address + 4U);
            const uint32_t limit_low = MEM32(limit_address);
            const uint32_t limit_high = MEM32(limit_address + 4U);

            /* The PE cross-mixes the halves: ROR 5 of this entry's high
             * word is added to the other entry's high word for the new low
             * dword; ROR 13 of its low word builds the new high dword. */
            random_low = spinwin_ror32(counter_high, 5U) + limit_high;
            random_high = spinwin_ror32(counter_low, 13U) + limit_low;

            MEM32(counter_address) = random_low;
            MEM32(counter_address + 4U) = random_high;

            /* Both indices count down through 16..0, wrapping to 16. */
            MEM32(SPINWIN_RANDOM_COUNTER) =
                counter == 0U ? 16U : counter - 1U;
            MEM32(SPINWIN_RANDOM_LIMIT) =
                limit == 0U ? 16U : limit - 1U;

            low_word = random_low;
            high_word = (random_high & UINT32_C(0x000FFFFF)) |
                UINT32_C(0x3FF00000);
            MEM32(SPINWIN_RANDOM_VALUE_LO) = low_word;
            MEM32(SPINWIN_RANDOM_VALUE_HI) = high_word;
            value_address = 1U;
        }
    }

    g_eax = high_word;
    g_ecx = low_word;
    g_edx = UINT32_C(16);
    g_esi = saved_esi;
    g_edi = saved_edi;

    if (value_address != 0U) {
        const uint64_t bits = ((uint64_t)high_word << 32) | low_word;
        double fraction;
        memcpy(&fraction, &bits, sizeof fraction);
        fp_push_impl(g_st, &g_fp_top, fraction);
        g_st[0] -= 1.0; /* PE constant at 0x0041D448 is exactly 1.0. */
    }

    mach_leave();

    _flag_a = high_word;
    _flag_b = high_word;
    _cf = 0U;
    _flag_k = FK_TEST;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
