/*
 * Spin & Win sub_0040F1F0 — initialize the 17-word x87/CRT pseudo-random state.
 * The PE's sub_00414BB2 sets the x87 control word to 0x173F before FRNDINT;
 * that is round-down, so each stored fractional remainder is nonnegative.
 */
#include "win32hle.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#define SPINWIN_RANDOM_TABLE UINT32_C(0x008ECCC8)
#define SPINWIN_RANDOM_TABLE_BYTES UINT32_C(140)
#define SPINWIN_RANDOM_COUNTER UINT32_C(0x008ECD54)
#define SPINWIN_RANDOM_LIMIT UINT32_C(0x008ECD58)
#define SPINWIN_RANDOM_VALUE_LO UINT32_C(0x008ECD60)
#define SPINWIN_RANDOM_VALUE_HI UINT32_C(0x008ECD64)

#define SPINWIN_RANDOM_OFFSET 0.147328926107
#define SPINWIN_RANDOM_SCALE 46.1063140045
#define SPINWIN_RANDOM_REDUCE 0.0817835148503
#define SPINWIN_CRT_CONTROL_WORD UINT16_C(0x173F)

void sub_0040F1F0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    double seed = 0.0;
    uint64_t seed_bits = 0U;

    RECOMP_ENTER(UINT32_C(0x0040F1F0));
    mach_enter();

    if (entry_esp <= UINT32_MAX - 12U &&
        hle_vm_accessible(entry_esp + 4U, 8U)) {
        seed_bits = (uint64_t)MEM32(entry_esp + 4U) |
            ((uint64_t)MEM32(entry_esp + 8U) << 32);
        memcpy(&seed, &seed_bits, sizeof seed);
    }

    if (seed < 0.0)
        seed = SPINWIN_RANDOM_OFFSET - seed;

    /* The original has no explicit iteration cap; this cap only prevents a
     * malformed non-finite seed from pinning the host in the scale-down loop. */
    for (uint32_t guard = 0U;
         seed >= 1.0 && isfinite(seed) && guard < UINT32_C(4096);
         ++guard) {
        seed *= SPINWIN_RANDOM_REDUCE;
    }
    if (!isfinite(seed))
        seed = 0.0;

    if (hle_vm_accessible(SPINWIN_RANDOM_TABLE,
                          SPINWIN_RANDOM_TABLE_BYTES)) {
        for (uint32_t i = 0U; i < UINT32_C(34); ++i) {
            volatile double value = sqrt(seed);
            value += SPINWIN_RANDOM_OFFSET;
            value *= SPINWIN_RANDOM_SCALE;

            /* sub_00414BB2 writes this exact control word and applies FRNDINT.
             * FRNDINT under RC=01 is floor(), not nearest-integer rounding. */
            g_fpu_cw = SPINWIN_CRT_CONTROL_WORD;
            seed = value - floor(value);

            /* The PE advances its destination by four bytes per qword store.
             * Consecutive stores intentionally overlap by one DWORD. */
            memcpy(hle_ptr(SPINWIN_RANDOM_TABLE + i * 4U),
                   &seed, sizeof seed);
        }
    }

    if (hle_vm_accessible(SPINWIN_RANDOM_COUNTER, 4U))
        MEM32(SPINWIN_RANDOM_COUNTER) = 0U;
    if (hle_vm_accessible(SPINWIN_RANDOM_LIMIT, 4U))
        MEM32(SPINWIN_RANDOM_LIMIT) = 10U;
    if (hle_vm_accessible(SPINWIN_RANDOM_VALUE_LO, 4U))
        MEM32(SPINWIN_RANDOM_VALUE_LO) = 0U;
    if (hle_vm_accessible(SPINWIN_RANDOM_VALUE_HI, 4U))
        MEM32(SPINWIN_RANDOM_VALUE_HI) = UINT32_C(0x3FF80000);

    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();

    /* The final loop comparison is ESI == 0x008ECD50. */
    _flag_a = UINT32_C(0x008ECD50);
    _flag_b = UINT32_C(0x008ECD50);
    _cf = 0U;
    _flag_k = FK_CMP;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
