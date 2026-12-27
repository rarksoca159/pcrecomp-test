#include "recomp_types.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GUEST_BASE UINT32_C(0x10000000)
#define STACK_VA (GUEST_BASE + UINT32_C(0x1000))
#define SOURCE_VA (GUEST_BASE + UINT32_C(0x2000))
#define DESTINATION_VA (GUEST_BASE + UINT32_C(0x4000))
#define GUEST_BYTES UINT32_C(0x10000)

uint32_t g_eax, g_ecx, g_edx, g_esp;
uint32_t g_ebx, g_esi, g_edi, g_ebp;
uint32_t g_cur_func, g_cur_caller_func;
ptrdiff_t g_mem_base;
static uint8_t guest_memory[GUEST_BYTES];

void sub_004113C0(void);
void mach_enter(void) {}
void mach_leave(void) {}

int hle_vm_accessible(uint32_t address, uint32_t size)
{
    return address >= GUEST_BASE && size != 0U &&
           (uint64_t)address + size <=
               (uint64_t)GUEST_BASE + sizeof guest_memory;
}

static uint8_t *guest_ptr(uint32_t address)
{
    return guest_memory + (address - GUEST_BASE);
}

static void write_u32(uint32_t address, uint32_t value)
{
    memcpy(guest_ptr(address), &value, sizeof value);
}

static unsigned int passed;
static unsigned int failed;

static void check(const char *name, int condition)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}

static void run_decoder(uint32_t destination, uint32_t source,
                        uint32_t output_size)
{
    memset(guest_ptr(STACK_VA), 0, 16U);
    write_u32(STACK_VA, UINT32_C(0xDEADBEEF));
    write_u32(STACK_VA + 4U, destination);
    write_u32(STACK_VA + 8U, source);
    write_u32(STACK_VA + 12U, output_size);

    g_esp = STACK_VA;
    g_ebx = UINT32_C(0xB1B1B1B1);
    g_ebp = UINT32_C(0xB2B2B2B2);
    g_esi = UINT32_C(0xB3B3B3B3);
    g_edi = UINT32_C(0xB4B4B4B4);
    sub_004113C0();
}

int main(void)
{
    const uint8_t literal[] = {0x02U, 'A', 'B', 'C'};
    const uint8_t repeat[] = {0x80U, 'Z'};

    g_mem_base = (ptrdiff_t)((uintptr_t)guest_memory -
                             (uintptr_t)GUEST_BASE);
    memset(guest_memory, 0, sizeof guest_memory);

    memcpy(guest_ptr(SOURCE_VA), literal, sizeof literal);
    memset(guest_ptr(DESTINATION_VA), 0xCC, 256U);
    run_decoder(DESTINATION_VA, SOURCE_VA, 3U);
    check("literal decode returns four consumed bytes",
          g_eax == sizeof literal);
    check("literal output matches the guest source",
          memcmp(guest_ptr(DESTINATION_VA), "ABC", 3U) == 0);
    check("callee-saved registers are preserved",
          g_ebx == UINT32_C(0xB1B1B1B1) &&
          g_ebp == UINT32_C(0xB2B2B2B2) &&
          g_esi == UINT32_C(0xB3B3B3B3) &&
          g_edi == UINT32_C(0xB4B4B4B4));
    check("cdecl return advances past the return address",
          g_esp == STACK_VA + 4U);
    check("SUB EAX, EBP return flags are recorded",
          g_flag_k == FK_CMP && g_flag_a == SOURCE_VA + sizeof literal &&
          g_flag_b == SOURCE_VA);

    memcpy(guest_ptr(SOURCE_VA), repeat, sizeof repeat);
    memset(guest_ptr(DESTINATION_VA), 0xCC, 256U);
    run_decoder(DESTINATION_VA, SOURCE_VA, 1U);
    check("repeat decoder returns two consumed bytes",
          g_eax == sizeof repeat);
    check("0x80 guest packet writes 129 repeated bytes",
          guest_ptr(DESTINATION_VA)[0] == 'Z' &&
          guest_ptr(DESTINATION_VA)[128] == 'Z' &&
          guest_ptr(DESTINATION_VA)[129] == 0xCCU);

    run_decoder(0U, 0U, 0U);
    check("zero-length output returns zero without guest pointers",
          g_eax == 0U);

    run_decoder(UINT32_C(0xF0000000), SOURCE_VA, 3U);
    check("unmapped destination is rejected", g_eax == 0U);

    run_decoder(DESTINATION_VA, GUEST_BASE + GUEST_BYTES - 1U, 3U);
    check("unmapped compressed input stops safely after the control byte",
          g_eax == 1U);

    printf("Spin & Win ByteRun HLE tests: %u passed, %u failed\n",
           passed, failed);
    return failed == 0U ? 0 : 1;
}
