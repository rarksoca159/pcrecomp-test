/*
 * Readable replacements for the next ten Spin & Win helper routines:
 * 0x00411420..0x00411530.
 */
#include "win32hle.h"
#include "spinwin_runtime_helpers.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#define SPINWIN_CONFIG_OPEN UINT32_C(0x0040FB60)
#define SPINWIN_CONFIG_READ UINT32_C(0x00415232)
#define SPINWIN_CONFIG_CLOSE UINT32_C(0x0040FB80)
#define SPINWIN_FREE UINT32_C(0x004101E0)
#define SPINWIN_ATEXIT_REGISTER UINT32_C(0x004146C2)
#define SPINWIN_TABLE_A UINT32_C(0x00917728)
#define SPINWIN_TABLE_B UINT32_C(0x00917748)

static int stack_range(uint32_t address, uint32_t size)
{
    return address != 0U && size != 0U &&
           (uint64_t)address + size <= UINT64_C(0x100000000) &&
           hle_vm_accessible(address, size);
}

static int read_float_argument(uint32_t entry_esp,
                               uint32_t argument_index,
                               float *value)
{
    const uint64_t address = (uint64_t)entry_esp +
                             4U + (uint64_t)argument_index * 4U;
    if (value == NULL || address > UINT32_MAX ||
        !stack_range((uint32_t)address, 4U)) {
        return 0;
    }
    memcpy(value, hle_ptr((uint32_t)address), sizeof *value);
    return 1;
}

static void push_x87_result(double value)
{
    /* The HLE target is built with the shared, non-local x87 model. */
    fp_push_impl(g_st, &g_fp_top, value);
}

static uint32_t clear_table_object(uint32_t address)
{
    if (stack_range(address, 0x18U)) {
        memset(hle_ptr(address), 0, 0x18U);
    }
    g_eax = address;
    g_ecx = 0U;
    g_flag_k = FK_TEST;
    g_flag_a = 0U;
    g_flag_b = 0U;
    g_flag_cf = 0U;
    return address;
}

static uint32_t register_cleanup_callback(uint32_t callback)
{
    uint32_t result = hle_call_guest(SPINWIN_ATEXIT_REGISTER, 1, &callback);
    g_ecx = callback; /* The original caller pops the callback into ECX. */
    g_eax = result;
    return result;
}

static uint32_t cleanup_table_object(uint32_t address)
{
    uint32_t result = 0U;

    if (!stack_range(address, 0x18U)) {
        return 0U;
    }

    const uint32_t count = MEM32(address + 4U);
    const uint32_t records = MEM32(address + 0x14U);

    if (records != 0U) {
        const uint64_t bytes = (uint64_t)count * 0x10U;
        if ((int32_t)count > 0 && bytes <= UINT32_MAX &&
            stack_range(records, (uint32_t)bytes)) {
            for (uint32_t i = 0U; i < count; ++i) {
                const uint32_t item =
                    MEM32(records + i * 0x10U);
                result = hle_call_guest(SPINWIN_FREE, 1, &item);
            }
        }

        /* The original frees the table even when the count is zero. */
        if (stack_range(records, 1U)) {
            result = hle_call_guest(SPINWIN_FREE, 1, &records);
        }
    }

    MEM32(address + 4U) = 0U;
    MEM32(address + 8U) = 0U;
    MEM32(address + 0x14U) = 0U;
    g_eax = result;
    g_ecx = address;
    return result;
}

/* sub_00411420: read a value from the game's configuration file. */
void sub_00411420(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411420));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t default_value = MEM32(entry_esp + 4U);
        const uint32_t open_args[3] = {
            UINT32_C(0x00424C84), UINT32_C(0x00424C8C), 0U
        };
        const uint32_t handle =
            hle_call_guest(SPINWIN_CONFIG_OPEN, 3, open_args);
        RECOMP_FLAGS_IN();
        result = handle;

        if (handle != 0U) {
            const uint32_t read_args[3] = {
                handle, UINT32_C(0x0042480C), default_value
            };
            (void)hle_call_guest(SPINWIN_CONFIG_READ, 3, read_args);
            RECOMP_FLAGS_IN();

            const uint32_t close_args[1] = {handle};
            result = hle_call_guest(SPINWIN_CONFIG_CLOSE, 1, close_args);
            RECOMP_FLAGS_IN();

            _flag_a = entry_esp - 20U;
            _flag_b = 0x10U;
            _cf = (uint32_t)((_flag_a + 0x10U) < _flag_a);
            _flag_k = FK_ADD;
        } else {
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00411460: Euclidean distance; the return value is on the x87 stack. */
void sub_00411460(void)
{
    const uint32_t entry_esp = g_esp;
    float x1, y1, x2, y2;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411460));
    mach_enter();

    if (stack_range(entry_esp, 20U) &&
        read_float_argument(entry_esp, 0U, &x1) &&
        read_float_argument(entry_esp, 1U, &y1) &&
        read_float_argument(entry_esp, 2U, &x2) &&
        read_float_argument(entry_esp, 3U, &y2)) {
        push_x87_result(spinwin_point_distance(x1, y1, x2, y2));
    } else {
        push_x87_result(NAN);
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00411490: angle from the vertical axis to the point-to-point vector. */
void sub_00411490(void)
{
    const uint32_t entry_esp = g_esp;
    float x1, y1, x2, y2;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411490));
    mach_enter();

    if (stack_range(entry_esp, 20U) &&
        read_float_argument(entry_esp, 0U, &x1) &&
        read_float_argument(entry_esp, 1U, &y1) &&
        read_float_argument(entry_esp, 2U, &x2) &&
        read_float_argument(entry_esp, 3U, &y2)) {
        push_x87_result(spinwin_point_angle(x1, y1, x2, y2));
    } else {
        push_x87_result(NAN);
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004114D0: initialize table A and register its cleanup callback. */
void sub_004114D0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004114D0));
    mach_enter();
    (void)clear_table_object(SPINWIN_TABLE_A);
    RECOMP_FLAGS_IN();
    (void)register_cleanup_callback(UINT32_C(0x00411500));
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004114E0: zero the first 0x18 bytes of table A's control block. */
void sub_004114E0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004114E0));
    mach_enter();
    (void)clear_table_object(SPINWIN_TABLE_A);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004114F0: register table A's cleanup callback. */
void sub_004114F0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004114F0));
    mach_enter();
    (void)register_cleanup_callback(UINT32_C(0x00411500));
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00411500: free every record in table A, then free the record array. */
void sub_00411500(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411500));
    mach_enter();
    (void)cleanup_table_object(SPINWIN_TABLE_A);
    RECOMP_FLAGS_IN();
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00411510: initialize table B and register its cleanup callback. */
void sub_00411510(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411510));
    mach_enter();
    (void)clear_table_object(SPINWIN_TABLE_B);
    RECOMP_FLAGS_IN();
    (void)register_cleanup_callback(UINT32_C(0x00411540));
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00411520: zero the first 0x18 bytes of table B's control block. */
void sub_00411520(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411520));
    mach_enter();
    (void)clear_table_object(SPINWIN_TABLE_B);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00411530: register table B's cleanup callback. */
void sub_00411530(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411530));
    mach_enter();
    (void)register_cleanup_callback(UINT32_C(0x00411540));
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
