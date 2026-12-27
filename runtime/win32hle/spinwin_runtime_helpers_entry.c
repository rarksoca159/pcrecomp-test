/*
 * Readable replacements for consecutive Spin & Win helper routines:
 * 0x00411420..0x00411C90.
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
#define SPINWIN_TABLE_C UINT32_C(0x008EDE30)
#define SPINWIN_TABLE_D UINT32_C(0x008ED5F0)
#define SPINWIN_CURRENT_RECORD UINT32_C(0x008EDE58)
#define SPINWIN_READ_U32_SWAPPED UINT32_C(0x0040FC50)
#define SPINWIN_READ_U32 UINT32_C(0x0040FD00)
#define SPINWIN_READ_STRING UINT32_C(0x0040FD40)
#define SPINWIN_READ_PIXEL UINT32_C(0x0040FF30)
#define SPINWIN_CACHE_STRING UINT32_C(0x0040C510)
#define SPINWIN_ALLOC UINT32_C(0x004101A0)
#define SPINWIN_ALLOC_DESCRIPTOR UINT32_C(0x004101B0)
#define SPINWIN_READ_STREAM_BYTES UINT32_C(0x00414D74)
#define SPINWIN_RAW_STREAM_TAG UINT32_C(0x00101010)
#define SPINWIN_STREAM_BUFFER UINT32_C(0x008ED574)
#define SPINWIN_STREAM_CURSOR UINT32_C(0x008ED594)
#define SPINWIN_REMOVE_SELECTED UINT32_C(0x004115D0)
#define SPINWIN_RESOURCE_MAP_GET_OR_CREATE UINT32_C(0x0040CD50)
#define SPINWIN_DUPLICATE_STRING UINT32_C(0x004101F0)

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

/*
 * The following entries share the same six-DWORD table lifecycle helpers.
 * Their small wrappers retain the original cdecl entry/return stack behavior.
 */
static void clear_table_entry(uint32_t table, uint32_t entrypoint)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(entrypoint);
    mach_enter();
    (void)clear_table_object(table);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static void register_cleanup_entry(uint32_t callback, uint32_t entrypoint)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(entrypoint);
    mach_enter();
    (void)register_cleanup_callback(callback);
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static void initialize_table_entry(uint32_t table, uint32_t callback,
                                   uint32_t entrypoint)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(entrypoint);
    mach_enter();
    (void)clear_table_object(table);
    RECOMP_FLAGS_IN();
    (void)register_cleanup_callback(callback);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static void cleanup_table_entry(uint32_t table, uint32_t entrypoint)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(entrypoint);
    mach_enter();
    (void)cleanup_table_object(table);
    RECOMP_FLAGS_IN();
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0040CF60: resolve the record at the table's signed current index. */
static uint32_t current_table_record(uint32_t table)
{
    if (!stack_range(table, 0x18U)) {
        return 0U;
    }

    const int32_t index = (int32_t)MEM32(table + 0x0CU);
    const int32_t count = (int32_t)MEM32(table + 4U);
    const uint32_t records = MEM32(table + 0x14U);

    if (index < 0 || count <= 0 || index >= count) {
        return 0U;
    }

    const uint64_t bytes = (uint64_t)(uint32_t)count * 0x10U;
    if (bytes > UINT32_MAX || !stack_range(records, (uint32_t)bytes)) {
        return 0U;
    }

    const uint32_t record = records + (uint32_t)index * 0x10U;
    return stack_range(record, 0x10U) ? record : 0U;
}

/*
 * sub_0040CE30: release a table record's first pointer, compact following
 * 16-byte entries, decrement the count, and clamp the current index.
 */
static uint32_t remove_table_record(uint32_t table, uint32_t record)
{
    if (!stack_range(table, 0x18U) || !stack_range(record, 0x10U)) {
        return 0U;
    }

    const uint32_t records = MEM32(table + 0x14U);
    const int32_t signed_count = (int32_t)MEM32(table + 4U);
    if (signed_count <= 0 || record < records) {
        return 0U;
    }

    const uint32_t count = (uint32_t)signed_count;
    const uint32_t offset = record - records;
    if ((offset & 0x0FU) != 0U) {
        return 0U;
    }

    const uint32_t slot = offset >> 4U;
    const uint64_t total_bytes = (uint64_t)count * 0x10U;
    if (slot >= count || total_bytes > UINT32_MAX ||
        !stack_range(records, (uint32_t)total_bytes)) {
        return 0U;
    }

    const uint32_t payload = MEM32(record);
    (void)hle_call_guest(SPINWIN_FREE, 1, &payload);

    const uint32_t trailing = count - slot - 1U;
    if (trailing != 0U) {
        const size_t move_bytes = (size_t)trailing * 0x10U;
        memmove(hle_ptr(record), hle_ptr(record + 0x10U), move_bytes);
    }

    const uint32_t new_count = count - 1U;
    MEM32(table + 4U) = new_count;

    int32_t current = (int32_t)MEM32(table + 0x0CU);
    if (current >= (int32_t)new_count) {
        --current;
    }
    MEM32(table + 0x0CU) = (uint32_t)current;

    g_ecx = new_count;
    g_edx = offset;
    return UINT32_MAX;
}

