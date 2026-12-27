#include "recomp_types.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GUEST_BASE UINT32_C(0x00916000)
#define GUEST_BYTES UINT32_C(0x00002000)
#define STACK_VA UINT32_C(0x00916100)
#define TABLE_A UINT32_C(0x00917728)
#define TABLE_B UINT32_C(0x00917748)
#define RECORDS_VA UINT32_C(0x00917000)
#define ALLOC_A UINT32_C(0x00917100)
#define ALLOC_B UINT32_C(0x00917200)
#define CONFIG_OPEN UINT32_C(0x0040FB60)
#define CONFIG_READ UINT32_C(0x00415232)
#define CONFIG_CLOSE UINT32_C(0x0040FB80)
#define FREE_VA UINT32_C(0x004101E0)
#define ATEXIT_VA UINT32_C(0x004146C2)

uint32_t g_eax, g_ecx, g_edx, g_esp;
uint32_t g_ebx, g_esi, g_edi, g_ebp;
uint32_t g_cur_func, g_cur_caller_func;
ptrdiff_t g_mem_base;
double g_st[8];
int g_fp_top;
uint16_t g_fpu_cw;
static uint8_t guest_memory[GUEST_BYTES];

void sub_00411420(void);
void sub_00411460(void);
void sub_00411490(void);
void sub_004114D0(void);
void sub_004114E0(void);
void sub_004114F0(void);
void sub_00411500(void);
void sub_00411510(void);
void sub_00411520(void);
void sub_00411530(void);
void mach_enter(void) {}
void mach_leave(void) {}

static unsigned int passed, failed;
static uint32_t calls[32][5];
static unsigned int call_count;
static uint32_t freed[16];
static unsigned int free_count;
static uint32_t mock_open_result = UINT32_C(0x55667788);

int hle_vm_accessible(uint32_t address, uint32_t size)
{
    return address >= GUEST_BASE && size != 0U &&
           (uint64_t)address + size <=
               (uint64_t)GUEST_BASE + GUEST_BYTES;
}

uint32_t hle_call_guest(uint32_t target, int nargs, const uint32_t *args)
{
    if (call_count < 32U) {
        calls[call_count][0] = target;
        calls[call_count][1] = (uint32_t)nargs;
        for (int i = 0; i < nargs && i < 3; ++i)
            calls[call_count][2U + (unsigned int)i] =
                args != NULL ? args[i] : 0U;
        ++call_count;
    }
    g_flag_k = FK_TEST;
    g_flag_a = target;
    g_flag_b = target;
    g_flag_cf = 0U;

    if (target == CONFIG_OPEN) return mock_open_result;
    if (target == FREE_VA && nargs == 1 && args != NULL) {
        if (free_count < 16U) freed[free_count++] = args[0];
        return 0U;
    }
    if (target == ATEXIT_VA) return 1U;
    return UINT32_C(0xA5A5A5A5);
}

static uint8_t *guest_ptr(uint32_t address)
{
    return guest_memory + (address - GUEST_BASE);
}

static void write_u32(uint32_t address, uint32_t value)
{
    memcpy(guest_ptr(address), &value, sizeof value);
}

static void write_f32(uint32_t address, float value)
{
    memcpy(guest_ptr(address), &value, sizeof value);
}

static void check(const char *name, int condition)
{
    if (condition) ++passed;
    else { ++failed; printf("FAIL: %s\n", name); }
}

static void reset_calls(void)
{
    memset(calls, 0, sizeof calls);
    call_count = 0U;
    free_count = 0U;
    memset(freed, 0, sizeof freed);
}

static void prepare_stack(void)
{
    memset(guest_ptr(STACK_VA), 0, 32U);
    write_u32(STACK_VA, UINT32_C(0xDEADBEEF));
    g_esp = STACK_VA;
}

static void write_math_args(void)
{
    write_f32(STACK_VA + 4U, 1.0f);
    write_f32(STACK_VA + 8U, 2.0f);
    write_f32(STACK_VA + 12U, 4.0f);
    write_f32(STACK_VA + 16U, 6.0f);
}

static void test_config_reader(void)
{
    reset_calls();
    prepare_stack();
    write_u32(STACK_VA + 4U, 77U);
    sub_00411420();

    check("configuration file opens with the recovered constants",
          call_count == 3U && calls[0][0] == CONFIG_OPEN &&
          calls[0][1] == 3U && calls[0][2] == UINT32_C(0x00424C84) &&
          calls[0][3] == UINT32_C(0x00424C8C) && calls[0][4] == 0U);
    check("configuration lookup receives handle, key, and default",
          calls[1][0] == CONFIG_READ && calls[1][2] == mock_open_result &&
          calls[1][3] == UINT32_C(0x0042480C) && calls[1][4] == 77U);
    check("configuration handle is closed after lookup",
          calls[2][0] == CONFIG_CLOSE && calls[2][2] == mock_open_result);
    check("configuration wrapper returns cdecl and preserves ESI",
          g_esp == STACK_VA + 4U && g_esi == 0U);

    reset_calls();
    prepare_stack();
    mock_open_result = 0U;
    sub_00411420();
    check("failed configuration open skips lookup and close",
          call_count == 1U && g_eax == 0U);
    mock_open_result = UINT32_C(0x55667788);
}

