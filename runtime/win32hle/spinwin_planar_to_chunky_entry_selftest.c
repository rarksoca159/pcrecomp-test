#include "recomp_types.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GUEST_BASE UINT32_C(0x10000000)
#define STACK_VA (GUEST_BASE + UINT32_C(0x1000))
#define SOURCE_VA (GUEST_BASE + UINT32_C(0x2000))
#define DESTINATION_VA (GUEST_BASE + UINT32_C(0x4000))
#define GUEST_BYTES UINT32_C(0x10000)
#define ALLOCATOR_VA UINT32_C(0x004101A0)

uint32_t g_eax, g_ecx, g_edx, g_esp;
uint32_t g_ebx, g_esi, g_edi, g_ebp;
uint32_t g_cur_func, g_cur_caller_func;
ptrdiff_t g_mem_base;
static uint8_t guest_memory[GUEST_BYTES];

void sub_00411110(void);
void mach_enter(void) {}
void mach_leave(void) {}

static uint32_t allocation_size;
static unsigned int allocation_calls;

int hle_vm_accessible(uint32_t address, uint32_t size)
{
    return address >= GUEST_BASE &&
           (uint64_t)address + size <=
               (uint64_t)GUEST_BASE + sizeof guest_memory;
}

uint32_t hle_call_guest(uint32_t target, int nargs, const uint32_t *args)
{
    if (target != ALLOCATOR_VA || nargs != 1 || args == NULL)
        return 0U;
    allocation_size = args[0];
    ++allocation_calls;
    if (allocation_size > GUEST_BYTES - (DESTINATION_VA - GUEST_BASE))
        return 0U;
    memset(guest_memory + (DESTINATION_VA - GUEST_BASE), 0, allocation_size);
    return DESTINATION_VA;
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

static void check(const char *name, int condition)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}

static void run_wrapper(uint32_t source, uint32_t plane_count,
                        uint32_t width, uint32_t height)
{
    memset(guest_ptr(STACK_VA), 0, 0x1CU);
    write_u32(STACK_VA, UINT32_C(0xDEADBEEF));
    write_u32(STACK_VA + 4U, UINT32_C(0x11111111));
    write_u32(STACK_VA + 8U, source);
    write_u32(STACK_VA + 12U, plane_count);
    write_u32(STACK_VA + 16U, UINT32_MAX);
    write_u32(STACK_VA + 20U, width);
    write_u32(STACK_VA + 24U, height);

    g_esp = STACK_VA;
    g_ebx = 0xB1B1B1B1U;
    g_ebp = 0xB2B2B2B2U;
    g_esi = 0xB3B3B3B3U;
    g_edi = 0xB4B4B4B4U;
    sub_00411110();
}

int main(void)
{
    static const uint8_t expected[4] = {1U, 2U, 1U, 0U};
    g_mem_base = (ptrdiff_t)((uintptr_t)guest_memory -
                             (uintptr_t)GUEST_BASE);

    memset(guest_memory, 0, sizeof guest_memory);
    guest_ptr(SOURCE_VA)[0] = 0x80U;
    guest_ptr(SOURCE_VA)[1] = 0x40U;
    guest_ptr(SOURCE_VA)[8] = 0x80U;
    allocation_calls = 0U;
    run_wrapper(SOURCE_VA, 2U, 2U, 2U);

    check("allocator is invoked once for the guest result buffer",
          allocation_calls == 1U);
    check("PE allocation includes 16 trailing pixels",
          allocation_size == 20U);
    check("returned EAX is the guest destination pointer",
          g_eax == DESTINATION_VA);
    check("chunky pixels match the planar input",
          memcmp(guest_ptr(DESTINATION_VA), expected, sizeof expected) == 0);
    check("callee-saved registers are restored",
          g_ebx == 0xB1B1B1B1U && g_ebp == 0xB2B2B2B2U &&
          g_esi == 0xB3B3B3B3U && g_edi == 0xB4B4B4B4U);
    check("cdecl stack returns past the return address",
          g_esp == STACK_VA + 4U);
    check("ADD ESP epilogue flags are preserved",
          g_flag_k == FK_ADD && g_flag_a == STACK_VA - 0x50U &&
          g_flag_b == 0x50U);

    allocation_calls = 0U;
    run_wrapper(SOURCE_VA, 0U, 2U, 2U);
    check("zero-plane input does not allocate", allocation_calls == 0U);
    check("invalid input returns a null pointer", g_eax == 0U);

    allocation_calls = 0U;
    run_wrapper(UINT32_C(0xF0000000), 2U, 2U, 2U);
    check("unmapped source does not allocate", allocation_calls == 0U);
    check("unmapped source returns a null pointer", g_eax == 0U);

    printf("Spin & Win planar-to-chunky HLE tests: %u passed, %u failed\n",
           passed, failed);
    return failed == 0U ? 0 : 1;
}
