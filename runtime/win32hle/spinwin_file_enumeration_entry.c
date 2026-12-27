/* Spin & Win sub_0040F440 / sub_0040F4B0 — compact find-data records. */
#include "win32hle.h"
#include <stdint.h>

#define FIND_HANDLE UINT32_C(0x008ECF20)
#define IAT_FIND_FIRST UINT32_C(0x0041D0CC)
#define IAT_FIND_NEXT UINT32_C(0x0041D0C8)
#define FIND_DATA_SIZE UINT32_C(0x140)
#define FIND_NAME_OFFSET UINT32_C(0x2C)
#define FIND_NAME_SIZE UINT32_C(260)
#define FILE_ATTRIBUTE_DIRECTORY UINT32_C(0x10)

static uint32_t find_import(uint32_t iat, int argc, const uint32_t *argv)
{
    if (!hle_vm_accessible(iat, 4U)) return 0U;
    const uint32_t fn = MEM32(iat);
    return fn ? hle_call_guest(fn, argc, argv) : 0U;
}

static void copy_find_result(uint32_t data, uint32_t output)
{
    uint32_t length = 0U;
    if (!hle_vm_accessible(data, FIND_DATA_SIZE) ||
        output == 0U || output > UINT32_MAX - 4U)
        return;
    while (length < FIND_NAME_SIZE &&
           MEM8(data + FIND_NAME_OFFSET + length) != 0U)
        ++length;
    if (!hle_vm_accessible(output, 4U + length + 1U))
        return;
    MEM32(output) = (MEM32(data) & FILE_ATTRIBUTE_DIRECTORY) ? UINT32_MAX : 0U;
    for (uint32_t i = 0U; i <= length; ++i)
        MEM8(output + 4U + i) = MEM8(data + FIND_NAME_OFFSET + i);
}

void sub_0040F440(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi, saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t pattern = 0U, output = 0U, handle = UINT32_MAX;
    uint32_t scratch_mark, find_data;

    RECOMP_ENTER(UINT32_C(0x0040F440));
    mach_enter();
    if (entry_esp <= UINT32_MAX - 8U &&
        hle_vm_accessible(entry_esp + 4U, 8U)) {
        pattern = MEM32(entry_esp + 4U);
        output = MEM32(entry_esp + 8U);
    }
    g_ecx = pattern;
    scratch_mark = hle_scratch_mark();
    find_data = hle_scratch(FIND_DATA_SIZE);
    if (find_data && pattern) {
        const uint32_t args[2] = { pattern, find_data };
        handle = find_import(IAT_FIND_FIRST, 2, args);
    }
    if (hle_vm_accessible(FIND_HANDLE, 4U))
        MEM32(FIND_HANDLE) = handle;
    if (handle != UINT32_MAX) {
        copy_find_result(find_data, output);
        g_eax = UINT32_MAX;
        g_ecx = 0U; /* REP MOVSB consumes its remainder. */
    } else {
        g_eax = 0U;
    }
    g_esi = saved_esi;
    g_edi = saved_edi;
    hle_scratch_release(scratch_mark);
    mach_leave();
    _flag_a = entry_esp - FIND_DATA_SIZE;
    _flag_b = FIND_DATA_SIZE;
    _cf = (uint32_t)((_flag_a + _flag_b) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_0040F4B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi, saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t output = 0U, handle = UINT32_MAX;
    uint32_t scratch_mark, find_data;

    RECOMP_ENTER(UINT32_C(0x0040F4B0));
    mach_enter();
    if (entry_esp <= UINT32_MAX - 4U &&
        hle_vm_accessible(entry_esp + 4U, 4U))
        output = MEM32(entry_esp + 4U);
    if (hle_vm_accessible(FIND_HANDLE, 4U))
        handle = MEM32(FIND_HANDLE);
    g_ecx = handle;
    scratch_mark = hle_scratch_mark();
    find_data = hle_scratch(FIND_DATA_SIZE);
    if (find_data && handle != UINT32_MAX) {
        const uint32_t args[2] = { handle, find_data };
        if (find_import(IAT_FIND_NEXT, 2, args) != 0U) {
            copy_find_result(find_data, output);
            g_eax = UINT32_MAX;
            g_ecx = 0U;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }
    g_esi = saved_esi;
    g_edi = saved_edi;
    hle_scratch_release(scratch_mark);
    mach_leave();
    _flag_a = entry_esp - FIND_DATA_SIZE;
    _flag_b = FIND_DATA_SIZE;
    _cf = (uint32_t)((_flag_a + _flag_b) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