/* sub_00411540: release the second table's records and backing array. */
void sub_00411540(void)
{
    cleanup_table_entry(SPINWIN_TABLE_B, UINT32_C(0x00411540));
}

/* sub_00411550: initialize table C and register its cleanup callback. */
void sub_00411550(void)
{
    initialize_table_entry(SPINWIN_TABLE_C, UINT32_C(0x00411580),
                           UINT32_C(0x00411550));
}

/* sub_00411560: clear table C's six-DWORD control block. */
void sub_00411560(void)
{
    clear_table_entry(SPINWIN_TABLE_C, UINT32_C(0x00411560));
}

/* sub_00411570: register table C's cleanup callback. */
void sub_00411570(void)
{
    register_cleanup_entry(UINT32_C(0x00411580), UINT32_C(0x00411570));
}

/* sub_00411580: release table C's records and backing array. */
void sub_00411580(void)
{
    cleanup_table_entry(SPINWIN_TABLE_C, UINT32_C(0x00411580));
}

/* sub_00411590: initialize table D and register its cleanup callback. */
void sub_00411590(void)
{
    initialize_table_entry(SPINWIN_TABLE_D, UINT32_C(0x004115C0),
                           UINT32_C(0x00411590));
}

/* sub_004115A0: clear table D's six-DWORD control block. */
void sub_004115A0(void)
{
    clear_table_entry(SPINWIN_TABLE_D, UINT32_C(0x004115A0));
}

/* sub_004115B0: register table D's cleanup callback. */
void sub_004115B0(void)
{
    register_cleanup_entry(UINT32_C(0x004115C0), UINT32_C(0x004115B0));
}

/* sub_004115C0: release table D's records and backing array. */
void sub_004115C0(void)
{
    cleanup_table_entry(SPINWIN_TABLE_D, UINT32_C(0x004115C0));
}

/*
 * sub_004115D0: destroy the selected table-B record. The nested object owns
 * allocations at +0x14 and +0x18; the record owns that object at +8 and a
 * separate payload at +0. The shared table-removal behavior then compacts
 * the record array and adjusts the current index.
 */
