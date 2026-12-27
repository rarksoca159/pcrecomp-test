#include "recomp_types.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GUEST_BASE UINT32_C(0x10000000)
#define STACK_VA (GUEST_BASE + UINT32_C(0x1000))
#define PALETTE_VA (GUEST_BASE + UINT32_C(0x2000))
#define GUEST_BYTES UINT32_C(0x10000)

uint32_t g_eax, g_ecx, g_edx, g_esp;
uint32_t g_ebx, g_esi, g_edi, g_ebp;
uint32_t g_cur_func, g_cur_caller_func;
ptrdiff_t g_mem_base;
static uint8_t guest_memory[GUEST_BYTES];

void sub_004110D0(void);

void mach_enter(void) {}
void mach_leave(void) {}

int hle_vm_accessible(uint32_t address, uint32_t size)
{
    return address >= GUEST_BASE &&
           (uint64_t)address + size <=
               (uint64_t)GUEST_BASE + sizeof guest_memory;
}

static void write_u32(uint32_t address, uint32_t value)
{
    memcpy(guest_memory + (address - GUEST_BASE), &value, sizeof value);
}

static uint8_t *guest_ptr(uint32_t address)
{
    return guest_memory + (address - GUEST_BASE);
}

static unsigned int passed;
static unsigned int failed;

static void check(const char *name, uint32_t expected, uint32_t actual)
{
    if (expected == actual) {
        ++passed;
    } else {
        ++failed;
        printf("FAIL: %s (expected 0x%08X, got 0x%08X)\n",
               name, expected, actual);
    }
}

static uint32_t run_one(uint32_t destination_bpp, uint32_t pixel,
                        uint32_t source_bpp, uint32_t palette)
{
    memset(guest_ptr(STACK_VA), 0, 20U);
    write_u32(STACK_VA, UINT32_C(0xDEADBEEF));
    write_u32(STACK_VA + 4U, destination_bpp);
    write_u32(STACK_VA + 8U, pixel);
    write_u32(STACK_VA + 12U, source_bpp);
    write_u32(STACK_VA + 16U, palette);
    g_esp = STACK_VA;
    sub_004110D0();
    check("cdecl wrapper advances ESP past return address",
          STACK_VA + 4U, g_esp);
    check("wrapper preserves ADD ESP epilogue flags", FK_ADD, g_flag_k);
    check("wrapper models ADD ESP operand", STACK_VA - 0x2CU, g_flag_a);
    check("wrapper models ADD ESP immediate", 0x2CU, g_flag_b);
    return g_eax;
}

int main(void)
{
    g_mem_base = (ptrdiff_t)((uintptr_t)guest_memory -
                             (uintptr_t)GUEST_BASE);

    check("RGB24 to RGB565", UINT32_C(0x0000FA0A),
          run_one(16U, UINT32_C(0x005640F8), 24U, 0U));

    memset(guest_ptr(PALETTE_VA), 0, 768U);
    guest_ptr(PALETTE_VA)[6] = 0xFFU;
    check("indexed palette to RGB565", UINT32_C(0x0000F800),
          run_one(16U, 2U, 8U, PALETTE_VA));

    check("RGB555 to BGR24", UINT32_C(0x00F800F8),
          run_one(24U, UINT32_C(0x00007C1F), 15U, 0U));

    check("same-depth 32-bit copy", UINT32_C(0xAABBCCDD),
          run_one(32U, UINT32_C(0xAABBCCDD), 32U, 0U));

    check("unsupported pair returns zero", 0U,
          run_one(15U, UINT32_C(0xAABBCCDD), 32U, 0U));

    check("invalid indexed palette returns zero", 0U,
          run_one(16U, 2U, 8U, UINT32_C(0xF0000000)));

    printf("Spin & Win single-pixel wrapper tests: %u passed, %u failed\n",
           passed, failed);
    return failed == 0U ? 0 : 1;
}