static void test_math_helpers(void)
{
    prepare_stack();
    write_math_args();
    g_fp_top = 0;
    sub_00411460();
    check("distance helper pushes five onto the shared x87 stack",
          g_fp_top == 1 && fabs(g_st[0] - 5.0) < 1e-12);
    check("distance helper returns with cdecl stack balance",
          g_esp == STACK_VA + 4U);

    prepare_stack();
    write_math_args();
    g_fp_top = 0;
    memset(g_st, 0, sizeof g_st);
    sub_00411490();
    check("angle helper pushes atan2(dx,dy) onto the x87 stack",
          g_fp_top == 1 && fabs(g_st[0] - atan2(3.0, 4.0)) < 1e-12);
}

static void test_table_initializers_and_registration(void)
{
    reset_calls();
    memset(guest_ptr(TABLE_A), 0xA5, 0x18U);
    prepare_stack();
    sub_004114D0();
    check("table A initialization zeros 0x18 bytes",
          memcmp(guest_ptr(TABLE_A), (uint8_t[0x18]){0}, 0x18U) == 0);
    check("table A cleanup callback is registered",
          call_count == 1U && calls[0][0] == ATEXIT_VA &&
          calls[0][2] == UINT32_C(0x00411500));

    reset_calls();
    memset(guest_ptr(TABLE_A), 0xA5, 0x18U);
    prepare_stack();
    sub_004114E0();
    check("direct table A initializer clears all six DWORDs",
          memcmp(guest_ptr(TABLE_A), (uint8_t[0x18]){0}, 0x18U) == 0 &&
          call_count == 0U);

    reset_calls();
    prepare_stack();
    sub_004114F0();
    check("table A registration thunk passes cleanup callback only",
          call_count == 1U && calls[0][0] == ATEXIT_VA &&
          calls[0][2] == UINT32_C(0x00411500));

    reset_calls();
    memset(guest_ptr(TABLE_B), 0xA5, 0x18U);
    prepare_stack();
    sub_00411510();
    check("table B initialization clears six DWORDs and registers callback",
          memcmp(guest_ptr(TABLE_B), (uint8_t[0x18]){0}, 0x18U) == 0 &&
          call_count == 1U && calls[0][0] == ATEXIT_VA &&
          calls[0][2] == UINT32_C(0x00411540));

    reset_calls();
    memset(guest_ptr(TABLE_B), 0xA5, 0x18U);
    prepare_stack();
    sub_00411520();
    check("direct table B initializer clears six DWORDs",
          memcmp(guest_ptr(TABLE_B), (uint8_t[0x18]){0}, 0x18U) == 0 &&
          call_count == 0U);

    reset_calls();
    prepare_stack();
    sub_00411530();
    check("table B registration thunk passes callback 0x00411540",
          call_count == 1U && calls[0][0] == ATEXIT_VA &&
          calls[0][2] == UINT32_C(0x00411540));
}

static void test_table_cleanup(void)
{
    reset_calls();
    memset(guest_ptr(TABLE_A), 0xA5, 0x18U);
    write_u32(TABLE_A + 4U, 2U);
    write_u32(TABLE_A + 8U, 8U);
    write_u32(TABLE_A + 0x14U, RECORDS_VA);
    write_u32(RECORDS_VA, ALLOC_A);
    write_u32(RECORDS_VA + 0x10U, ALLOC_B);
    prepare_stack();
    sub_00411500();

    check("cleanup frees both record payloads and the table",
          free_count == 3U && freed[0] == ALLOC_A &&
          freed[1] == ALLOC_B && freed[2] == RECORDS_VA);
    check("cleanup clears count, capacity, and record-array pointer",
          MEM32(TABLE_A + 4U) == 0U && MEM32(TABLE_A + 8U) == 0U &&
          MEM32(TABLE_A + 0x14U) == 0U);
    check("cleanup leaves unrelated table fields intact",
          MEM32(TABLE_A) == UINT32_C(0xA5A5A5A5) &&
          MEM32(TABLE_A + 0x0CU) == UINT32_C(0xA5A5A5A5) &&
          MEM32(TABLE_A + 0x10U) == UINT32_C(0xA5A5A5A5));
}

int main(void)
{
    g_mem_base = (ptrdiff_t)((uintptr_t)guest_memory - (uintptr_t)GUEST_BASE);
    memset(guest_memory, 0, sizeof guest_memory);
    test_config_reader();
    test_math_helpers();
    test_table_initializers_and_registration();
    test_table_cleanup();
    printf("Spin & Win runtime-helper HLE tests: %u passed, %u failed\n",
           passed, failed);
    return failed == 0U ? 0 : 1;
}