void sub_004115D0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x004115D0));
    mach_enter();

    g_ecx = SPINWIN_TABLE_B;
    const uint32_t record = current_table_record(SPINWIN_TABLE_B);
    g_eax = record;
    g_edi = record;
    g_ebx = 0U;

    _flag_a = record;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_CMP;

    if (record != 0U) {
        const uint32_t nested = MEM32(record + 8U);
        g_esi = nested;

        if (nested != 0U) {
            if (stack_range(SPINWIN_CURRENT_RECORD, 4U) &&
                MEM32(SPINWIN_CURRENT_RECORD) == nested) {
                MEM32(SPINWIN_CURRENT_RECORD) = 0U;
            }

            if (stack_range(nested, 0x1CU)) {
                const uint32_t first = MEM32(nested + 0x14U);
                if (first != 0U) {
                    (void)hle_call_guest(SPINWIN_FREE, 1, &first);
                    MEM32(nested + 0x14U) = 0U;
                }

                const uint32_t second = MEM32(nested + 0x18U);
                if (second != 0U) {
                    (void)hle_call_guest(SPINWIN_FREE, 1, &second);
                    MEM32(nested + 0x18U) = 0U;
                }
            }
        }

        /* The original calls free even when the nested pointer is NULL. */
        (void)hle_call_guest(SPINWIN_FREE, 1, &nested);
        MEM32(record + 8U) = 0U;

        result = remove_table_record(SPINWIN_TABLE_B, record);
        if (result != 0U) {
            _flag_a = UINT32_MAX;
            _flag_b = UINT32_MAX;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00411640: drain table B from the front. Each pass selects index zero and
 * delegates record destruction/compaction to sub_004115D0. When no records
 * remain, invalidate the shared active-record pointer.
 */
void sub_00411640(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t count;

    RECOMP_ENTER(UINT32_C(0x00411640));
    mach_enter();

    count = MEM32(SPINWIN_TABLE_B + 4U);
    g_eax = count;
    g_esi = 0U;

    _flag_a = count;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_CMP;

    while (count != 0U) {
        uint32_t result;

        MEM32(SPINWIN_TABLE_B + 0x0CU) = 0U;
        result = hle_call_guest(SPINWIN_REMOVE_SELECTED, 0, NULL);
        g_eax = result;
        RECOMP_FLAGS_IN();

        count = MEM32(SPINWIN_TABLE_B + 4U);
        _flag_a = count;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;
    }

    MEM32(SPINWIN_CURRENT_RECORD) = 0U;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00411670: decode one image/resource record from the selected stream.
 * Scalar/string readers remain the original HLE-backed parser entries. Float
 * fields are copied as their four raw IEEE bytes, matching the native FLD/FSTP
 * path without depending on a host-side x87 return value.
 */
static int read_resource_float(uint32_t stream, uint32_t destination)
{
    if (!stack_range(destination, 4U)) {
        return 0;
    }

    if (stream == SPINWIN_RAW_STREAM_TAG) {
        const uint32_t position = MEM32(SPINWIN_STREAM_CURSOR);
        const uint32_t base = MEM32(SPINWIN_STREAM_BUFFER);

        if (base == 0U || base > UINT32_MAX - position ||
            !stack_range(base + position, 4U)) {
            return 0;
        }

        MEM32(destination) = MEM32(base + position);
        MEM32(SPINWIN_STREAM_CURSOR) = position + 4U;
        g_eax = position + 4U;
        g_ecx = base + position;
        return 1;
    }

    {
        const uint32_t args[4] = {
            destination, 4U, 1U, stream
        };
        (void)hle_call_guest(SPINWIN_READ_STREAM_BYTES, 4, args);
    }
    return 1;
}

void sub_00411670(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t object = 0U;
    uint32_t stream = 0U;
    uint32_t result = 0U;
    uint32_t string_buffer = 0U;
    uint32_t pixel_buffer = 0U;
    uint32_t width = 0U, height = 0U;
    uint32_t pixel_count = 0U;
    int32_t signed_pixel_count;
    int pixel_buffer_accessible;

    RECOMP_ENTER(UINT32_C(0x00411670));
    mach_enter();

    if (!stack_range(entry_esp, 12U)) {
        goto done;
    }

    object = MEM32(entry_esp + 4U);
    stream = MEM32(entry_esp + 8U);
    if (!stack_range(object, 0x34U)) {
        goto done;
    }

    g_esi = object;
    g_edi = stream;

    /* The first swapped dword is consumed but not retained by this structure. */
    {
        const uint32_t args[1] = { stream };
        (void)hle_call_guest(SPINWIN_READ_U32_SWAPPED, 1, args);
    }

    {
        const uint32_t args[1] = { stream };
        MEM32(object) = hle_call_guest(SPINWIN_READ_U32, 1, args);
        MEM32(object + 4U) = hle_call_guest(SPINWIN_READ_U32, 1, args);
        string_buffer = hle_call_guest(SPINWIN_READ_STRING, 1, args);
    }

    if (string_buffer != 0U) {
        const uint32_t cache_args[2] = { string_buffer, 0U };
        MEM32(object + 8U) =
            hle_call_guest(SPINWIN_CACHE_STRING, 2, cache_args);

        {
            const uint32_t free_args[1] = { string_buffer };
            (void)hle_call_guest(SPINWIN_FREE, 1, free_args);
        }
    }

    {
        const uint32_t args[1] = { stream };
        width = hle_call_guest(SPINWIN_READ_U32_SWAPPED, 1, args);
        height = hle_call_guest(SPINWIN_READ_U32_SWAPPED, 1, args);
        MEM32(object + 0x0CU) = width;
        MEM32(object + 0x10U) = height;
    }

    (void)read_resource_float(stream, object + 0x1CU);
    (void)read_resource_float(stream, object + 0x20U);
    (void)read_resource_float(stream, object + 0x24U);
    (void)read_resource_float(stream, object + 0x28U);

    {
        const uint32_t args[1] = { stream };
        MEM32(object + 0x2CU) = hle_call_guest(SPINWIN_READ_U32, 1, args);
        MEM32(object + 0x30U) = hle_call_guest(SPINWIN_READ_U32, 1, args);
    }

    /* Replace any previously decoded image and auxiliary buffers. */
    {
        const uint32_t old_pixels = MEM32(object + 0x14U);
        if (old_pixels != 0U) {
            const uint32_t args[1] = { old_pixels };
            (void)hle_call_guest(SPINWIN_FREE, 1, args);
        }
    }

    {
        const uint32_t old_auxiliary = MEM32(object + 0x18U);
        if (old_auxiliary != 0U) {
            const uint32_t args[1] = { old_auxiliary };
            (void)hle_call_guest(SPINWIN_FREE, 1, args);
            MEM32(object + 0x18U) = 0U;
        }
    }

    /* The PE uses signed 32-bit multiplication, then doubles the byte count. */
    pixel_count = width * height;
    signed_pixel_count = (int32_t)pixel_count;
    g_ecx = pixel_count;
    {
        const uint32_t allocation_size = pixel_count << 1U;
        const uint32_t args[1] = { allocation_size };
        pixel_buffer = hle_call_guest(SPINWIN_ALLOC, 1, args);
    }
    MEM32(object + 0x14U) = pixel_buffer;
    result = pixel_buffer;

    pixel_buffer_accessible =
        pixel_count != 0U && pixel_count <= UINT32_MAX / 2U &&
        stack_range(pixel_buffer, pixel_count * 2U);

    if (signed_pixel_count > 0) {
        for (uint32_t i = 0U; i < pixel_count; ++i) {
            const uint32_t args[1] = { stream };
            const uint16_t pixel =
                (uint16_t)hle_call_guest(SPINWIN_READ_PIXEL, 1, args);

            if (pixel_buffer_accessible) {
                MEM16(pixel_buffer + i * 2U) = pixel;
            }
        }

        /* The original reloads the product after the final pixel read. */
        result = pixel_count;
        g_edx = pixel_buffer;
        _flag_a = pixel_count;
        _flag_b = pixel_count;
        _cf = 0U;
        _flag_k = FK_CMP;
    } else {
        _flag_a = pixel_count;
        _flag_b = pixel_count;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

done:
    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


#define SPINWIN_VIEW_ORIGIN_X UINT32_C(0x008ED5B8)
#define SPINWIN_VIEW_ORIGIN_Y UINT32_C(0x00917F90)

/*
 * Apply the original x87 boundary test to one axis. The left-hand comparison
 * uses the signed, 32-bit result of SHL position,5; the correction path
 * multiplies the unshifted signed position by 32.0f in extended precision.
 */
static float clip_resource_coordinate(
    float coordinate, int32_t position, int32_t origin, int axis_unbounded)
{
    if (!axis_unbounded) {
        const uint32_t shifted_bits = (uint32_t)position << 5U;
        int32_t shifted_position;
        const double origin_plus_coordinate =
            (double)origin + (double)coordinate;

        memcpy(&shifted_position, &shifted_bits, sizeof shifted_position);

        /* TEST AH,41 after FCOMPP branches for less, equal, and unordered. */
        if (!((double)shifted_position > origin_plus_coordinate)) {
            coordinate = (float)(
                (double)position * 32.0 - origin_plus_coordinate);
        }
    }

    /* FCOMP 0 followed by TEST AH,1 maps negative and unordered to zero. */
    if (!(coordinate >= 0.0f)) {
        coordinate = 0.0f;
    }

    return coordinate;
}

/* sub_00411770: optionally clip an image/resource position to its viewport. */
void sub_00411770(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t object;
    uint32_t enabled;
    float x, y;

    RECOMP_ENTER(UINT32_C(0x00411770));
    mach_enter();

    if (!stack_range(entry_esp, 20U)) {
        goto done;
    }

    object = MEM32(entry_esp + 4U);
    x = 0.0f;
    y = 0.0f;
    memcpy(&x, hle_ptr(entry_esp + 8U), sizeof x);
    memcpy(&y, hle_ptr(entry_esp + 0x0CU), sizeof y);
    enabled = MEM32(entry_esp + 0x10U);
    g_ecx = object;

    if (!stack_range(object, 0x34U)) {
        goto done;
    }

    _flag_a = enabled;
    _flag_b = enabled;
    _cf = 0U;
    _flag_k = FK_TEST;

    if (enabled != 0U) {
        const int32_t x_position = (int32_t)MEM32(object + 0x0CU);
        const int32_t y_position = (int32_t)MEM32(object + 0x10U);
        const int32_t x_origin =
            (int32_t)MEM32(SPINWIN_VIEW_ORIGIN_X);
        const int32_t y_origin =
            (int32_t)MEM32(SPINWIN_VIEW_ORIGIN_Y);
        const int x_unbounded = MEM32(object + 0x2CU) != 0U;
        const int y_unbounded = MEM32(object + 0x30U) != 0U;

        x = clip_resource_coordinate(
            x, x_position, x_origin, x_unbounded);
        y = clip_resource_coordinate(
            y, y_position, y_origin, y_unbounded);

        /* Final flags come from TEST AH,1 after the y-coordinate FCOMP 0. */
        {
            uint32_t status_ah;
            if (isnan(y)) {
                status_ah = UINT32_C(0x45);
            } else if (y < 0.0f) {
                status_ah = UINT32_C(0x01);
            } else if (y == 0.0f) {
                status_ah = UINT32_C(0x40);
            } else {
                status_ah = 0U;
            }
            _flag_a = status_ah << 24U;
            _flag_b = UINT32_C(1) << 24U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);
        }
    }

    {
        uint32_t x_bits, y_bits;
        memcpy(&x_bits, &x, sizeof x_bits);
        memcpy(&y_bits, &y, sizeof y_bits);
        MEM32(object + 0x1CU) = x_bits;
        MEM32(object + 0x20U) = y_bits;
        g_eax = x_bits;
        g_edx = y_bits;
    }

done:
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


#define SPINWIN_SCREEN_WIDTH UINT32_C(0x008ECBA8)
#define SPINWIN_SCREEN_HEIGHT UINT32_C(0x008ECE84)
#define SPINWIN_DRAW_TILE_TYPE_2 UINT32_C(0x0040DFB0)
#define SPINWIN_DRAW_TILE_TYPE_1 UINT32_C(0x0040E0E0)

/* Return the low 32 bits of the original x87 FISTP QWORD conversion. */
static int32_t spinwin_float_to_i32(float value)
{
    long double truncated;
    int64_t integer;
    uint32_t low_bits;

    if (!isfinite(value)) {
        return 0;
    }

    truncated = truncl((long double)value);
    if (truncated < -9223372036854775808.0L ||
        truncated >= 9223372036854775808.0L) {
        /* FISTP's integer-indefinite QWORD has a zero low DWORD. */
        return 0;
    }

    integer = (int64_t)truncated;
    low_bits = (uint32_t)(uint64_t)integer;
    {
        int32_t result;
        memcpy(&result, &low_bits, sizeof result);
        return result;
    }
}

static int32_t spinwin_i32_from_bits(uint32_t bits)
{
    int32_t result;
    memcpy(&result, &bits, sizeof result);
    return result;
}

static int32_t spinwin_wrap_add_i32(int32_t a, int32_t b)
{
    return spinwin_i32_from_bits((uint32_t)a + (uint32_t)b);
}

static int32_t spinwin_wrap_sub_i32(int32_t a, int32_t b)
{
    return spinwin_i32_from_bits((uint32_t)a - (uint32_t)b);
}

/* Arithmetic floor division, matching CDQ/AND 31/ADD/SAR in the PE. */
static int32_t spinwin_floor_div32(int32_t value)
{
    const int64_t wide = value;
    if (wide >= 0) {
        return (int32_t)(wide / 32);
    }
    return (int32_t)(-(((-wide) + 31) / 32));
}

static int32_t spinwin_arithmetic_shift_right5(int32_t value)
{
    const int64_t wide = value;
    if (wide >= 0) {
        return (int32_t)(wide / 32);
    }
    return (int32_t)(-(((-wide) + 31) / 32));
}

/*
 * For each axis the executable:
 *   - truncates the float to an integer;
 *   - chooses the containing 32-pixel tile using signed floor division;
 *   - computes the first destination pixel after clipping negative origins;
 *   - computes the number of tile slots needed to cover the viewport.
 */
static void spinwin_prepare_tile_axis(
    float coordinate,
    int32_t viewport_extent,
    int32_t *first_tile,
    int32_t *destination_offset,
    int32_t *tile_count,
    float *clipped_offset_out)
{
    const int32_t truncated = spinwin_float_to_i32(coordinate);
    int32_t tile = spinwin_floor_div32(truncated);
    const uint32_t scaled_bits = (uint32_t)tile << 5U;
    const int32_t scaled = spinwin_i32_from_bits(scaled_bits);
    const long double local =
        (long double)coordinate - (long double)scaled;
    const long double leading =
        coordinate < 0.0f ? local - (long double)coordinate : 0.0L;
    const float clipped_offset = (float)(leading - local);
    const int32_t offset_integer =
        spinwin_float_to_i32(clipped_offset);
    const int32_t remaining =
        spinwin_wrap_sub_i32(viewport_extent, offset_integer);
    const uint32_t adjusted_bits =
        (uint32_t)remaining + (remaining < 0 ? 31U : 0U);
    const int32_t adjusted = spinwin_i32_from_bits(adjusted_bits);
    const int32_t quotient =
        spinwin_arithmetic_shift_right5(adjusted);

    if (coordinate < 0.0f) {
        tile = 0;
    }

    *first_tile = tile;
    *destination_offset = offset_integer;
    *tile_count = spinwin_wrap_add_i32(quotient, 1);
    *clipped_offset_out = clipped_offset;
}

/*
 * sub_00411850: render a resource as 32x32 tiles. The original uses two
 * DirectDraw wrappers according to descriptor mode (1 or 2); those wrappers
 * remain the existing guest functions and are invoked with their seven
 * original cdecl arguments.
 */
void sub_00411850(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t object = 0U;
    uint32_t tileset = 0U;
    uint32_t source_buffer = 0U;
    uint32_t descriptor_base = 0U;
    uint32_t remap_table = 0U;
    uint32_t source_start = 0U;
    int32_t image_width = 0;
    int32_t image_height = 0;
    int32_t tile_x = 0, tile_y = 0;
    int32_t destination_x = 0, destination_y = 0;
    int32_t tile_columns = 0, tile_rows = 0;
    float x = 0.0f, y = 0.0f;
    float clipped_x = 0.0f, clipped_y = 0.0f;
    int32_t screen_width, screen_height;

    RECOMP_ENTER(UINT32_C(0x00411850));
    mach_enter();

    if (!stack_range(entry_esp, 16U)) {
        goto done;
    }

    object = MEM32(entry_esp + 4U);
    if (!read_float_argument(entry_esp, 1U, &x) ||
        !read_float_argument(entry_esp, 2U, &y) ||
        !stack_range(object, 0x34U)) {
        goto done;
    }

    g_ecx = object;
    tileset = MEM32(object + 8U);
    image_width = (int32_t)MEM32(object + 0x0CU);
    image_height = (int32_t)MEM32(object + 0x10U);
    source_buffer = MEM32(object + 0x18U);
    if (source_buffer == 0U) {
        source_buffer = MEM32(object + 0x14U);
    }

    if (tileset == 0U || source_buffer == 0U ||
        !stack_range(tileset, 0x48U)) {
        goto done;
    }

    screen_width = (int32_t)MEM32(SPINWIN_SCREEN_WIDTH);
    screen_height = (int32_t)MEM32(SPINWIN_SCREEN_HEIGHT);

    spinwin_prepare_tile_axis(
        x, screen_width, &tile_x, &destination_x, &tile_columns,
        &clipped_x);
    spinwin_prepare_tile_axis(
        y, screen_height, &tile_y, &destination_y, &tile_rows,
        &clipped_y);
    if (!((long double)screen_width >= (long double)clipped_x) ||
        !((long double)screen_height >= (long double)clipped_y)) {
        goto done;
    }

    /* Clamp the tile spans against the resource's dimensions. */
    if (spinwin_wrap_add_i32(tile_x, tile_columns) > image_width) {
        tile_columns = spinwin_wrap_sub_i32(image_width, tile_x);
    }
    if (spinwin_wrap_add_i32(tile_y, tile_rows) > image_height) {
        tile_rows = spinwin_wrap_sub_i32(image_height, tile_y);
    }
    if (tile_columns <= 0 || tile_rows <= 0) {
        goto done;
    }

    descriptor_base = MEM32(tileset + 0x40U);
    remap_table = MEM32(tileset + 0x44U);
    if (descriptor_base == 0U) {
        goto done;
    }

    {
        const uint32_t initial_index =
            (uint32_t)tile_y * (uint32_t)image_width + (uint32_t)tile_x;
        source_start = source_buffer + (initial_index << 1U);
    }

    g_esi = tileset;
    g_ebp = (uint32_t)destination_y;
    g_edi = (uint32_t)destination_x;
    g_ebx = (uint32_t)tile_y;

    for (uint32_t row = 0U; row < (uint32_t)tile_rows; ++row) {
        for (uint32_t column = 0U;
             column < (uint32_t)tile_columns; ++column) {
            const uint32_t pixel_index =
                row * (uint32_t)image_width + column;
            const uint32_t pixel_address =
                source_start + (pixel_index << 1U);
            uint32_t tile_index;
            uint32_t descriptor;
            uint32_t mode;

            if (!stack_range(pixel_address, 2U)) {
                goto done;
            }

            tile_index = MEM16(pixel_address);
            if (tile_index == 0U ||
                tile_index >= MEM32(tileset + 0x38U)) {
                continue;
            }

            /* A non-null map translates the source tile ID to a descriptor ID. */
            if (remap_table != 0U) {
                const uint64_t mapped_address =
                    (uint64_t)remap_table + (uint64_t)tile_index * 2U;
                if (mapped_address > UINT32_MAX ||
                    !stack_range((uint32_t)mapped_address, 2U)) {
                    continue;
                }
                tile_index = MEM16((uint32_t)mapped_address);
            }

            {
                const uint64_t descriptor_address =
                    (uint64_t)descriptor_base +
                    (uint64_t)tile_index * UINT64_C(0x28);
                if (descriptor_address > UINT32_MAX ||
                    !stack_range((uint32_t)descriptor_address, 0x24U)) {
                    continue;
                }
                descriptor = (uint32_t)descriptor_address;
            }

            mode = MEM32(descriptor + 0x20U);
            if (mode == 1U || mode == 2U) {
                const uint32_t draw_args[7] = {
                    (uint32_t)(destination_x + (int32_t)(column * 32U)),
                    (uint32_t)(destination_y + (int32_t)(row * 32U)),
                    MEM32(tileset + 0x1CU),
                    MEM32(descriptor),
                    MEM32(descriptor + 4U),
                    32U,
                    32U
                };
                const uint32_t draw_function =
                    mode == 2U ? SPINWIN_DRAW_TILE_TYPE_2 :
                                 SPINWIN_DRAW_TILE_TYPE_1;
                g_eax = hle_call_guest(draw_function, 7, draw_args);
                RECOMP_FLAGS_IN();
            }
        }
    }

done:
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


#define SPINWIN_RESOURCE_SURFACE_SETUP UINT32_C(0x0040C910)
#define SPINWIN_REPEAT_VIEW_ORIGIN_X UINT32_C(0x008ED610)
#define SPINWIN_REPEAT_VIEW_ORIGIN_Y UINT32_C(0x008ED60C)

/*
 * sub_00411AB0: draw a resource once or repeat it along either axis.
 *
 * The descriptor uses the same tile-grid object consumed by
 * sub_00411850. Width and height are measured in 32-pixel tiles; +0x1C/+0x20
 * hold the floating-point image position and +0x2C/+0x30 enable horizontal
 * and vertical repetition.
 */
void sub_00411AB0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t object, tileset, surface_args[1];
    int32_t width_tiles, height_tiles, width_pixels, height_pixels;
    int32_t screen_width, screen_height;
    int32_t horizontal_copies = 1, vertical_copies = 1;
    float x, y, current_x, current_y;
    int repeat_x, repeat_y;

    RECOMP_ENTER(UINT32_C(0x00411AB0));
    mach_enter();

    if (!stack_range(entry_esp, 8U)) {
        goto done;
    }

    object = MEM32(entry_esp + 4U);
    if (!stack_range(object, 0x34U) ||
        MEM32(object + 0x14U) == 0U) {
        goto done;
    }

    tileset = MEM32(object + 8U);
    if (tileset == 0U || !stack_range(tileset, 0x48U)) {
        goto done;
    }

    /* Ensure the primary DirectDraw surface exists before drawing. */
    if (MEM32(tileset + 0x1CU) == 0U) {
        surface_args[0] = tileset;
        g_eax = hle_call_guest(
            SPINWIN_RESOURCE_SURFACE_SETUP, 1, surface_args);
        RECOMP_FLAGS_IN();
    }

    width_tiles = (int32_t)MEM32(object + 0x0CU);
    height_tiles = (int32_t)MEM32(object + 0x10U);
    if (width_tiles <= 0 || height_tiles <= 0 ||
        width_tiles > INT32_MAX / 32 ||
        height_tiles > INT32_MAX / 32) {
        goto done;
    }

    width_pixels = width_tiles * 32;
    height_pixels = height_tiles * 32;
    screen_width = (int32_t)MEM32(SPINWIN_SCREEN_WIDTH);
    screen_height = (int32_t)MEM32(SPINWIN_SCREEN_HEIGHT);
    repeat_x = MEM32(object + 0x2CU) != 0U;
    repeat_y = MEM32(object + 0x30U) != 0U;

    memcpy(&x, hle_ptr(object + 0x1CU), sizeof x);
    memcpy(&y, hle_ptr(object + 0x20U), sizeof y);

    /*
     * The original calls sub_004142EC, which temporarily selects x87
     * round-toward-zero before converting the quotient to an integer.
     */
    if (repeat_x && x >= 0.0f) {
        const int32_t quotient =
            spinwin_float_to_i32(x / (float)width_pixels);
        const uint32_t product_bits =
            (uint32_t)quotient * (uint32_t)width_pixels;
        const int32_t product = spinwin_i32_from_bits(product_bits);
        x -= (float)product;
    }
    if (repeat_y && y >= 0.0f) {
        const int32_t quotient =
            spinwin_float_to_i32(y / (float)height_pixels);
        const uint32_t product_bits =
            (uint32_t)quotient * (uint32_t)height_pixels;
        const int32_t product = spinwin_i32_from_bits(product_bits);
        y -= (float)product;
    }

    if (repeat_x) {
        horizontal_copies = screen_width / width_pixels + 2;
    }
    if (repeat_y) {
        vertical_copies = screen_height / height_pixels + 2;
    }
    if (horizontal_copies <= 0 || vertical_copies <= 0) {
        goto done;
    }

    current_y = y;
    for (int32_t row = 0; row < vertical_copies; ++row) {
        current_x = x;

        for (int32_t column = 0; column < horizontal_copies; ++column) {
            const uint32_t nested_esp = entry_esp - 16U;
            const float draw_x =
                current_x - (float)MEM32(SPINWIN_REPEAT_VIEW_ORIGIN_X);
            const float draw_y =
                current_y - (float)MEM32(SPINWIN_REPEAT_VIEW_ORIGIN_Y);
            uint32_t return_address = UINT32_C(0x00411BE5);

            /* Recreate the original cdecl call frame for sub_00411850. */
            if (entry_esp < 16U || !stack_range(nested_esp, 16U)) {
                goto done;
            }
            memcpy(hle_ptr(nested_esp), &return_address,
                   sizeof return_address);
            MEM32(nested_esp + 4U) = object;
            memcpy(hle_ptr(nested_esp + 8U), &draw_x, sizeof draw_x);
            memcpy(hle_ptr(nested_esp + 12U), &draw_y, sizeof draw_y);

            g_esp = nested_esp;
            sub_00411850();
            /* The caller removes the three arguments after the nested ret. */
            g_esp = entry_esp;

            current_x -= (float)width_pixels;
        }

        current_y -= (float)height_pixels;
    }

done:
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00411C20: create a named resource descriptor in table D.
 *
 * The first argument is the map key. Argument 2 is the callback and argument
 * 3 is the resource path; sub_0040CD50 returns with RET 4, shifting the later
 * stack reads. Arguments 5 through 7 are not consumed by this routine.
 */
void sub_00411C20(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t key, callback, resource_path;
    uint32_t descriptor_value, trailing_value;
    uint32_t map_entry = 0U, descriptor = 0U, duplicate_result = 0U;
    uint32_t map_args[1], alloc_args[1], duplicate_args[1];

    RECOMP_ENTER(UINT32_C(0x00411C20));
    mach_enter();

    /* Return address plus eight cdecl arguments. */
    if (!stack_range(entry_esp, 0x24U)) {
        goto done;
    }

    key = MEM32(entry_esp + 4U);
    callback = MEM32(entry_esp + 8U);
    resource_path = MEM32(entry_esp + 0x0CU);
    descriptor_value = MEM32(entry_esp + 0x10U);
    trailing_value = MEM32(entry_esp + 0x20U);

    /*
     * The map helper creates a fresh key when the supplied name is already
     * present (using the original game's numeric suffix convention).
     */
    map_args[0] = key;
    g_ecx = SPINWIN_TABLE_D;
    map_entry = hle_call_guest(
        SPINWIN_RESOURCE_MAP_GET_OR_CREATE, 1, map_args);
    RECOMP_FLAGS_IN();

    _flag_a = map_entry;
    _flag_b = map_entry;
    _cf = 0U;
    _flag_k = FK_TEST;
    if (map_entry == 0U || !stack_range(map_entry, 0x0CU)) {
        goto failed;
    }
    g_edi = map_entry;

    /* The returned map entry owns the new descriptor at offset +8. */
    alloc_args[0] = 0x24U;
    descriptor = hle_call_guest(SPINWIN_ALLOC_DESCRIPTOR, 1, alloc_args);
    RECOMP_FLAGS_IN();
    g_esi = descriptor;
    MEM32(map_entry + 8U) = descriptor;

    _flag_a = descriptor;
    _flag_b = descriptor;
    _cf = 0U;
    _flag_k = FK_TEST;
    if (descriptor == 0U || !stack_range(descriptor, 0x24U)) {
        goto failed;
    }

    MEM32(descriptor) = callback;

    duplicate_args[0] = resource_path;
    duplicate_result = hle_call_guest(
        SPINWIN_DUPLICATE_STRING, 1, duplicate_args);
    RECOMP_FLAGS_IN();
    MEM32(descriptor + 4U) = duplicate_result;

    MEM32(descriptor + 0x0CU) = descriptor_value;
    MEM32(descriptor + 0x10U) = callback;
    MEM32(descriptor + 0x14U) = resource_path;
    MEM32(descriptor + 0x18U) = descriptor_value;
    MEM32(descriptor + 0x1CU) = trailing_value;

    g_eax = descriptor;
    g_ecx = trailing_value;
    g_edx = resource_path;

    /* Match the ADD ESP,4 flag result after the temporary path argument. */
    _flag_a = entry_esp - 12U;
    _flag_b = 4U;
    _cf = (uint32_t)((_flag_a + _flag_b) < _flag_a);
    _flag_k = FK_ADD;
    goto done;

failed:
    g_eax = 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

done:
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00411C90: release every named resource registered in table D.
 *
 * Each map record owns a key string at +0 and a resource descriptor at +8.
 * The descriptor's duplicated resource path is at +4. The shared map
 * destructor then frees the record array and resets the table control block.
 */
void sub_00411C90(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const int32_t count = (int32_t)MEM32(SPINWIN_TABLE_D + 4U);
    const uint32_t records = MEM32(SPINWIN_TABLE_D + 0x14U);

    RECOMP_ENTER(UINT32_C(0x00411C90));
    mach_enter();

    if (count > 0) {
        const uint64_t bytes = (uint64_t)(uint32_t)count * 0x10U;

        if (bytes <= UINT32_MAX &&
            stack_range(records, (uint32_t)bytes)) {
            for (int32_t index = 0; index < count; ++index) {
                const uint32_t record =
                    records + (uint32_t)index * 0x10U;
                const uint32_t descriptor = MEM32(record + 8U);

                if (descriptor != 0U &&
                    stack_range(descriptor, 8U)) {
                    const uint32_t resource_path =
                        MEM32(descriptor + 4U);

                    if (resource_path != 0U) {
                        const uint32_t free_args[1] = {resource_path};
                        (void)hle_call_guest(SPINWIN_FREE, 1, free_args);
                        RECOMP_FLAGS_IN();
                        MEM32(descriptor + 4U) = 0U;
                    }
                }

                /* The original frees every map key, including null keys. */
                const uint32_t key = MEM32(record);
                const uint32_t free_args[1] = {key};
                (void)hle_call_guest(SPINWIN_FREE, 1, free_args);
                RECOMP_FLAGS_IN();
                MEM32(record) = 0U;
            }
        }
    }

    /* Frees the now-empty record slots and array, then resets table D. */
    (void)cleanup_table_object(SPINWIN_TABLE_D);
    RECOMP_FLAGS_IN();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
