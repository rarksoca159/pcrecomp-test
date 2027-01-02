/*
 * Readable replacements for consecutive Spin & Win helper routines:
 * 0x00411420..0x00411C90.
 */
#include "win32hle.h"
#include "spinwin_runtime_helpers.h"

#include <math.h>
#include <float.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>


#define SPINWIN_CONFIG_OPEN UINT32_C(0x0040FB60)
#define SPINWIN_RAISE_EXCEPTION_IAT UINT32_C(0x0041D0A0)
/* x87 status word: condition-code C3 is set in the PE's quiet baseline. */
static uint16_t spinwin_fpu_status_word = UINT16_C(0x4000);

static void spinwin_fpu_record_exceptions(uint16_t bits)
{
    spinwin_fpu_status_word |= bits;
    if ((bits & (uint16_t)~g_fpu_cw & UINT16_C(0x003F)) != 0U)
        spinwin_fpu_status_word |= UINT16_C(0x8080);
}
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
#define SPINWIN_STREAM_BUFFER_POINTERS UINT32_C(0x00918864)
#define SPINWIN_STREAM_INIT_COUNT UINT32_C(0x009189B0)
#define SPINWIN_STANDARD_STREAM_0 UINT32_C(0x00425220)
#define SPINWIN_STANDARD_STREAM_1 UINT32_C(0x00425240)
#define SPINWIN_RUNTIME_RECORD_TABLE UINT32_C(0x00424E90)
#define SPINWIN_RUNTIME_RECORD_COUNT UINT32_C(0x00424F10)
#define SPINWIN_RUNTIME_QUEUE_BASE UINT32_C(0x00424E98)
#define SPINWIN_RUNTIME_QUEUE_START UINT32_C(0x00424F08)
#define SPINWIN_RUNTIME_QUEUE_COUNT UINT32_C(0x00424F0C)
#define SPINWIN_RUNTIME_ERROR_CLASS UINT32_C(0x00424F14)
#define SPINWIN_RUNTIME_NOTIFICATION UINT32_C(0x0091886C)
#define SPINWIN_RUNTIME_NOTIFICATION_FALLBACK_IAT UINT32_C(0x0041D07C)
#define SPINWIN_COMMAND_LINE_INITIALIZED UINT32_C(0x00919D84)
#define SPINWIN_COMMAND_LINE_POINTER UINT32_C(0x00919D90)
#define SPINWIN_COMMAND_LINE_INIT_HELPER UINT32_C(0x0041AF94)
#define SPINWIN_COMMAND_LINE_DBCS_HELPER UINT32_C(0x0041AB8E)
#define SPINWIN_ENVIRONMENT_BLOCK UINT32_C(0x009187E4)
#define SPINWIN_ENVIRONMENT_POINTERS UINT32_C(0x00918828)
#define SPINWIN_ENVIRONMENT_READY UINT32_C(0x00919D80)
#define SPINWIN_ENVIRONMENT_STRING_LENGTH UINT32_C(0x00416680)
#define SPINWIN_ENVIRONMENT_ALLOC UINT32_C(0x00414FF2)
#define SPINWIN_ENVIRONMENT_ERROR UINT32_C(0x0041535A)
#define SPINWIN_ENVIRONMENT_COPY UINT32_C(0x00419FD0)
#define SPINWIN_PROCESS_MODULE_NAME_IAT UINT32_C(0x0041D0EC)
#define SPINWIN_PROCESS_MODULE_NAME_BUFFER UINT32_C(0x00918870)
#define SPINWIN_PROCESS_MODULE_NAME_POINTER UINT32_C(0x00918838)
#define SPINWIN_PROCESS_ARGV_POINTER UINT32_C(0x00918820)
#define SPINWIN_PROCESS_ARGC UINT32_C(0x0091881C)
#define SPINWIN_PROCESS_TOKENIZER UINT32_C(0x00419230)
#define SPINWIN_STREAM_CLOSE_HELPER UINT32_C(0x004163BA)
#define SPINWIN_STREAM_COMMIT_HELPER UINT32_C(0x004180EC)
#define SPINWIN_STREAM_SEEK_HELPER UINT32_C(0x00418052)
#define SPINWIN_STREAM_ERROR_GLOBAL UINT32_C(0x00918800)
#define SPINWIN_REMOVE_SELECTED UINT32_C(0x004115D0)
#define SPINWIN_RESOURCE_MAP_GET_OR_CREATE UINT32_C(0x0040CD50)
#define SPINWIN_DUPLICATE_STRING UINT32_C(0x004101F0)
#define SPINWIN_RESOURCE_SWEEP_ARRAY UINT32_C(0x00918C28)
#define SPINWIN_RESOURCE_SWEEP_COUNT UINT32_C(0x00919C40)
#define SPINWIN_RESOURCE_SWEEP_CLEANUP UINT32_C(0x00414755)
#define SPINWIN_RESOURCE_SWEEP_RELEASE UINT32_C(0x00415203)
#define SPINWIN_LC_MAP_STRING_A_IAT UINT32_C(0x0041D0B8)
#define SPINWIN_LC_MAP_STRING_W_IAT UINT32_C(0x0041D0BC)
#define SPINWIN_MULTI_BYTE_TO_WIDE_IAT UINT32_C(0x0041D04C)
#define SPINWIN_WIDE_TO_MULTI_BYTE_IAT UINT32_C(0x0041D0D0)
#define SPINWIN_LOCALE_CONVERSION_STATE UINT32_C(0x009189D0)
#define SPINWIN_LOCALE_CODEPAGE UINT32_C(0x009189EC)
#define SPINWIN_GET_CP_INFO_IAT UINT32_C(0x0041D03C)
#define SPINWIN_LOCALE_CASE_MAP UINT32_C(0x00918A20)
#define SPINWIN_LOCALE_CLASS_FLAGS UINT32_C(0x00918B21)
#define SPINWIN_LOCALE_CODEPAGE_GLOBAL UINT32_C(0x00918A0C)
#define SPINWIN_LOCALE_LCID_GLOBAL UINT32_C(0x00918C24)
#define SPINWIN_GET_STRING_TYPE_A_IAT UINT32_C(0x0041D070)
#define SPINWIN_GET_STRING_TYPE_W_IAT UINT32_C(0x0041D0B4)
#define SPINWIN_LOCALE_CHARACTER_TYPE_STATE UINT32_C(0x009189CC)
#define SPINWIN_LOCALE_CHARACTER_TYPE_LCID UINT32_C(0x009189DC)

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


#define SPINWIN_FONT_ARRAY UINT32_C(0x008ED5C8)
#define SPINWIN_FONT_COUNT UINT32_C(0x008EE664)
#define SPINWIN_FONT_CURRENT UINT32_C(0x008ED5CC)
#define SPINWIN_FONT_SELECTED UINT32_C(0x00917770)
#define SPINWIN_MAP_B UINT32_C(0x00917748)
#define SPINWIN_MAP_B_DEFAULT UINT32_C(0x00917754)
#define SPINWIN_MAP_D_RECORDS UINT32_C(0x008ED604)
#define SPINWIN_MAP_D_COUNT UINT32_C(0x008ED5F4)
#define SPINWIN_FONT_RECORD_SIZE UINT32_C(0x5C)
#define SPINWIN_FONT_GLYPH_SIZE UINT32_C(0x28)
#define SPINWIN_FONT_DRAW_GLYPH UINT32_C(0x0040E0E0)
#define SPINWIN_FONT_DRAW_GLYPH_BY_INDEX UINT32_C(0x004132E0)
#define SPINWIN_FONT_MAP_FIND UINT32_C(0x0040CEF0)
#define SPINWIN_FONT_MAP_SET_CURRENT UINT32_C(0x0040CFA0)
#define SPINWIN_FONT_MAP_GET_OR_CREATE UINT32_C(0x0040CD50)
#define SPINWIN_FONT_FORMAT_PATH UINT32_C(0x00414703)
#define SPINWIN_FONT_RESET_A UINT32_C(0x00413700)
#define SPINWIN_FONT_RESET_B UINT32_C(0x0040CBD0)
#define SPINWIN_FONT_RESET_C UINT32_C(0x0040A500)
#define SPINWIN_FONT_RESET_CURSOR UINT32_C(0x0040CC00)
#define SPINWIN_FONT_RESET_PREFIX UINT32_C(0x00412930)
#define SPINWIN_FONT_RESET_DISPLAY UINT32_C(0x00413E00)
#define SPINWIN_FONT_OPEN UINT32_C(0x0040FB60)
#define SPINWIN_FONT_CLOSE UINT32_C(0x0040FB80)

/* A nested direct HLE call has the same return-address/argument layout as CALL. */
static int spinwin_call_hle_frame(void (*entry)(void),
                                  uint32_t return_address,
                                  const uint32_t *args,
                                  uint32_t nargs)
{
    const uint32_t old_esp = g_esp;
    const uint64_t frame_size = ((uint64_t)nargs + 1U) * 4U;

    if (frame_size > old_esp) {
        return 0;
    }

    const uint32_t frame_esp = old_esp - (uint32_t)frame_size;
    if (!stack_range(frame_esp, (uint32_t)frame_size)) {
        return 0;
    }

    MEM32(frame_esp) = return_address;
    for (uint32_t i = 0U; i < nargs; ++i) {
        MEM32(frame_esp + 4U + i * 4U) = args[i];
    }

    g_esp = frame_esp;
    entry();
    /* CALL's caller removes its arguments after the callee's RET. */
    g_esp = old_esp;
    return 1;
}

static uint32_t spinwin_read_stream_swapped(uint32_t stream)
{
    const uint32_t args[1] = {stream};
    return hle_call_guest(SPINWIN_READ_U32_SWAPPED, 1, args);
}

static uint32_t spinwin_read_stream_u32(uint32_t stream)
{
    const uint32_t args[1] = {stream};
    return hle_call_guest(SPINWIN_READ_U32, 1, args);
}

static uint32_t spinwin_read_stream_string(uint32_t stream)
{
    const uint32_t args[1] = {stream};
    return hle_call_guest(SPINWIN_READ_STRING, 1, args);
}

static void spinwin_free_guest(uint32_t address)
{
    const uint32_t args[1] = {address};
    (void)hle_call_guest(SPINWIN_FREE, 1, args);
}

static uint32_t spinwin_font_glyph(uint32_t font, int32_t index)
{
    uint32_t count, glyphs;
    uint64_t bytes;

    if (index < 0 || !stack_range(font, 0x44U)) {
        return 0U;
    }

    count = MEM32(font + 0x38U);
    glyphs = MEM32(font + 0x40U);
    if ((uint32_t)index >= count) {
        return 0U;
    }

    bytes = (uint64_t)count * SPINWIN_FONT_GLYPH_SIZE;
    if (bytes == 0U || bytes > UINT32_MAX ||
        !stack_range(glyphs, (uint32_t)bytes)) {
        return 0U;
    }

    return glyphs + (uint32_t)index * SPINWIN_FONT_GLYPH_SIZE;
}

static uint32_t spinwin_measure_text_width(uint32_t text,
                                           uint32_t font,
                                           uint32_t base_character,
                                           uint32_t spacing)
{
    uint32_t width = 0U;

    if (!stack_range(text, 1U) || !stack_range(font, 0x44U)) {
        return 0U;
    }

    for (uint32_t offset = 0U; offset < 0x10000U; ++offset) {
        const uint32_t address = text + offset;
        if (!stack_range(address, 1U)) break;
        const int32_t character =
            (int32_t)(int8_t)MEM8(address);
        uint32_t glyph;

        if (MEM8(address) == 0U) {
            break;
        }

        glyph = spinwin_font_glyph(
            font, character + (int32_t)base_character - 0x20);
        if (glyph != 0U) {
            width += MEM32(glyph + 0x18U) + spacing;
        }

        if (offset == 0xFFFFU) {
            break;
        }
    }

    return width;
}

/* Reproduce the glyph loop used by sub_00412200. */
static void spinwin_draw_text_run(uint32_t text,
                                  float x,
                                  float y,
                                  uint32_t font,
                                  uint32_t base_character,
                                  uint32_t spacing)
{
    if (!stack_range(text, 1U) || !stack_range(font, 0x44U)) {
        return;
    }

    for (uint32_t offset = 0U; offset < 0x10000U; ++offset) {
        const uint32_t address = text + offset;
        if (!stack_range(address, 1U)) break;
        const uint8_t byte = MEM8(address);
        const int32_t character = (int32_t)(int8_t)byte;
        const int32_t glyph_index =
            character + (int32_t)base_character - 0x20;
        const uint32_t glyph = byte != 0U
            ? spinwin_font_glyph(font, glyph_index) : 0U;

        if (byte == 0U) {
            break;
        }

        if (glyph != 0U) {
            const int32_t x_integer = spinwin_float_to_i32(x);
            const int32_t y_integer = spinwin_float_to_i32(y);
            const uint32_t draw_args[7] = {
                MEM32(glyph + 0x10U) + (uint32_t)x_integer,
                MEM32(glyph + 0x14U) + (uint32_t)y_integer,
                MEM32(font + 0x1CU),
                MEM32(glyph),
                MEM32(glyph + 4U),
                MEM32(glyph + 8U),
                MEM32(glyph + 0x0CU)
            };

            (void)hle_call_guest(SPINWIN_FONT_DRAW_GLYPH, 7, draw_args);
            x += (float)MEM32(glyph + 0x18U) + (float)spacing;
        }

        if (offset == 0xFFFFU) {
            break;
        }
    }
}

/*
 * sub_00411D00: release the font-record array and both owned arrays in every
 * 0x5c-byte record. The selected-record globals are invalidated afterwards.
 */
void sub_00411D00(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const int32_t count = (int32_t)MEM32(SPINWIN_FONT_COUNT);
    const uint32_t records = MEM32(SPINWIN_FONT_ARRAY);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411D00));
    mach_enter();

    if (count > 0) {
        const uint64_t bytes =
            (uint64_t)(uint32_t)count * SPINWIN_FONT_RECORD_SIZE;

        if (bytes <= UINT32_MAX && stack_range(records, (uint32_t)bytes)) {
            for (int32_t i = 0; i < count; ++i) {
                const uint32_t record =
                    records + (uint32_t)i * SPINWIN_FONT_RECORD_SIZE;
                const uint32_t glyph_points = MEM32(record + 0x1CU);
                const uint32_t extra_data = MEM32(record + 0x30U);

                if (glyph_points != 0U) {
                    spinwin_free_guest(glyph_points);
                    RECOMP_FLAGS_IN();
                }
                if (extra_data != 0U) {
                    spinwin_free_guest(extra_data);
                    RECOMP_FLAGS_IN();
                }
            }
        }
    }

    /* The original skips the free wrapper entirely when the parent pointer is null. */
    if (records != 0U) {
        spinwin_free_guest(records);
        RECOMP_FLAGS_IN();
    }
    MEM32(SPINWIN_FONT_ARRAY) = 0U;
    MEM32(SPINWIN_FONT_COUNT) = 0U;
    MEM32(SPINWIN_FONT_SELECTED) = 0U;
    MEM32(SPINWIN_FONT_CURRENT) = 0U;

    g_ebp = saved_ebp;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00411D80: read a font-animation record array from a resource stream.
 * Records are 0x5c bytes: origin (two floats), type, resource descriptor,
 * optional point array, metadata, and flag-controlled scalar values.
 */
void sub_00411D80(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t stream, feature_flags, count, records, selected_index, selected_point;
    uint32_t result = 0U;
    uint32_t alloc_args[1];

    RECOMP_ENTER(UINT32_C(0x00411D80));
    mach_enter();

    if (!stack_range(entry_esp, 8U)) {
        goto done;
    }

    stream = MEM32(entry_esp + 4U);
    g_ebp = stream;

    /* Header word one is the optional-field schema; word two is record count. */
    feature_flags = spinwin_read_stream_swapped(stream);
    count = spinwin_read_stream_swapped(stream);
    MEM32(SPINWIN_FONT_COUNT) = count;
    MEM32(SPINWIN_FONT_SELECTED) = count;

    alloc_args[0] = count * SPINWIN_FONT_RECORD_SIZE;
    records = hle_call_guest(SPINWIN_ALLOC_DESCRIPTOR, 1, alloc_args);
    MEM32(SPINWIN_FONT_ARRAY) = records;
    RECOMP_FLAGS_IN();

    if ((int32_t)count > 0) {
        const uint64_t record_bytes =
            (uint64_t)count * SPINWIN_FONT_RECORD_SIZE;

        if (record_bytes <= UINT32_MAX &&
            stack_range(records, (uint32_t)record_bytes)) {
            for (uint32_t i = 0U; i < count; ++i) {
                const uint32_t record =
                    records + i * SPINWIN_FONT_RECORD_SIZE;
                uint32_t resource_name, map_entry, descriptor;
                uint32_t point_count, points, field_flags = 0U;
                uint32_t callback_scratch;

                (void)read_resource_float(stream, record);
                (void)read_resource_float(stream, record + 4U);
                MEM32(record + 0x0CU) = spinwin_read_stream_u32(stream);

                resource_name = spinwin_read_stream_string(stream);
                map_entry = 0U;
                descriptor = 0U;
                if (resource_name != 0U) {
                    const uint32_t map_args[1] = {resource_name};
                    g_ecx = SPINWIN_TABLE_D;
                    map_entry = hle_call_guest(
                        SPINWIN_FONT_MAP_FIND, 1, map_args);
                    RECOMP_FLAGS_IN();
                    if (map_entry != 0U &&
                        stack_range(map_entry, 0x0CU)) {
                        descriptor = MEM32(map_entry + 8U);
                    } else {
                        const uint32_t defaults =
                            MEM32(SPINWIN_MAP_D_RECORDS);
                        if (stack_range(defaults, 0x0CU)) {
                            descriptor = MEM32(defaults + 8U);
                        }
                    }
                }
                MEM32(record + 0x10U) = descriptor;
                spinwin_free_guest(resource_name);
                RECOMP_FLAGS_IN();

                if (descriptor != 0U &&
                    stack_range(descriptor, 0x0CU)) {
                    const uint32_t path = MEM32(descriptor + 4U);
                    const uint32_t cache_args[2] = {path, 0U};
                    const uint32_t cached =
                        hle_call_guest(SPINWIN_CACHE_STRING, 2, cache_args);
                    MEM32(descriptor + 8U) = cached;
                    RECOMP_FLAGS_IN();
                }

                point_count = spinwin_read_stream_swapped(stream);
                MEM32(record + 0x18U) = point_count;
                alloc_args[0] = point_count * 8U;
                points = hle_call_guest(SPINWIN_ALLOC_DESCRIPTOR, 1, alloc_args);
                MEM32(record + 0x1CU) = points;
                RECOMP_FLAGS_IN();

                if ((int32_t)point_count > 0) {
                    const uint64_t point_bytes = (uint64_t)point_count * 8U;
                    if (point_bytes <= UINT32_MAX &&
                        stack_range(points, (uint32_t)point_bytes)) {
                        for (uint32_t j = 0U; j < point_count; ++j) {
                            const uint32_t point = points + j * 8U;
                            (void)read_resource_float(stream, point);
                            (void)read_resource_float(stream, point + 4U);
                        }
                    } else {
                        for (uint32_t j = 0U; j < point_count; ++j) {
                            (void)spinwin_read_stream_swapped(stream);
                            (void)spinwin_read_stream_swapped(stream);
                        }
                    }
                }

                MEM32(record + 0x24U) = spinwin_read_stream_u32(stream);
                MEM32(record + 0x34U) = spinwin_read_stream_swapped(stream);
                MEM32(record + 0x38U) = spinwin_read_stream_swapped(stream);

                /* A descriptor callback can fill the temporary layout block. */
                if (descriptor != 0U && stack_range(descriptor, 4U)) {
                    const uint32_t callback = MEM32(descriptor);
                    if (callback != 0U && entry_esp >= 0x220U) {
                        callback_scratch = entry_esp - 0x200U;
                        if (stack_range(callback_scratch, 0x140U)) {
                            memset(hle_ptr(callback_scratch), 0, 0x140U);
                            MEM32(callback_scratch + 0x6CU) = record;
                            {
                                const uint32_t callback_args[1] = {
                                    callback_scratch
                                };
                                (void)hle_call_guest(
                                    callback, 1, callback_args);
                                RECOMP_FLAGS_IN();
                            }
                        }
                    }
                }

                if (feature_flags >= 1U) {
                    field_flags = spinwin_read_stream_swapped(stream);
                }

                if ((field_flags & 0x01U) != 0U)
                    MEM32(record + 0x3CU) = spinwin_read_stream_swapped(stream);
                if ((field_flags & 0x02U) != 0U)
                    MEM32(record + 0x40U) = spinwin_read_stream_swapped(stream);
                if ((field_flags & 0x04U) != 0U)
                    MEM32(record + 0x44U) = spinwin_read_stream_swapped(stream);
                if ((field_flags & 0x08U) != 0U)
                    MEM32(record + 0x48U) = spinwin_read_stream_swapped(stream);
                if ((field_flags & 0x10U) != 0U)
                    (void)read_resource_float(stream, record + 0x4CU);
                if ((field_flags & 0x20U) != 0U)
                    (void)read_resource_float(stream, record + 0x50U);
                if ((field_flags & 0x40U) != 0U)
                    (void)read_resource_float(stream, record + 0x54U);
                if ((field_flags & 0x80U) != 0U)
                    (void)read_resource_float(stream, record + 0x58U);
            }
        }
    }

    selected_index = spinwin_read_stream_swapped(stream);
    selected_point = spinwin_read_stream_swapped(stream);
    result = selected_point;

    if ((int32_t)selected_index >= 0) {
        if (selected_index >= count) {
            selected_index = 0U;
        }

        if (records != 0U &&
            stack_range(records + selected_index * SPINWIN_FONT_RECORD_SIZE,
                        SPINWIN_FONT_RECORD_SIZE)) {
            const uint32_t record =
                records + selected_index * SPINWIN_FONT_RECORD_SIZE;
            MEM32(SPINWIN_FONT_CURRENT) = record;

            if ((int32_t)selected_point >= 0) {
                const uint32_t points = MEM32(record + 0x1CU);
                if (points != 0U &&
                    stack_range(points + selected_point * 8U, 8U)) {
                    MEM32(record + 0x20U) = points + selected_point * 8U;
                }
            }

            {
                const uint32_t descriptor = MEM32(record + 0x10U);
                if (descriptor != 0U) {
                    const uint32_t args[1] = {descriptor};
                    g_ecx = SPINWIN_TABLE_D;
                    result = hle_call_guest(
                        SPINWIN_FONT_MAP_SET_CURRENT, 1, args);
                    RECOMP_FLAGS_IN();
                }
            }
        }
    }

done:
    g_eax = result;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_ebx = saved_ebx;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_00412160(void);

/*
 * sub_00412010: initialize graphics resources and load the MRDTLEVEL package.
 * Existing table-D descriptors are invalidated before the package is opened.
 * A valid package contains MRDT/LEVEL signatures, a named resource list, and
 * the font-record stream consumed by sub_00411D80.
 */
void sub_00412010(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t base_path, local_path, handle = 0U;
    uint32_t args[3], version_extra = 0U, resource_count = 0U;

    RECOMP_ENTER(UINT32_C(0x00412010));
    mach_enter();

    if (!stack_range(entry_esp, 8U)) {
        goto done;
    }
    base_path = MEM32(entry_esp + 4U);

    {
        const uint32_t reset_args[3] = {0U, 0U, 0U};
        (void)hle_call_guest(SPINWIN_FONT_RESET_A, 3, reset_args);
        RECOMP_FLAGS_IN();
    }
    (void)hle_call_guest(SPINWIN_FONT_RESET_B, 0, NULL);
    RECOMP_FLAGS_IN();
    (void)hle_call_guest(SPINWIN_FONT_RESET_C, 0, NULL);
    RECOMP_FLAGS_IN();

    /* Discard cached descriptor pointers in the existing table-D entries. */
    {
        const int32_t count = (int32_t)MEM32(SPINWIN_MAP_D_COUNT);
        const uint32_t records = MEM32(SPINWIN_MAP_D_RECORDS);
        if (count > 0) {
            const uint64_t bytes = (uint64_t)(uint32_t)count * 0x10U;
            if (bytes <= UINT32_MAX &&
                stack_range(records, (uint32_t)bytes)) {
                for (int32_t i = 0; i < count; ++i) {
                    const uint32_t entry = records + (uint32_t)i * 0x10U;
                    const uint32_t descriptor = MEM32(entry + 8U);
                    if (descriptor != 0U &&
                        stack_range(descriptor + 8U, 4U)) {
                        MEM32(descriptor + 8U) = 0U;
                    }
                }
            }
        }
    }

    local_path = entry_esp - 0x100U;
    if (!stack_range(local_path, 0x100U)) {
        goto reset_cursor;
    }

    args[0] = local_path;
    args[1] = UINT32_C(0x00424CA8);
    args[2] = base_path;
    (void)hle_call_guest(SPINWIN_FONT_FORMAT_PATH, 3, args);
    RECOMP_FLAGS_IN();

    args[0] = local_path;
    args[1] = UINT32_C(0x004236AC);
    args[2] = 0U;
    handle = hle_call_guest(SPINWIN_FONT_OPEN, 3, args);
    RECOMP_FLAGS_IN();
    if (handle == 0U) {
        goto reset_cursor;
    }

    {
        const uint32_t call_args[1] = {0U};
        (void)spinwin_call_hle_frame(
            sub_00412160, UINT32_C(0x00412098), call_args, 0U);
    }

    {
        const uint32_t first_magic = spinwin_read_stream_swapped(handle);
        const uint32_t second_magic = spinwin_read_stream_swapped(handle);

        if (first_magic == UINT32_C(0x5444524D) &&
            second_magic == UINT32_C(0x4C45564C)) {
            const uint32_t version = spinwin_read_stream_swapped(handle);
            if ((int32_t)version >= 1) {
                version_extra = spinwin_read_stream_swapped(handle);
            }

            resource_count = spinwin_read_stream_swapped(handle);
            for (uint32_t i = 0U;
                 i < resource_count && i < UINT32_C(0x10000);
                 ++i) {
                const uint32_t name = spinwin_read_stream_string(handle);
                uint32_t map_entry = 0U;

                if (name != 0U) {
                    const uint32_t map_args[1] = {name};
                    g_ecx = SPINWIN_MAP_B;
                    map_entry = hle_call_guest(
                        SPINWIN_FONT_MAP_GET_OR_CREATE, 1, map_args);
                    RECOMP_FLAGS_IN();
                }

                if (map_entry != 0U &&
                    stack_range(map_entry, 0x0CU)) {
                    const uint32_t alloc_args[1] = {0x34U};
                    const uint32_t object = hle_call_guest(
                        SPINWIN_ALLOC_DESCRIPTOR, 1, alloc_args);
                    MEM32(map_entry + 8U) = object;
                    RECOMP_FLAGS_IN();

                    if (object != 0U && entry_esp >= 12U) {
                        const uint32_t call_args[2] = {object, handle};
                        (void)spinwin_call_hle_frame(
                            sub_00411670, UINT32_C(0x0041211A),
                            call_args, 2U);
                    }
                }

                spinwin_free_guest(name);
                RECOMP_FLAGS_IN();
                MEM32(SPINWIN_MAP_B_DEFAULT) = version_extra;
            }

            if (entry_esp >= 8U) {
                const uint32_t call_args[1] = {handle};
                (void)spinwin_call_hle_frame(
                    sub_00411D80, UINT32_C(0x0041213D),
                    call_args, 1U);
            }
        }
    }

    {
        const uint32_t close_args[1] = {handle};
        (void)hle_call_guest(SPINWIN_FONT_CLOSE, 1, close_args);
        RECOMP_FLAGS_IN();
    }

reset_cursor:
    args[0] = UINT32_MAX;
    args[1] = UINT32_MAX;
    (void)hle_call_guest(SPINWIN_FONT_RESET_CURSOR, 2, args);
    RECOMP_FLAGS_IN();

done:
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412160: release the previous font/resource state. */
void sub_00412160(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00412160));
    mach_enter();
    (void)hle_call_guest(SPINWIN_FONT_RESET_PREFIX, 0, NULL);
    RECOMP_FLAGS_IN();
    (void)hle_call_guest(SPINWIN_FONT_RESET_DISPLAY, 0, NULL);
    RECOMP_FLAGS_IN();

    {
        const uint32_t args[1] = {0U};
        (void)spinwin_call_hle_frame(
            sub_00411D00, UINT32_C(0x0041216F), args, 0U);
        (void)spinwin_call_hle_frame(
            sub_00411640, UINT32_C(0x00412170), args, 0U);
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412180: store four integer font-layout parameters at +0x3c..+0x48. */
void sub_00412180(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t object;

    RECOMP_ENTER(UINT32_C(0x00412180));
    mach_enter();

    if (stack_range(entry_esp, 0x18U)) {
        object = MEM32(entry_esp + 4U);
        if (stack_range(object, 0x4CU)) {
            MEM32(object + 0x3CU) = MEM32(entry_esp + 8U);
            MEM32(object + 0x40U) = MEM32(entry_esp + 0x0CU);
            MEM32(object + 0x44U) = MEM32(entry_esp + 0x10U);
            MEM32(object + 0x48U) = MEM32(entry_esp + 0x14U);
            g_eax = object;
            g_ecx = MEM32(object + 0x44U);
            g_edx = MEM32(object + 0x48U);
        }
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004121B0: sum each valid glyph's advance plus the requested spacing. */
void sub_004121B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t text, font, base_character, spacing;

    RECOMP_ENTER(UINT32_C(0x004121B0));
    mach_enter();

    if (stack_range(entry_esp, 0x14U)) {
        text = MEM32(entry_esp + 4U);
        font = MEM32(entry_esp + 8U);
        base_character = MEM32(entry_esp + 0x0CU);
        spacing = MEM32(entry_esp + 0x10U);
        g_eax = spinwin_measure_text_width(
            text, font, base_character, spacing);
    } else {
        g_eax = 0U;
    }

    g_esi = saved_esi;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00412200: draw the string one glyph at a time. Argument 2 is the first
 * float coordinate, argument 3 is the second; the PE uses them in this order
 * when converting the glyph's paired offsets to integers.
 */
void sub_00412200(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t text, font, base_character, spacing;
    float first_coordinate, second_coordinate;

    RECOMP_ENTER(UINT32_C(0x00412200));
    mach_enter();

    if (stack_range(entry_esp, 0x1CU) &&
        read_float_argument(entry_esp, 1U, &first_coordinate) &&
        read_float_argument(entry_esp, 2U, &second_coordinate)) {
        text = MEM32(entry_esp + 4U);
        font = MEM32(entry_esp + 0x10U);
        base_character = MEM32(entry_esp + 0x14U);
        spacing = MEM32(entry_esp + 0x18U);
        spinwin_draw_text_run(text, first_coordinate, second_coordinate,
                              font, base_character, spacing);
    }

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004122A0: center a string using the same glyph-advance calculation. */
void sub_004122A0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t text, font, base_character, spacing;
    float center, second_coordinate;

    RECOMP_ENTER(UINT32_C(0x004122A0));
    mach_enter();

    if (stack_range(entry_esp, 0x1CU) &&
        read_float_argument(entry_esp, 1U, &center) &&
        read_float_argument(entry_esp, 2U, &second_coordinate)) {
        text = MEM32(entry_esp + 4U);
        font = MEM32(entry_esp + 0x10U);
        base_character = MEM32(entry_esp + 0x14U);
        spacing = MEM32(entry_esp + 0x18U);
        {
            const uint32_t width = spinwin_measure_text_width(
                text, font, base_character, spacing);
            center -= (float)((int32_t)width / 2);
        }
        spinwin_draw_text_run(text, center, second_coordinate,
                              font, base_character, spacing);
    }

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004122F0: wrap at spaces until each line fits the requested width.
 * Chosen break spaces are changed in place to '@', the line separator used
 * by sub_004123E0. The return value is the widest resulting line.
 */
void sub_004122F0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t text, maximum_width, font, base_character, spacing;
    uint32_t accumulated_width = 0U;
    uint32_t line_start_width = 0U;
    uint32_t widest_line = 0U;
    uint32_t width_before_break = 0U;
    uint32_t last_space = 0U;
    uint32_t line_count = 1U;

    RECOMP_ENTER(UINT32_C(0x004122F0));
    mach_enter();

    if (!stack_range(entry_esp, 0x18U)) {
        g_eax = 0U;
        goto done;
    }

    text = MEM32(entry_esp + 4U);
    maximum_width = MEM32(entry_esp + 8U);
    font = MEM32(entry_esp + 0x0CU);
    base_character = MEM32(entry_esp + 0x10U);
    spacing = MEM32(entry_esp + 0x14U);

    if (!stack_range(text, 1U) || !stack_range(font, 0x44U)) {
        g_eax = 0U;
        goto done;
    }

    for (uint32_t offset = 0U; offset < 0x10000U; ++offset) {
        const uint32_t character_address = text + offset;
        uint8_t byte;
        int32_t glyph_index;
        uint32_t glyph, advance;

        if (!stack_range(character_address, 1U)) {
            break;
        }
        byte = MEM8(character_address);
        if (byte == 0U) {
            break;
        }

        glyph_index = (int32_t)(int8_t)byte +
                      (int32_t)base_character - 0x20;
        glyph = spinwin_font_glyph(font, glyph_index);
        if (glyph == 0U) {
            continue;
        }

        advance = MEM32(glyph + 0x18U);
        accumulated_width += advance + spacing;

        if ((int32_t)accumulated_width < (int32_t)maximum_width) {
            if (byte == (uint8_t)' ') {
                /* Remember the most recent space as a possible line break. */
                last_space = character_address;
                line_start_width = accumulated_width;
                width_before_break = accumulated_width - spacing - advance;
            }
            continue;
        }

        /* A long word is allowed to overflow until a space is reached. */
        if (byte != (uint8_t)' ') {
            continue;
        }

        if (last_space != 0U) {
            MEM8(last_space) = (uint8_t)'@';
            if (width_before_break > widest_line) {
                widest_line = width_before_break;
            }
        }

        accumulated_width -= line_start_width;
        ++line_count;

        /* The current space becomes the next candidate break point. */
        last_space = character_address;
        line_start_width = accumulated_width;
        width_before_break = accumulated_width - spacing - advance;
    }

    if ((int32_t)accumulated_width >= (int32_t)maximum_width &&
        last_space != 0U) {
        MEM8(last_space) = (uint8_t)'@';
        if (width_before_break > widest_line) {
            widest_line = width_before_break;
        }
    }

    accumulated_width -= line_start_width;
    accumulated_width -= spacing;
    if ((int32_t)accumulated_width > (int32_t)widest_line) {
        widest_line = accumulated_width;
    }

    g_eax = widest_line;
    g_ecx = line_count;

done:
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004123E0: draw text containing '@' line separators. */
void sub_004123E0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t text, font, base_character, line_height, spacing;
    float initial_x, current_x, current_y;

    RECOMP_ENTER(UINT32_C(0x004123E0));
    mach_enter();

    if (!stack_range(entry_esp, 0x20U) ||
        !read_float_argument(entry_esp, 1U, &initial_x) ||
        !read_float_argument(entry_esp, 2U, &current_y)) {
        goto done;
    }

    text = MEM32(entry_esp + 4U);
    font = MEM32(entry_esp + 0x10U);
    base_character = MEM32(entry_esp + 0x14U);
    line_height = MEM32(entry_esp + 0x18U);
    spacing = MEM32(entry_esp + 0x1CU);
    current_x = initial_x;

    if (!stack_range(text, 1U) || !stack_range(font, 0x44U)) {
        goto done;
    }

    for (uint32_t offset = 0U; offset < 0x10000U; ++offset) {
        const uint32_t character_address = text + offset;
        if (!stack_range(character_address, 1U)) break;
        const uint8_t byte = MEM8(character_address);
        const int32_t character = (int32_t)(int8_t)byte;
        const int32_t glyph_index =
            character + (int32_t)base_character - 0x20;
        const uint32_t glyph = byte != 0U && byte != (uint8_t)'@'
            ? spinwin_font_glyph(font, glyph_index) : 0U;

        if (byte == 0U) {
            break;
        }
        if (byte == (uint8_t)'@') {
            current_x = initial_x;
            current_y += (float)line_height;
            continue;
        }

        if (glyph != 0U) {
            const int32_t y_integer = spinwin_float_to_i32(current_y);
            const int32_t x_integer = spinwin_float_to_i32(current_x);
            const uint32_t draw_args[4] = {
                MEM32(glyph + 0x10U) + (uint32_t)x_integer,
                MEM32(glyph + 0x14U) + (uint32_t)y_integer,
                font,
                (uint32_t)glyph_index
            };

            (void)hle_call_guest(
                SPINWIN_FONT_DRAW_GLYPH_BY_INDEX, 4, draw_args);
            current_x += (float)MEM32(glyph + 0x18U) + (float)spacing;
        }

        if (offset == 0xFFFFU) {
            break;
        }
    }

done:
    g_ecx = saved_ecx;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00412490: reset the five resource registries used by the following
 * resource-unregister routine. The original only clears their live counts;
 * it does not release the backing arrays or visit their entries.
 */
void sub_00412490(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00412490));
    mach_enter();

    MEM32(UINT32_C(0x008ED5C4)) = 0U;
    MEM32(UINT32_C(0x00917768)) = 0U;
    MEM32(UINT32_C(0x008ED5AC)) = 0U;
    MEM32(UINT32_C(0x008EEE98)) = 0U;
    MEM32(UINT32_C(0x008EEE88)) = 0U;

    /* xor eax,eax at 0x00412490 sets the return value and TEST flags. */
    g_eax = 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


#define SPINWIN_RESOURCE_POOL_BASE UINT32_C(0x008EF728)
#define SPINWIN_RESOURCE_POOL_STRIDE UINT32_C(0x140)
#define SPINWIN_RESOURCE_POOL_CAPACITY UINT32_C(512)
#define SPINWIN_RESOURCE_ACTIVE_HEAD UINT32_C(0x008EEE84)
#define SPINWIN_RESOURCE_ACTIVE_TAIL UINT32_C(0x00917764)
#define SPINWIN_RESOURCE_ACTIVE_CURSOR UINT32_C(0x008ED5E0)
#define SPINWIN_RESOURCE_ACTIVE_ID UINT32_C(0x00424CA4)
#define SPINWIN_RESOURCE_TABLE_B UINT32_C(0x00917748)
#define SPINWIN_RESOURCE_TABLE_B_COUNT UINT32_C(0x0091774C)
#define SPINWIN_RESOURCE_TABLE_B_RECORDS UINT32_C(0x0091775C)
#define SPINWIN_RESOURCE_MANAGER_CURRENT UINT32_C(0x008EDE58)
#define SPINWIN_RESOURCE_RECORDS UINT32_C(0x008ED5C8)
#define SPINWIN_RESOURCE_RECORD_COUNT UINT32_C(0x008EE664)
#define SPINWIN_RESOURCE_TIMER UINT32_C(0x00917774)

#define SPINWIN_RESOURCE_MAP_FIND UINT32_C(0x0040CEF0)
#define SPINWIN_RESOURCE_MAP_AT UINT32_C(0x0040CF40)
#define SPINWIN_RESOURCE_TEXTURE_CREATE UINT32_C(0x0040C910)
#define SPINWIN_RESOURCE_TIMER_READ UINT32_C(0x0040F3B0)
#define SPINWIN_RESOURCE_MANAGER_RESET UINT32_C(0x0040A900)
#define SPINWIN_RESOURCE_STATE_RESET UINT32_C(0x00413620)
#define SPINWIN_RESOURCE_CACHE_RESET UINT32_C(0x0040A600)

void sub_00412660(void);
void sub_004127B0(void);
void sub_00412855(void);
void sub_00412930(void);
void sub_00412940(void);
void sub_00412AC0(void);
void sub_00412B40(void);
void sub_00412C80(void);
void sub_00412D50(void);

static uint32_t spinwin_resource_pool_entry(int32_t index)
{
    uint64_t address;
    if (index < 0 || (uint32_t)index >= SPINWIN_RESOURCE_POOL_CAPACITY) {
        return 0U;
    }
    address = (uint64_t)SPINWIN_RESOURCE_POOL_BASE +
              (uint64_t)(uint32_t)index * SPINWIN_RESOURCE_POOL_STRIDE;
    if (address > UINT32_MAX ||
        !stack_range((uint32_t)address, SPINWIN_RESOURCE_POOL_STRIDE)) {
        return 0U;
    }
    return (uint32_t)address;
}

static int32_t spinwin_resource_pool_index(uint32_t record)
{
    if (record < SPINWIN_RESOURCE_POOL_BASE) return -1;
    const uint32_t offset = record - SPINWIN_RESOURCE_POOL_BASE;
    if ((offset % SPINWIN_RESOURCE_POOL_STRIDE) != 0U) return -1;
    const uint32_t index = offset / SPINWIN_RESOURCE_POOL_STRIDE;
    return index < SPINWIN_RESOURCE_POOL_CAPACITY ? (int32_t)index : -1;
}

static void spinwin_resource_unlink(uint32_t record)
{
    if (!stack_range(record, SPINWIN_RESOURCE_POOL_STRIDE)) return;

    const int32_t previous = (int32_t)MEM32(record + 0x138U);
    const int32_t next = (int32_t)MEM32(record + 0x13CU);
    const uint32_t previous_record = spinwin_resource_pool_entry(previous);
    const uint32_t next_record = spinwin_resource_pool_entry(next);

    if (previous_record != 0U) {
        MEM32(previous_record + 0x13CU) = (uint32_t)next;
    } else {
        MEM32(SPINWIN_RESOURCE_ACTIVE_HEAD) = (uint32_t)next;
    }

    if (next_record != 0U) {
        MEM32(next_record + 0x138U) = (uint32_t)previous;
    } else {
        MEM32(SPINWIN_RESOURCE_ACTIVE_TAIL) = (uint32_t)previous;
    }

    MEM32(record + 0x138U) = UINT32_MAX;
    MEM32(record + 0x13CU) = UINT32_MAX;
}

static void spinwin_resource_insert(uint32_t record)
{
    const int32_t new_index = spinwin_resource_pool_index(record);
    const int32_t active_id = (int32_t)MEM32(SPINWIN_RESOURCE_ACTIVE_ID);
    const uint32_t key = MEM32(record + 0x28U);
    const float time_value = *(const float *)hle_ptr(record + 0x78U);
    int32_t current;
    int32_t previous = -1;
    uint32_t visits = 0U;
    int before = 0;

    if (new_index < 0 || !stack_range(record, SPINWIN_RESOURCE_POOL_STRIDE)) {
        return;
    }

    current = (int32_t)MEM32(SPINWIN_RESOURCE_ACTIVE_HEAD);
    while (current >= 0 && visits++ < SPINWIN_RESOURCE_POOL_CAPACITY) {
        const uint32_t node = spinwin_resource_pool_entry(current);
        if (node == 0U) break;

        const uint32_t node_key = MEM32(node + 0x28U);
        if (active_id >= 0 && key == (uint32_t)active_id) {
            const float node_time = *(const float *)hle_ptr(node + 0x78U);
            before = key < node_key ||
                     (key == node_key && time_value < node_time);
        } else {
            before = key <= node_key;
        }

        if (before) break;
        previous = current;
        current = (int32_t)MEM32(node + 0x13CU);
    }

    MEM32(record + 0x138U) = (uint32_t)previous;
    MEM32(record + 0x13CU) = (uint32_t)current;

    if (previous >= 0) {
        const uint32_t previous_record = spinwin_resource_pool_entry(previous);
        if (previous_record != 0U) {
            MEM32(previous_record + 0x13CU) = (uint32_t)new_index;
        }
    } else {
        MEM32(SPINWIN_RESOURCE_ACTIVE_HEAD) = (uint32_t)new_index;
    }

    if (current >= 0) {
        const uint32_t next_record = spinwin_resource_pool_entry(current);
        if (next_record != 0U) {
            MEM32(next_record + 0x138U) = (uint32_t)new_index;
        }
    } else {
        MEM32(SPINWIN_RESOURCE_ACTIVE_TAIL) = (uint32_t)new_index;
    }
}

static uint32_t spinwin_invoke_hle(void (*routine)(void),
                                   const uint32_t *arguments,
                                   uint32_t argument_count)
{
    const uint32_t saved_esp = g_esp;
    const uint64_t frame_bytes = ((uint64_t)argument_count + 1U) * 4U;
    if (routine == NULL || frame_bytes > UINT32_MAX ||
        saved_esp < (uint32_t)frame_bytes) {
        return 0U;
    }

    const uint32_t frame = saved_esp - (uint32_t)frame_bytes;
    if (!stack_range(frame, (uint32_t)frame_bytes)) {
        return 0U;
    }

    MEM32(frame) = UINT32_C(0xFFFFFFFF);
    for (uint32_t i = 0U; i < argument_count; ++i) {
        MEM32(frame + 4U + i * 4U) =
            arguments != NULL ? arguments[i] : 0U;
    }

    g_esp = frame;
    routine();
    const uint32_t result = g_eax;
    g_esp = saved_esp;
    return result;
}

static void spinwin_resource_remove_from_registry(uint32_t object)
{
    static const uint32_t object_types[5] = {1U, 2U, 4U, 8U, 16U};
    static const uint32_t count_addresses[5] = {
        UINT32_C(0x008ED5C4), UINT32_C(0x00917768),
        UINT32_C(0x008ED5AC), UINT32_C(0x008EEE98),
        UINT32_C(0x008EEE88)
    };
    static const uint32_t list_addresses[5] = {
        UINT32_C(0x008EE680), UINT32_C(0x008EEEE0),
        UINT32_C(0x00917FD8), UINT32_C(0x00917784),
        UINT32_C(0x008EDE64)
    };

    if (!stack_range(object, 0xB4U)) return;
    const uint32_t type = MEM32(object + 0xA0U);

    for (uint32_t table = 0U; table < 5U; ++table) {
        if (type != object_types[table]) continue;

        const int32_t count = (int32_t)MEM32(count_addresses[table]);
        const uint32_t list = list_addresses[table];
        if (count > 0 &&
            stack_range(list, (uint32_t)count * 4U)) {
            for (int32_t i = 0; i < count; ++i) {
                if (MEM32(list + (uint32_t)i * 4U) == object) {
                    const uint32_t trailing =
                        (uint32_t)(count - i - 1);
                    if (trailing != 0U) {
                        memmove(hle_ptr(list + (uint32_t)i * 4U),
                                hle_ptr(list + ((uint32_t)i + 1U) * 4U),
                                (size_t)trailing * 4U);
                    }
                    MEM32(count_addresses[table]) = (uint32_t)(count - 1);
                    break;
                }
            }
        }
        break;
    }

    MEM32(object + 0xA0U) = 0U;
    MEM32(object + 0xA4U) = 0U;
    MEM32(object + 0xA8U) = 0U;
    MEM32(object + 0xACU) = 0U;
    MEM32(object + 0xB0U) = 0U;
}

/* sub_004124B0: remove an object from its type-specific registry. */
void sub_004124B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004124B0));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        spinwin_resource_remove_from_registry(MEM32(entry_esp + 4U));
    }
    g_eax = 0U;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412660: construct the expanded point path and cache its total length. */
void sub_00412660(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t object, point_count, points, expanded_count, destination;
    uint32_t cursor = 0U;
    float total_length = 0.0f;

    RECOMP_ENTER(UINT32_C(0x00412660));
    mach_enter();

    if (!stack_range(entry_esp, 8U)) goto done;
    object = MEM32(entry_esp + 4U);
    if (!stack_range(object, 0x34U)) goto done;

    const uint32_t old_buffer = MEM32(object + 0x30U);
    if (old_buffer != 0U) {
        const uint32_t free_args[1] = {old_buffer};
        (void)hle_call_guest(SPINWIN_FREE, 1, free_args);
        RECOMP_FLAGS_IN();
        MEM32(object + 0x30U) = 0U;
    }

    point_count = MEM32(object + 0x18U);
    if ((int32_t)point_count < 1) {
        MEM32(object + 0x2CU) = 0U;
        goto done;
    }

    points = MEM32(object + 0x1CU);
    const uint32_t alternate = MEM32(object + 0x24U);
    expanded_count = alternate != 0U
        ? point_count + 1U : point_count * 2U;
    MEM32(object + 0x28U) = expanded_count;

    const uint64_t source_bytes = (uint64_t)point_count * 8U;
    const uint64_t allocation_bytes =
        (uint64_t)expanded_count * 8U + 0x18U;
    if (source_bytes > UINT32_MAX || allocation_bytes > UINT32_MAX ||
        !stack_range(points, (uint32_t)source_bytes)) {
        MEM32(object + 0x2CU) = 0U;
        goto done;
    }

    const uint32_t alloc_args[1] = {(uint32_t)allocation_bytes};
    destination = hle_call_guest(SPINWIN_ALLOC, 1, alloc_args);
    RECOMP_FLAGS_IN();
    MEM32(object + 0x30U) = destination;
    if (!stack_range(destination, (uint32_t)allocation_bytes)) {
        MEM32(object + 0x2CU) = 0U;
        goto done;
    }

    /* First point: the last source point for a one-way path, otherwise point 0. */
    const uint32_t first = alternate != 0U
        ? points + (point_count - 1U) * 8U : points;
    MEM32(destination) = MEM32(first);
    MEM32(destination + 4U) = MEM32(first + 4U);
    cursor = destination + 8U;

    /* The owning record's origin is inserted before the source point sequence. */
    MEM32(cursor) = MEM32(object);
    MEM32(cursor + 4U) = MEM32(object + 4U);
    cursor += 8U;

    for (uint32_t i = 0U; i < point_count; ++i) {
        const uint32_t source = points + i * 8U;
        MEM32(cursor) = MEM32(source);
        MEM32(cursor + 4U) = MEM32(source + 4U);
        cursor += 8U;
    }

    /* Closed paths append the interior vertices in reverse order. */
    if (alternate == 0U && point_count > 1U) {
        for (uint32_t i = point_count - 1U; i > 0U; --i) {
            const uint32_t source = points + (i - 1U) * 8U;
            MEM32(cursor) = MEM32(source);
            MEM32(cursor + 4U) = MEM32(source + 4U);
            cursor += 8U;
        }
    }

    MEM32(cursor) = MEM32(object);
    MEM32(cursor + 4U) = MEM32(object + 4U);
    cursor += 8U;
    MEM32(cursor) = MEM32(points);
    MEM32(cursor + 4U) = MEM32(points + 4U);

    /* The original sums exactly expanded_count adjacent segments. */
    for (uint32_t i = 0U; i < expanded_count; ++i) {
        float x1, y1, x2, y2;
        const uint32_t a = destination + i * 8U;
        const uint32_t b = a + 8U;
        memcpy(&x1, hle_ptr(a), sizeof x1);
        memcpy(&y1, hle_ptr(a + 4U), sizeof y1);
        memcpy(&x2, hle_ptr(b), sizeof x2);
        memcpy(&y2, hle_ptr(b + 4U), sizeof y2);
        total_length += (float)spinwin_point_distance(x1, y1, x2, y2);
    }

    memcpy(hle_ptr(object + 0x2CU), &total_length, sizeof total_length);

done:
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static void spinwin_resource_manager_initialize_tail(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    (void)_cf;
    (void)_flag_a;
    (void)_flag_b;
    (void)_flag_k;
    const int32_t map_count =
        stack_range(SPINWIN_RESOURCE_TABLE_B, 0x18U)
            ? (int32_t)MEM32(SPINWIN_RESOURCE_TABLE_B_COUNT) : 0;

    for (int32_t i = 0; i < map_count && i < 4096; ++i) {
        const uint32_t index_arg[1] = {(uint32_t)i};
        g_ecx = SPINWIN_RESOURCE_TABLE_B;
        const uint32_t entry =
            hle_call_guest(SPINWIN_RESOURCE_MAP_AT, 1, index_arg);
        RECOMP_FLAGS_IN();
        if (!stack_range(entry, 0x0CU)) continue;

        const uint32_t descriptor = MEM32(entry + 8U);
        if (!stack_range(descriptor, 0x48U) ||
            MEM32(descriptor + 0x44U) != 0U) {
            continue;
        }

        const uint32_t count = MEM32(descriptor + 0x38U);
        const uint64_t bytes = (uint64_t)count * 2U;
        if (bytes == 0U || bytes > UINT32_MAX) continue;

        const uint32_t alloc_args[1] = {(uint32_t)bytes};
        const uint32_t indices =
            hle_call_guest(SPINWIN_ALLOC, 1, alloc_args);
        RECOMP_FLAGS_IN();
        MEM32(descriptor + 0x44U) = indices;
        if (!stack_range(indices, (uint32_t)bytes)) continue;

        for (uint32_t point = 0U; point < count; ++point) {
            MEM16(indices + point * 2U) = (uint16_t)point;
        }
    }

    const uint32_t timer = hle_call_guest(SPINWIN_RESOURCE_TIMER_READ, 0, NULL);
    RECOMP_FLAGS_IN();
    MEM32(SPINWIN_RESOURCE_TIMER) = timer;
    (void)hle_call_guest(SPINWIN_RESOURCE_STATE_RESET, 0, NULL);
    RECOMP_FLAGS_IN();
    (void)hle_call_guest(SPINWIN_RESOURCE_CACHE_RESET, 0, NULL);
    RECOMP_FLAGS_IN();

    const int32_t record_count =
        (int32_t)MEM32(SPINWIN_RESOURCE_RECORD_COUNT);
    const uint32_t records = MEM32(SPINWIN_RESOURCE_RECORDS);
    if (record_count <= 0) return;

    const uint64_t record_bytes = (uint64_t)(uint32_t)record_count * 0x5CU;
    if (record_bytes > UINT32_MAX ||
        !stack_range(records, (uint32_t)record_bytes)) {
        return;
    }

    for (int32_t i = 0; i < record_count; ++i) {
        const uint32_t record = records + (uint32_t)i * 0x5CU;
        const uint32_t call_args[1] = {record};
        (void)spinwin_invoke_hle(sub_00412660, call_args, 1U);

        const uint32_t resource = MEM32(record + 0x10U);
        MEM32(record + 8U) = 0U;
        MEM32(record + 0x14U) = 0U;

        if (resource != 0U && (int32_t)MEM32(record + 0x38U) < 0) {
            const uint32_t create_args[5] = {
                resource,
                MEM32(record),
                MEM32(record + 4U),
                MEM32(record + 0x0CU),
                record
            };
            (void)spinwin_invoke_hle(sub_00412B40, create_args, 5U);
        }
    }
}

/* sub_004127B0: initialize the resource-manager cache and active records. */
void sub_004127B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry = 0U, descriptor = 0U;

    RECOMP_ENTER(UINT32_C(0x004127B0));
    mach_enter();

    MEM32(SPINWIN_RESOURCE_ACTIVE_ID) = UINT32_MAX;
    g_ecx = SPINWIN_RESOURCE_TABLE_B;
    const uint32_t key_arg[1] = {UINT32_C(0x00424CB0)};
    entry = hle_call_guest(SPINWIN_RESOURCE_MAP_FIND, 1, key_arg);
    RECOMP_FLAGS_IN();

    if (stack_range(entry, 0x0CU)) {
        descriptor = MEM32(entry + 8U);
    } else {
        const int32_t count = (int32_t)MEM32(SPINWIN_RESOURCE_TABLE_B_COUNT);
        const uint32_t records = MEM32(SPINWIN_RESOURCE_TABLE_B_RECORDS);
        if (count > 0 &&
            stack_range(records, (uint32_t)count * 0x10U)) {
            descriptor = MEM32(records + (uint32_t)(count - 1) * 0x10U + 8U);
        }
    }

    MEM32(SPINWIN_RESOURCE_MANAGER_CURRENT) = descriptor;
    if (stack_range(descriptor, 0x1CU)) {
        const uint32_t old_pixels = MEM32(descriptor + 0x18U);
        if (old_pixels != 0U) {
            (void)hle_call_guest(SPINWIN_FREE, 1, &old_pixels);
            RECOMP_FLAGS_IN();
        }

        const uint64_t pixel_bytes =
            (uint64_t)MEM32(descriptor + 0x0CU) *
            (uint64_t)MEM32(descriptor + 0x10U) * 2U;
        if (pixel_bytes != 0U && pixel_bytes <= UINT32_MAX) {
            const uint32_t alloc_args[1] = {(uint32_t)pixel_bytes};
            const uint32_t pixels =
                hle_call_guest(SPINWIN_ALLOC, 1, alloc_args);
            RECOMP_FLAGS_IN();
            MEM32(descriptor + 0x18U) = pixels;
            const uint32_t source = MEM32(descriptor + 0x14U);
            if (stack_range(source, (uint32_t)pixel_bytes) &&
                stack_range(pixels, (uint32_t)pixel_bytes)) {
                memcpy(hle_ptr(pixels), hle_ptr(source),
                       (size_t)pixel_bytes);
            }
        } else {
            MEM32(descriptor + 0x18U) = 0U;
        }
    }

    spinwin_resource_manager_initialize_tail();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00412855 is an alternate entry into the tail of sub_004127B0. The
 * original control flow jumps here after the current-resource lookup. Keep
 * the entrypoint, but share the tail implementation rather than duplicate it.
 */
void sub_00412855(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00412855));
    mach_enter();
    spinwin_resource_manager_initialize_tail();
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412930: tail-jump to the shared resource-manager cleanup routine. */
void sub_00412930(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00412930));
    mach_enter();
    g_eax = hle_call_guest(SPINWIN_RESOURCE_MANAGER_RESET, 0, NULL);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412940: insert a pooled resource into the ordered active list. */
void sub_00412940(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00412940));
    mach_enter();
    if (stack_range(entry_esp, 8U)) {
        spinwin_resource_insert(MEM32(entry_esp + 4U));
    }
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412AC0: unlink a pooled resource and mark its links unused. */
void sub_00412AC0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00412AC0));
    mach_enter();
    if (stack_range(entry_esp, 8U)) {
        spinwin_resource_unlink(MEM32(entry_esp + 4U));
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412B40: allocate and initialize one pooled active-resource record. */
void sub_00412B40(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;
    int32_t index;

    RECOMP_ENTER(UINT32_C(0x00412B40));
    mach_enter();

    if (!stack_range(entry_esp, 0x18U)) goto done;
    const uint32_t source = MEM32(entry_esp + 4U);
    const uint32_t parent = MEM32(entry_esp + 0x14U);
    if (!stack_range(source, 0x1CU)) goto done;

    index = (int32_t)MEM32(SPINWIN_RESOURCE_ACTIVE_CURSOR);
    if (index < 0 || index >= (int32_t)SPINWIN_RESOURCE_POOL_CAPACITY - 1) {
        goto done;
    }

    for (; index < (int32_t)SPINWIN_RESOURCE_POOL_CAPACITY; ++index) {
        const uint32_t candidate = spinwin_resource_pool_entry(index);
        if (candidate == 0U) break;
        if (MEM32(candidate + 0x138U) == UINT32_MAX &&
            MEM32(candidate + 0x13CU) == UINT32_MAX) {
            break;
        }
    }
    MEM32(SPINWIN_RESOURCE_ACTIVE_CURSOR) = (uint32_t)index;
    if (index < 0 || index >= (int32_t)SPINWIN_RESOURCE_POOL_CAPACITY) {
        goto done;
    }

    const uint32_t cached = MEM32(source + 8U);
    if (cached == 0U) {
        const uint32_t cache_args[2] = {MEM32(source + 4U), 0U};
        const uint32_t new_cached =
            hle_call_guest(SPINWIN_CACHE_STRING, 2, cache_args);
        RECOMP_FLAGS_IN();
        MEM32(source + 8U) = new_cached;
    } else if (stack_range(cached, 0x20U) &&
               MEM32(cached + 0x1CU) == 0U) {
        (void)hle_call_guest(SPINWIN_RESOURCE_TEXTURE_CREATE, 1, &cached);
        RECOMP_FLAGS_IN();
    }

    const uint32_t record = spinwin_resource_pool_entry(index);
    if (record == 0U) goto done;
    const uint32_t old_previous = MEM32(record + 0x138U);
    const uint32_t old_next = MEM32(record + 0x13CU);
    memset(hle_ptr(record), 0, SPINWIN_RESOURCE_POOL_STRIDE);
    MEM32(record + 0x138U) = old_previous;
    MEM32(record + 0x13CU) = old_next;

    MEM32(record + 4U) = UINT32_MAX;
    MEM32(record + 8U) = MEM32(entry_esp + 0x10U);
    MEM32(record + 0x28U) = MEM32(source + 0x18U);
    MEM32(record + 0x3CU) = UINT32_MAX;
    MEM32(record + 0x40U) = UINT32_MAX;
    MEM32(record + 0x44U) = UINT32_MAX;
    MEM32(record + 0x48U) = UINT32_MAX;
    MEM32(record + 0x4CU) = MEM32(source);
    MEM32(record + 0x50U) = MEM32(source + 8U);
    MEM32(record + 0x54U) = 4U;
    MEM32(record + 0x6CU) = parent;
    MEM32(record + 0x74U) = MEM32(entry_esp + 8U);
    MEM32(record + 0x78U) = MEM32(entry_esp + 0x0CU);

    const float scalar = (float)(int32_t)MEM32(source + 0x0CU);
    memcpy(hle_ptr(record + 0x7CU), &scalar, sizeof scalar);
    MEM32(record + 0x80U) = MEM32(source + 0x10U);
    MEM32(record + 0x84U) = MEM32(source + 0x14U);

    if (parent != 0U && stack_range(parent, 0x18U)) {
        MEM32(parent + 0x14U) = record;
        MEM32(parent + 8U) = UINT32_MAX;
    }

    const uint32_t insert_args[1] = {record};
    (void)spinwin_invoke_hle(sub_00412940, insert_args, 1U);
    MEM32(SPINWIN_RESOURCE_ACTIVE_CURSOR) = (uint32_t)index + 1U;

    const uint32_t callback = MEM32(record + 0x4CU);
    if (callback != 0U) {
        const uint32_t callback_args[2] = {record, 0U};
        (void)hle_call_guest(callback, 2, callback_args);
        RECOMP_FLAGS_IN();
    }

    result = record;

done:
    g_eax = result;
    g_ecx = saved_ecx;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412C80: advance timers and retire completed active resources. */
void sub_00412C80(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int32_t index = (int32_t)MEM32(SPINWIN_RESOURCE_ACTIVE_HEAD);
    uint32_t visits = 0U;

    RECOMP_ENTER(UINT32_C(0x00412C80));
    mach_enter();

    while (index >= 0 && visits++ < SPINWIN_RESOURCE_POOL_CAPACITY) {
        const uint32_t record = spinwin_resource_pool_entry(index);
        if (record == 0U) break;
        const int32_t next = (int32_t)MEM32(record + 0x13CU);

        MEM32(record + 0x90U) = MEM32(record + 0x74U);
        MEM32(record + 0x94U) = MEM32(record + 0x78U);
        MEM32(record + 0x98U) = MEM32(record + 0x88U);
        MEM32(record + 0x9CU) = MEM32(record + 0x8CU);

        uint32_t countdown = MEM32(record + 0x18U);
        if (countdown != 0U) {
            MEM32(record + 0x18U) = countdown - 1U;
        } else {
            countdown = MEM32(record + 0x1CU);
            if (countdown != 0U) {
                MEM32(record + 0x1CU) = countdown - 1U;
            } else {
                countdown = MEM32(record + 0x24U);
                if (countdown > 1U) {
                    MEM32(record + 0x24U) = countdown - 1U;
                }
                const uint32_t callback = MEM32(record + 0x4CU);
                if (callback != 0U) {
                    const uint32_t callback_args[2] = {record, 1U};
                    (void)hle_call_guest(callback, 2, callback_args);
                    RECOMP_FLAGS_IN();
                }
            }
        }

        if (MEM32(record + 0x14U) != 0U) {
            const uint32_t remove_args[1] = {record};
            (void)spinwin_invoke_hle(sub_004124B0, remove_args, 1U);
            const uint32_t parent = MEM32(record + 0x6CU);
            if (parent != 0U && stack_range(parent, 0x18U)) {
                MEM32(parent + 0x14U) = 0U;
            }
            const uint32_t unlink_args[1] = {record};
            (void)spinwin_invoke_hle(sub_00412AC0, unlink_args, 1U);
            if (MEM32(SPINWIN_RESOURCE_ACTIVE_CURSOR) > (uint32_t)index) {
                MEM32(SPINWIN_RESOURCE_ACTIVE_CURSOR) = (uint32_t)index;
            }
            MEM32(record + 0x14U) = 0U;
        }

        index = next;
    }

    g_ebp = saved_ebp;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412D50: reorder adjacent active resources by their +0x78 timestamps. */
void sub_00412D50(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const int32_t active_id = (int32_t)MEM32(SPINWIN_RESOURCE_ACTIVE_ID);
    uint32_t outer_visits = 0U;

    RECOMP_ENTER(UINT32_C(0x00412D50));
    mach_enter();

    if (active_id < 0) goto done;

restart:
    {
        int32_t index = (int32_t)MEM32(SPINWIN_RESOURCE_ACTIVE_HEAD);
        while (index >= 0 && outer_visits++ < SPINWIN_RESOURCE_POOL_CAPACITY * 4U) {
            const uint32_t current = spinwin_resource_pool_entry(index);
            if (current == 0U) break;

            if (MEM32(current + 0x28U) != (uint32_t)active_id) {
                index = (int32_t)MEM32(current + 0x13CU);
                continue;
            }

            const int32_t next_index = (int32_t)MEM32(current + 0x13CU);
            if (next_index < 0) break;
            const uint32_t next = spinwin_resource_pool_entry(next_index);
            if (next == 0U ||
                MEM32(next + 0x28U) != (uint32_t)active_id) {
                break;
            }

            const int32_t previous_index = (int32_t)MEM32(next + 0x138U);
            const uint32_t previous = spinwin_resource_pool_entry(previous_index);
            if (previous == 0U) break;

            const float next_time = *(const float *)hle_ptr(next + 0x78U);
            const float previous_time = *(const float *)hle_ptr(previous + 0x78U);
            if (next_time < previous_time) {
                const uint32_t args[1] = {next};
                (void)spinwin_invoke_hle(sub_00412AC0, args, 1U);
                (void)spinwin_invoke_hle(sub_00412940, args, 1U);
                goto restart;
            }

            index = (int32_t)MEM32(next + 0x13CU);
        }
    }

done:
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


#define SPINWIN_DRAW_AFFINE UINT32_C(0x0040E780)
#define SPINWIN_DRAW_SPRITE UINT32_C(0x0040E210)
#define SPINWIN_DRAW_TILE_AFFINE UINT32_C(0x0040DFB0)
#define SPINWIN_DRAW_TILE_MASKED UINT32_C(0x0040E5E0)
#define SPINWIN_DRAW_TILE_SIMPLE UINT32_C(0x0040E0E0)
#define SPINWIN_RESOURCE_VIEWPORT_DISPATCH UINT32_C(0x00413700)
#define SPINWIN_RESOURCE_MAP_REMOVE UINT32_C(0x0040CF80)
#define SPINWIN_RESOURCE_PACKAGE_LOAD UINT32_C(0x00412010)
#define SPINWIN_RESOURCE_REBUILD UINT32_C(0x00413DE0)
#define SPINWIN_RESOURCE_MAP_TABLE_C UINT32_C(0x008EDE30)
#define SPINWIN_RESOURCE_MAP_NAME UINT32_C(0x008EEE8C)
#define SPINWIN_RESOURCE_VIEW_LEFT UINT32_C(0x008ECCC0)
#define SPINWIN_RESOURCE_VIEW_TOP UINT32_C(0x008ECF1C)
#define SPINWIN_RESOURCE_VIEW_RIGHT UINT32_C(0x008ECE78)
#define SPINWIN_RESOURCE_VIEW_BOTTOM UINT32_C(0x008ECF40)
#define SPINWIN_RESOURCE_VIEW_ORIGIN_X UINT32_C(0x008EDE60)
#define SPINWIN_RESOURCE_VIEW_ORIGIN_Y UINT32_C(0x008EDE54)
#define SPINWIN_RESOURCE_VIEW_MIN_X UINT32_C(0x008ED610)
#define SPINWIN_RESOURCE_VIEW_MIN_Y UINT32_C(0x008ED60C)
#define SPINWIN_RESOURCE_VIEW_WIDTH UINT32_C(0x008ED5B8)
#define SPINWIN_RESOURCE_VIEW_HEIGHT UINT32_C(0x00917F90)

void sub_00412490(void);
void sub_00412E00(void);
void sub_00412FC0(void);
void sub_00413120(void);
void sub_004132E0(void);
void sub_00413320(void);
void sub_00413370(void);
void sub_004135D0(void);
void sub_00413620(void);
void sub_00413670(void);
void sub_004136B0(void);

static uint32_t spinwin_resource_frame(uint32_t font, int32_t index)
{
    return spinwin_font_glyph(font, index);
}

static int spinwin_resource_read_draw_arguments(uint32_t entry_esp,
                                                float *x,
                                                float *y,
                                                uint32_t *font,
                                                int32_t *frame,
                                                float *scale_x,
                                                float *scale_y,
                                                uint32_t *mode,
                                                uint32_t *extra)
{
    uint32_t frame_bits;
    if (!stack_range(entry_esp, 36U) ||
        !read_float_argument(entry_esp, 0U, x) ||
        !read_float_argument(entry_esp, 1U, y)) {
        return 0;
    }

    *font = MEM32(entry_esp + 12U);
    frame_bits = MEM32(entry_esp + 16U);
    *frame = (int32_t)frame_bits;
    if (!read_float_argument(entry_esp, 4U, scale_x) ||
        !read_float_argument(entry_esp, 5U, scale_y)) {
        return 0;
    }

    *mode = MEM32(entry_esp + 28U);
    *extra = MEM32(entry_esp + 32U);
    return 1;
}

static void spinwin_resource_draw_animated(uint32_t entry_esp,
                                           uint32_t draw_target,
                                           int extended_geometry)
{
    float x, y, scale_x, scale_y;
    uint32_t font, mode, extra;
    int32_t frame_index;

    if (!spinwin_resource_read_draw_arguments(entry_esp, &x, &y, &font,
                                               &frame_index, &scale_x,
                                               &scale_y, &mode, &extra)) {
        g_eax = 0U;
        return;
    }

    const uint32_t glyph = spinwin_resource_frame(font, frame_index);
    if (glyph == 0U || !stack_range(font, 0x44U)) {
        g_eax = 0U;
        return;
    }

    const uint32_t texture = MEM32(font +
        ((extended_geometry && mode != 0U && MEM32(font + 0x34U) != 0U)
            ? 0x34U : 0x1CU));
    if (texture == 0U) {
        g_eax = 0U;
        return;
    }

    const int32_t width = (int32_t)MEM32(glyph + 0x18U);
    const int32_t height = (int32_t)MEM32(glyph + 0x1CU);
    const float width_delta = (float)(width - 1);
    const float height_delta = (float)(height - 1);
    int32_t draw_x, draw_y;

    if (extended_geometry) {
        const float frame_shift_x = width_delta * (1.0f - scale_x) + 0.5f;
        const float frame_shift_y = height_delta * scale_y + 0.5f;
        draw_x = spinwin_wrap_sub_i32(
            spinwin_wrap_add_i32(
                spinwin_wrap_sub_i32(spinwin_float_to_i32(x),
                                     spinwin_float_to_i32(frame_shift_x)),
                width),
            spinwin_wrap_add_i32(
                spinwin_wrap_add_i32((int32_t)MEM32(glyph + 0x10U),
                                     (int32_t)MEM32(glyph + 8U)),
                (int32_t)MEM32(SPINWIN_RESOURCE_VIEW_ORIGIN_X)));
        draw_y = spinwin_wrap_add_i32(
            spinwin_wrap_sub_i32(
                spinwin_wrap_sub_i32((int32_t)MEM32(glyph + 0x14U),
                                     spinwin_float_to_i32(frame_shift_y)),
                (int32_t)MEM32(SPINWIN_RESOURCE_VIEW_ORIGIN_Y)),
            spinwin_float_to_i32(y));
    } else {
        const float frame_shift_x = width_delta * scale_x + 0.5f;
        const float frame_shift_y = height_delta * scale_y + 0.5f;
        draw_x = spinwin_wrap_add_i32(
            spinwin_wrap_sub_i32(
                spinwin_wrap_sub_i32((int32_t)MEM32(glyph + 0x10U),
                                     spinwin_float_to_i32(frame_shift_x)),
                (int32_t)MEM32(SPINWIN_RESOURCE_VIEW_ORIGIN_X)),
            spinwin_float_to_i32(x));
        draw_y = spinwin_wrap_add_i32(
            spinwin_wrap_sub_i32(
                spinwin_wrap_sub_i32((int32_t)MEM32(glyph + 0x14U),
                                     spinwin_float_to_i32(frame_shift_y)),
                (int32_t)MEM32(SPINWIN_RESOURCE_VIEW_ORIGIN_Y)),
            spinwin_float_to_i32(y));
    }

    const uint32_t args[9] = {
        (uint32_t)draw_x, (uint32_t)draw_y, texture,
        MEM32(glyph), MEM32(glyph + 4U),
        MEM32(glyph + 8U), MEM32(glyph + 0x0CU),
        mode, extra
    };
    const int nargs = (draw_target == SPINWIN_DRAW_AFFINE ||
                       draw_target == SPINWIN_DRAW_TILE_MASKED) ? 9 : 8;
    g_eax = hle_call_guest(draw_target, nargs, args);
}

/* sub_00412E00: draw one interpolated resource frame with optional affine path. */
void sub_00412E00(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00412E00));
    mach_enter();
    if (stack_range(entry_esp, 36U)) {
        const uint32_t mode = MEM32(entry_esp + 28U);
        const uint32_t font = MEM32(entry_esp + 12U);
        const uint32_t texture_offset =
            mode != 0U && stack_range(font, 0x38U) &&
            MEM32(font + 0x34U) != 0U ? 0x34U : 0x1CU;
        const uint32_t target =
            MEM32(entry_esp + 32U) != 0U
                ? SPINWIN_DRAW_AFFINE : SPINWIN_DRAW_SPRITE;
        (void)texture_offset;
        spinwin_resource_draw_animated(entry_esp, target, 1);
        RECOMP_FLAGS_IN();
    } else {
        g_eax = 0U;
    }
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00412FC0: draw a frame using the legacy tile-affine path. */
void sub_00412FC0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00412FC0));
    mach_enter();
    if (stack_range(entry_esp, 32U)) {
        spinwin_resource_draw_animated(entry_esp, SPINWIN_DRAW_TILE_AFFINE,
                                       0);
        RECOMP_FLAGS_IN();
    } else {
        g_eax = 0U;
    }
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413120: draw a frame through the masked or ordinary tile renderer. */
void sub_00413120(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00413120));
    mach_enter();
    if (stack_range(entry_esp, 36U)) {
        const uint32_t font = MEM32(entry_esp + 12U);
        const uint32_t mode = MEM32(entry_esp + 28U);
        const uint32_t extra = MEM32(entry_esp + 32U);
        const uint32_t texture =
            stack_range(font, 0x38U)
                ? MEM32(font + ((mode != 0U && MEM32(font + 0x34U) != 0U)
                                ? 0x34U : 0x1CU))
                : 0U;
        const uint32_t target =
            texture != 0U && extra != 0U
                ? SPINWIN_DRAW_TILE_MASKED : SPINWIN_DRAW_TILE_SIMPLE;
        spinwin_resource_draw_animated(entry_esp, target, 1);
        RECOMP_FLAGS_IN();
    } else {
        g_eax = 0U;
    }
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static void spinwin_resource_draw_indexed(uint32_t entry_esp,
                                          int add_offsets)
{
    if (!stack_range(entry_esp, add_offsets ? 28U : 20U)) {
        g_eax = 0U;
        return;
    }

    const uint32_t font = MEM32(entry_esp + 12U);
    const int32_t frame_index = (int32_t)MEM32(entry_esp + 16U);
    const uint32_t glyph = spinwin_resource_frame(font, frame_index);
    if (glyph == 0U || !stack_range(font, 0x44U)) {
        g_eax = 0U;
        return;
    }

    int32_t x = (int32_t)MEM32(entry_esp + 4U);
    int32_t y = (int32_t)MEM32(entry_esp + 8U);
    if (add_offsets) {
        x = spinwin_wrap_add_i32(x, (int32_t)MEM32(entry_esp + 20U));
        y = spinwin_wrap_add_i32(y, (int32_t)MEM32(entry_esp + 24U));
    }

    const uint32_t texture = MEM32(font + 0x1CU);
    if (texture == 0U) {
        g_eax = 0U;
        return;
    }

    const uint32_t args[7] = {
        (uint32_t)x, (uint32_t)y, texture,
        MEM32(glyph), MEM32(glyph + 4U),
        MEM32(glyph + 8U), MEM32(glyph + 0x0CU)
    };
    g_eax = hle_call_guest(SPINWIN_DRAW_TILE_SIMPLE, 7, args);
}

/* sub_004132E0: draw an indexed frame at an explicit origin. */
void sub_004132E0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x004132E0));
    mach_enter();
    spinwin_resource_draw_indexed(entry_esp, 0);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413320: draw an indexed frame with caller-provided x/y offsets. */
void sub_00413320(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413320));
    mach_enter();
    spinwin_resource_draw_indexed(entry_esp, 1);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413370: update the active-resource viewport and draw visible records. */
void sub_00413370(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t saved_left = MEM32(SPINWIN_RESOURCE_VIEW_LEFT);
    const uint32_t saved_top = MEM32(SPINWIN_RESOURCE_VIEW_TOP);
    const uint32_t saved_right = MEM32(SPINWIN_RESOURCE_VIEW_RIGHT);
    const uint32_t saved_bottom = MEM32(SPINWIN_RESOURCE_VIEW_BOTTOM);
    int32_t index = (int32_t)MEM32(SPINWIN_RESOURCE_ACTIVE_HEAD);
    uint32_t visits = 0U;

    RECOMP_ENTER(UINT32_C(0x00413370));
    mach_enter();

    while (index >= 0 && visits++ < SPINWIN_RESOURCE_POOL_CAPACITY) {
        const uint32_t record = spinwin_resource_pool_entry(index);
        if (record == 0U) break;
        const int32_t next = (int32_t)MEM32(record + 0x13CU);

        if (MEM32(record) != 0U) {
            MEM32(SPINWIN_RESOURCE_VIEW_ORIGIN_X) = 0U;
            MEM32(SPINWIN_RESOURCE_VIEW_ORIGIN_Y) = 0U;

            const uint32_t x0 = MEM32(record + 0x3CU);
            const uint32_t y0 = MEM32(record + 0x40U);
            const uint32_t x1 = MEM32(record + 0x44U);
            const uint32_t y1 = MEM32(record + 0x48U);
            if ((int32_t)x0 >= 0) {
                MEM32(SPINWIN_RESOURCE_VIEW_LEFT) = x0;
            }
            if ((int32_t)y0 >= 0) {
                MEM32(SPINWIN_RESOURCE_VIEW_TOP) = y0;
            }
            if ((int32_t)x1 >= 0) {
                MEM32(SPINWIN_RESOURCE_VIEW_RIGHT) = x1;
            }
            if ((int32_t)y1 >= 0) {
                MEM32(SPINWIN_RESOURCE_VIEW_BOTTOM) = y1;
            }

            const uint32_t font = MEM32(record + 0x50U);
            if (font != 0U && MEM32(record + 4U) != 0U &&
                (int32_t)MEM32(record + 0x18U) <= 0) {
                float x, y, scale_x, scale_y;
                memcpy(&x, hle_ptr(record + 0x74U), sizeof x);
                memcpy(&y, hle_ptr(record + 0x78U), sizeof y);
                memcpy(&scale_x, hle_ptr(record + 0x80U), sizeof scale_x);
                memcpy(&scale_y, hle_ptr(record + 0x84U), sizeof scale_y);
                const float frame_value =
                    *(const float *)hle_ptr(record + 0x7CU);
                const uint32_t args[8] = {
                    0U, 0U, font, (uint32_t)spinwin_float_to_i32(frame_value),
                    0U, 0U, MEM32(record + 8U), MEM32(record + 0x20U)
                };
                uint32_t draw_args[8];
                memcpy(draw_args, args, sizeof args);
                memcpy(&draw_args[0], &x, sizeof x);
                memcpy(&draw_args[1], &y, sizeof y);
                memcpy(&draw_args[4], &scale_x, sizeof scale_x);
                memcpy(&draw_args[5], &scale_y, sizeof scale_y);

                const uint32_t saved_esp = g_esp;
                if (MEM32(record + 0x24U) > 0U) {
                    (void)spinwin_invoke_hle(sub_00412E00, draw_args, 8U);
                } else {
                    (void)spinwin_invoke_hle(sub_00413120, draw_args, 8U);
                }
                g_esp = saved_esp;
            }

            const uint32_t callback = MEM32(record + 0x4CU);
            if (callback != 0U) {
                const uint32_t callback_args[2] = {record, 2U};
                (void)hle_call_guest(callback, 2, callback_args);
                RECOMP_FLAGS_IN();
            }

            MEM32(SPINWIN_RESOURCE_VIEW_LEFT) = saved_left;
            MEM32(SPINWIN_RESOURCE_VIEW_TOP) = saved_top;
            MEM32(SPINWIN_RESOURCE_VIEW_RIGHT) = saved_right;
            MEM32(SPINWIN_RESOURCE_VIEW_BOTTOM) = saved_bottom;
        }

        index = next;
    }

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004135D0: reset resource registrations and all 512 active-pool slots. */
void sub_004135D0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004135D0));
    mach_enter();

    (void)spinwin_invoke_hle(sub_00412490, NULL, 0U);
    for (uint32_t i = 0U; i < SPINWIN_RESOURCE_POOL_CAPACITY; ++i) {
        const uint32_t record = spinwin_resource_pool_entry((int32_t)i);
        if (record == 0U) break;
        memset(hle_ptr(record), 0, SPINWIN_RESOURCE_POOL_STRIDE);
        MEM32(record + 0x138U) = UINT32_MAX;
        MEM32(record + 0x13CU) = UINT32_MAX;
    }

    MEM32(SPINWIN_RESOURCE_ACTIVE_HEAD) = UINT32_MAX;
    MEM32(SPINWIN_RESOURCE_ACTIVE_TAIL) = UINT32_MAX;
    MEM32(SPINWIN_RESOURCE_ACTIVE_CURSOR) = 0U;

    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413620: initialize the viewport dimensions and delegate clipping setup. */
void sub_00413620(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t args[3];
    float first = (float)(int32_t)MEM32(UINT32_C(0x00917778));
    float second = (float)(int32_t)MEM32(UINT32_C(0x0091777C));

    RECOMP_ENTER(UINT32_C(0x00413620));
    mach_enter();

    MEM32(SPINWIN_RESOURCE_VIEW_MIN_X) = 0U;
    MEM32(SPINWIN_RESOURCE_VIEW_MIN_Y) = 0U;
    MEM32(SPINWIN_RESOURCE_VIEW_WIDTH) = MEM32(UINT32_C(0x008ECBA8));
    MEM32(SPINWIN_RESOURCE_VIEW_HEIGHT) = MEM32(UINT32_C(0x008ECE84));
    memcpy(&args[0], &first, sizeof first);
    memcpy(&args[1], &second, sizeof second);
    args[2] = UINT32_MAX;
    g_eax = hle_call_guest(SPINWIN_RESOURCE_VIEWPORT_DISPATCH, 3, args);
    RECOMP_FLAGS_IN();

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413670: reload the selected resource package if a map entry is pending. */
void sub_00413670(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00413670));
    mach_enter();

    const uint32_t map_entry = MEM32(SPINWIN_RESOURCE_MAP_NAME);
    if (map_entry != 0U && stack_range(map_entry, 4U)) {
        const uint32_t remove_args[1] = {map_entry};
        g_ecx = SPINWIN_RESOURCE_MAP_TABLE_C;
        (void)hle_call_guest(SPINWIN_RESOURCE_MAP_REMOVE, 1, remove_args);
        RECOMP_FLAGS_IN();

        const uint32_t name = MEM32(map_entry);
        (void)hle_call_guest(SPINWIN_RESOURCE_PACKAGE_LOAD, 1, &name);
        RECOMP_FLAGS_IN();
        (void)hle_call_guest(SPINWIN_RESOURCE_REBUILD, 0, NULL);
        RECOMP_FLAGS_IN();
        MEM32(SPINWIN_RESOURCE_MAP_NAME) = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004136B0: find or create the named resource-map entry. */
void sub_004136B0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x004136B0));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t name = MEM32(entry_esp + 4U);
        g_ecx = SPINWIN_RESOURCE_MAP_TABLE_C;
        result = hle_call_guest(SPINWIN_RESOURCE_MAP_FIND, 1, &name);
        RECOMP_FLAGS_IN();
        MEM32(SPINWIN_RESOURCE_MAP_NAME) = result;
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* The next resource-manager lifecycle and viewport routines. */
void sub_004136D0(void);
void sub_00413700(void);
void sub_00413810(void);
void sub_00413830(void);
void sub_004138A0(void);
void sub_00413DE0(void);
void sub_00413E00(void);
void sub_00413E30(void);
void sub_00413E80(void);
void sub_00413E90(void);
void sub_00413EA0(void);
void sub_00413EB0(void);
void sub_00413EC0(void);
void sub_00413ED0(void);
void sub_00413EE0(void);

static uint32_t spinwin_resource_call0(uint32_t target)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t result = hle_call_guest(target, 0, NULL);
    RECOMP_FLAGS_IN();
    (void)_cf; (void)_flag_a; (void)_flag_b; (void)_flag_k;
    return result;
}

static uint32_t spinwin_resource_call1(uint32_t target, uint32_t argument)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t result = hle_call_guest(target, 1, &argument);
    RECOMP_FLAGS_IN();
    (void)_cf; (void)_flag_a; (void)_flag_b; (void)_flag_k;
    return result;
}

static uint32_t spinwin_resource_float_bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

/* sub_004136D0: reset the resource-load status vector. */
void sub_004136D0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004136D0));
    mach_enter();

    if (MEM32(UINT32_C(0x00424C94)) == 0U) {
        (void)spinwin_resource_call0(UINT32_C(0x0040A900));
        (void)spinwin_resource_call0(UINT32_C(0x0040A600));
    }

    if (stack_range(UINT32_C(0x008ED62C), 0x800U)) {
        memset(hle_ptr(UINT32_C(0x008ED62C)), 0, 0x800U);
    }
    g_eax = 0U;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00413700: apply a viewport position.  The third argument enables the
 * manager-boundary adjustment; positions are clamped before integer conversion.
 */
void sub_00413700(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    float x = 0.0f, y = 0.0f;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int32_t x_integer, y_integer;

    RECOMP_ENTER(UINT32_C(0x00413700));
    mach_enter();

    if (!stack_range(entry_esp, 16U) ||
        !read_float_argument(entry_esp, 0U, &x) ||
        !read_float_argument(entry_esp, 1U, &y)) {
        g_eax = 0U;
        goto done;
    }

    if (MEM32(entry_esp + 12U) != 0U) {
        const uint32_t manager = MEM32(UINT32_C(0x008EDE58));
        if (stack_range(manager, 0x34U)) {
            if (MEM32(manager + 0x2CU) == 0U) {
                const int32_t extent = spinwin_i32_from_bits(
                    MEM32(manager + 0x0CU) << 5U);
                const int32_t viewport = (int32_t)MEM32(UINT32_C(0x008ED5B8));
                if (!((float)extent > (float)viewport + x)) {
                    x = (float)spinwin_wrap_sub_i32(extent, viewport);
                }
            }

            if (MEM32(manager + 0x30U) == 0U) {
                const int32_t extent = spinwin_i32_from_bits(
                    MEM32(manager + 0x10U) << 5U);
                const int32_t viewport = (int32_t)MEM32(UINT32_C(0x00917F90));
                if (!((float)extent > (float)viewport + y)) {
                    y = (float)spinwin_wrap_sub_i32(extent, viewport);
                }
            }
        }
    }

    /* FCOM against the executable's 0.0f constant clamps negatives and NaNs. */
    if (!(x >= 0.0f)) x = 0.0f;
    if (!(y >= 0.0f)) y = 0.0f;

    x_integer = spinwin_float_to_i32(x);
    y_integer = spinwin_float_to_i32(y);

    if (stack_range(UINT32_C(0x008ED61C), 8U)) {
        memcpy(hle_ptr(UINT32_C(0x008ED61C)), &x, sizeof x);
        memcpy(hle_ptr(UINT32_C(0x008ED620)), &y, sizeof y);
    }
    MEM32(UINT32_C(0x00917778)) = (uint32_t)x_integer;
    MEM32(UINT32_C(0x0091777C)) = (uint32_t)y_integer;
    MEM32(UINT32_C(0x008EDE60)) = (uint32_t)spinwin_wrap_sub_i32(
        x_integer, (int32_t)MEM32(UINT32_C(0x008ED610)));
    MEM32(UINT32_C(0x008EDE54)) = (uint32_t)spinwin_wrap_sub_i32(
        y_integer, (int32_t)MEM32(UINT32_C(0x008ED60C)));
    g_eax = (uint32_t)y_integer;

done:
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413810: reset resource state, then rebuild the manager's active cache. */
void sub_00413810(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00413810));
    mach_enter();

    MEM32(UINT32_C(0x008ED618)) = 0U;
    (void)spinwin_invoke_hle(sub_004135D0, NULL, 0U);
    RECOMP_FLAGS_IN();
    (void)spinwin_invoke_hle(sub_004127B0, NULL, 0U);
    RECOMP_FLAGS_IN();

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413830: adapt the number of simulation ticks to the high-resolution timer. */
void sub_00413830(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t timer, baseline, count;

    RECOMP_ENTER(UINT32_C(0x00413830));
    mach_enter();

    timer = spinwin_resource_call0(UINT32_C(0x0040F3B0));
    baseline = MEM32(UINT32_C(0x00917774));
    count = (timer - baseline) >> 2U;
    MEM32(UINT32_C(0x00917780)) = count;

    if (timer < baseline) {
        MEM32(UINT32_C(0x00917780)) = MEM32(UINT32_C(0x00424C90));
        MEM32(UINT32_C(0x00917774)) =
            spinwin_resource_call0(UINT32_C(0x0040F3B0));
    } else if (count > 32U) {
        MEM32(UINT32_C(0x00917780)) = MEM32(UINT32_C(0x00424C90));
        MEM32(UINT32_C(0x00917774)) =
            spinwin_resource_call0(UINT32_C(0x0040F3B0));
    } else {
        MEM32(UINT32_C(0x00424C90)) = count < 1U ? 1U : count;
        /* The original advances by the measured count, not the minimum cap. */
        MEM32(UINT32_C(0x00917774)) = baseline + count * 4U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004138A0: poll both resource groups, collect newly available flags,
 * advance the pending simulation ticks, update descriptor transforms, then
 * refresh the viewport and active-resource render pass.
 */
void sub_004138A0(void)
{
    static const uint32_t handle_bases[7] = {
        UINT32_C(0x008ED5A0), UINT32_C(0x008ED5D0),
        UINT32_C(0x008ED5E4), UINT32_C(0x008EE670),
        UINT32_C(0x008EE668), UINT32_C(0x008EF6E0),
        UINT32_C(0x00917F88)
    };
    static const uint32_t masks[7] = {
        1U, 2U, 4U, 8U, 16U, 32U, 64U
    };
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t old_left = MEM32(UINT32_C(0x008ECCC0));
    const uint32_t old_top = MEM32(UINT32_C(0x008ECF1C));
    const uint32_t old_right = MEM32(UINT32_C(0x008ECE78));
    const uint32_t old_bottom = MEM32(UINT32_C(0x008ECF40));
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t timer;
    uint32_t update_count;
    int32_t table_count;

    RECOMP_ENTER(UINT32_C(0x004138A0));
    mach_enter();

    timer = spinwin_resource_call0(UINT32_C(0x0040F3B0));
    MEM32(UINT32_C(0x008ED5A8)) = timer;

    for (uint32_t group = 0U; group < 2U; ++group) {
        const uint32_t source = MEM32(UINT32_C(0x008EEED8) + group * 4U);
        const uint32_t previous =
            MEM32(UINT32_C(0x008ED5D8) + group * 4U);
        const uint32_t source_index =
            MEM32(UINT32_C(0x008EEED8)) != 0U ? group : 0U;
        const uint32_t current =
            spinwin_resource_call1(UINT32_C(0x0040F160), source_index);
        uint32_t newly_available =
            MEM32(UINT32_C(0x008EE678) + group * 4U);

        MEM32(UINT32_C(0x008EEE90) + group * 4U) = current;

        for (uint32_t resource = 0U; resource < 7U; ++resource) {
            const uint32_t handle =
                MEM32(handle_bases[resource] + group * 4U);
            if (source != 0U) {
                const uint32_t present =
                    spinwin_resource_call1(UINT32_C(0x0040EE90), handle);
                if (present != 0U && (current & masks[resource]) != 0U &&
                    (previous & masks[resource]) == 0U) {
                    newly_available |= masks[resource];
                }
            } else {
                const uint32_t present =
                    spinwin_resource_call1(UINT32_C(0x0040EE60), handle);
                if (present != 0U &&
                    (previous & masks[resource]) == 0U) {
                    newly_available |= masks[resource];
                }
            }
        }

        MEM32(UINT32_C(0x008EE678) + group * 4U) = newly_available;
        MEM32(UINT32_C(0x008ED5D8) + group * 4U) = current;
    }

    update_count = MEM32(UINT32_C(0x00917780));
    if (update_count > 4096U) update_count = 4096U;
    if (MEM32(UINT32_C(0x00424C94)) == 0U) {
        for (uint32_t tick = 0U; tick < update_count; ++tick) {
            uint32_t draw_args[3];
            (void)spinwin_invoke_hle(sub_00412C80, NULL, 0U);
            RECOMP_FLAGS_IN();

            MEM32(UINT32_C(0x008ED624)) = MEM32(UINT32_C(0x008ED61C));
            MEM32(UINT32_C(0x008ED628)) = MEM32(UINT32_C(0x008ED620));
            (void)spinwin_resource_call0(UINT32_C(0x0040A890));

            draw_args[0] = MEM32(UINT32_C(0x008ED61C));
            draw_args[1] = MEM32(UINT32_C(0x008ED620));
            draw_args[2] = UINT32_MAX;
            (void)spinwin_invoke_hle(sub_00413700, draw_args, 3U);
            RECOMP_FLAGS_IN();

            MEM32(UINT32_C(0x008ED618)) =
                spinwin_wrap_add_i32((int32_t)MEM32(UINT32_C(0x008ED618)), 1);
            MEM32(UINT32_C(0x008EE678)) = 0U;
            MEM32(UINT32_C(0x008EE67C)) = 0U;
            MEM32(UINT32_C(0x008ECF34)) = 0U;
            MEM32(UINT32_C(0x008ECF30)) = 0U;
            g_ecx = UINT32_C(0x00917F84);
            (void)spinwin_resource_call0(UINT32_C(0x0040B720));
            (void)spinwin_resource_call0(UINT32_C(0x0040EE20));
        }
    } else {
        for (uint32_t tick = 0U; tick < update_count; ++tick) {
            (void)spinwin_resource_call0(UINT32_C(0x0040A900));
            g_ecx = UINT32_C(0x00917F84);
            MEM32(UINT32_C(0x008EE678)) = 0U;
            MEM32(UINT32_C(0x008EE67C)) = 0U;
            (void)spinwin_resource_call0(UINT32_C(0x0040B720));
            (void)spinwin_resource_call0(UINT32_C(0x0040EE20));
        }
    }

    g_ecx = UINT32_C(0x00917F84);
    (void)spinwin_resource_call0(UINT32_C(0x0040B730));
    (void)spinwin_resource_call0(UINT32_C(0x0040EE30));

    timer = spinwin_resource_call0(UINT32_C(0x0040F3B0));
    MEM32(UINT32_C(0x008ED5EC)) = timer;
    MEM32(UINT32_C(0x008ED5A8)) =
        timer - MEM32(UINT32_C(0x008ED5A8));

    MEM32(UINT32_C(0x008ECCC0)) = MEM32(UINT32_C(0x008ED610));
    MEM32(UINT32_C(0x008ECE78)) =
        MEM32(UINT32_C(0x008ED610)) +
        MEM32(UINT32_C(0x008ED5B8)) - 1U;
    MEM32(UINT32_C(0x008ECF1C)) = MEM32(UINT32_C(0x008ED60C));
    MEM32(UINT32_C(0x008ECF40)) =
        MEM32(UINT32_C(0x008ED60C)) +
        MEM32(UINT32_C(0x00917F90)) - 1U;

    table_count = (int32_t)MEM32(UINT32_C(0x0091774C));
    if (table_count > 4096) table_count = 4096;
    for (int32_t i = 0; i < table_count; ++i) {
        uint32_t entry, descriptor;
        g_ecx = UINT32_C(0x00917748);
        entry = spinwin_resource_call1(UINT32_C(0x0040CF40), (uint32_t)i);
        if (!stack_range(entry, 0x0CU)) continue;
        descriptor = MEM32(entry + 8U);
        if (!stack_range(descriptor, 0x2CU) ||
            MEM32(descriptor) == 0U) {
            continue;
        }

        {
            const float scale_x =
                (float)(int32_t)MEM32(UINT32_C(0x00917778)) *
                *(const float *)hle_ptr(descriptor + 0x24U);
            const float scale_y =
                (float)(int32_t)MEM32(UINT32_C(0x0091777C)) *
                *(const float *)hle_ptr(descriptor + 0x28U);
            const uint32_t draw_args[5] = {
                descriptor,
                spinwin_resource_float_bits(scale_x),
                spinwin_resource_float_bits(scale_y),
                UINT32_C(0x00917748),
                UINT32_MAX
            };
            (void)hle_call_guest(UINT32_C(0x00411770), 5, draw_args);
            RECOMP_FLAGS_IN();
            (void)spinwin_resource_call1(UINT32_C(0x00411AB0), descriptor);
        }
    }

    MEM32(UINT32_C(0x008ECCC0)) = old_left;
    MEM32(UINT32_C(0x008ECF1C)) = old_top;
    MEM32(UINT32_C(0x008ECE78)) = old_right;
    MEM32(UINT32_C(0x008ECF40)) = old_bottom;

    timer = spinwin_resource_call0(UINT32_C(0x0040F3B0));
    MEM32(UINT32_C(0x008EEE80)) = timer;
    MEM32(UINT32_C(0x008ED5EC)) =
        timer - MEM32(UINT32_C(0x008ED5EC));

    (void)spinwin_invoke_hle(sub_00412D50, NULL, 0U);
    RECOMP_FLAGS_IN();
    (void)spinwin_invoke_hle(sub_00413370, NULL, 0U);
    RECOMP_FLAGS_IN();

    timer = spinwin_resource_call0(UINT32_C(0x0040F3B0));
    MEM32(UINT32_C(0x008EEE80)) =
        timer - MEM32(UINT32_C(0x008EEE80));
    (void)spinwin_resource_call0(UINT32_C(0x0040A910));

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413DE0: reinitialize the manager then clear its mode/state flags. */
void sub_00413DE0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00413DE0));
    mach_enter();

    (void)spinwin_invoke_hle(sub_00413810, NULL, 0U);
    RECOMP_FLAGS_IN();
    MEM32(UINT32_C(0x00424C94)) = 0U;
    MEM32(UINT32_C(0x00424C98)) = 0U;
    g_eax = 0U;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413E00: initialize once; nonzero 0x424C98 means already initialized. */
void sub_00413E00(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t initialized = MEM32(UINT32_C(0x00424C98));
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00413E00));
    mach_enter();

    if (initialized != 0U) {
        g_eax = initialized;
    } else {
        (void)spinwin_invoke_hle(sub_00413620, NULL, 0U);
        RECOMP_FLAGS_IN();
        MEM32(UINT32_C(0x00424C94)) = UINT32_MAX;
        MEM32(UINT32_C(0x00424C98)) = UINT32_MAX;
        (void)spinwin_invoke_hle(sub_004135D0, NULL, 0U);
        RECOMP_FLAGS_IN();
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413E30: reload the selected package and rebuild the manager. */
void sub_00413E30(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t map_entry;

    RECOMP_ENTER(UINT32_C(0x00413E30));
    mach_enter();

    (void)spinwin_invoke_hle(sub_004136D0, NULL, 0U);
    RECOMP_FLAGS_IN();

    g_ecx = UINT32_C(0x008EDE30);
    map_entry = spinwin_resource_call1(UINT32_C(0x0040CEF0),
                                       UINT32_C(0x00917F94));
    if (map_entry == 0U) {
        if (MEM32(UINT32_C(0x008EDE34)) != 0U) {
            map_entry = MEM32(UINT32_C(0x008EDE44));
        }
    }

    if (stack_range(map_entry, 4U)) {
        const uint32_t name = MEM32(map_entry);
        g_ecx = UINT32_C(0x008EDE30);
        (void)spinwin_resource_call1(UINT32_C(0x0040CF80), map_entry);
        (void)spinwin_resource_call1(UINT32_C(0x00412010), name);
    }

    (void)spinwin_invoke_hle(sub_00413DE0, NULL, 0U);
    RECOMP_FLAGS_IN();

    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413E80 is the executable's alternate entry into the resource tick. */
void sub_00413E80(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413E80));
    mach_enter();
    (void)spinwin_invoke_hle(sub_004138A0, NULL, 0U);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413E90: register both global-object construction and shutdown. */
void sub_00413E90(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413E90));
    mach_enter();
    (void)spinwin_invoke_hle(sub_00413EA0, NULL, 0U);
    RECOMP_FLAGS_IN();
    (void)spinwin_invoke_hle(sub_00413EB0, NULL, 0U);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413EA0: construct the manager's fixed global object. */
void sub_00413EA0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413EA0));
    mach_enter();
    g_ecx = UINT32_C(0x008EEEA0);
    (void)spinwin_invoke_hle(sub_00413EE0, NULL, 0U);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413EB0: register the global object's destructor with atexit. */
void sub_00413EB0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413EB0));
    mach_enter();
    (void)register_cleanup_callback(UINT32_C(0x00413EC0));
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413EC0: invoke the registered destructor on the global object. */
void sub_00413EC0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413EC0));
    mach_enter();
    g_ecx = UINT32_C(0x008EEEA0);
    (void)spinwin_invoke_hle(sub_00413ED0, NULL, 0U);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413ED0: write the base-destructor vtable into the object. */
void sub_00413ED0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t object = g_ecx;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413ED0));
    mach_enter();
    if (stack_range(object, 4U)) {
        MEM32(object) = UINT32_C(0x0041D434);
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00413EE0: call the base constructor and install the manager vtable. */
void sub_00413EE0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t object = g_ecx;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00413EE0));
    mach_enter();
    (void)spinwin_resource_call0(UINT32_C(0x0040B480));
    if (stack_range(object, 4U)) {
        MEM32(object) = UINT32_C(0x0041D464);
    }
    g_eax = object;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* Resource-loop, platform-runtime and memory utilities following 0x00413EE0. */
void sub_00413F00(void);
void sub_00413F10(void);
void sub_00413F50(void);
void sub_00414190(void);
void sub_004141E0(void);
void sub_0041429A(void);
void sub_004142B2(void);
void sub_004142EC(void);
void sub_00414320(void);
void sub_00414655(void);
void sub_004146C2(void);
void sub_004146D4(void);
void sub_00414703(void);
void sub_00414755(void);
void sub_004147AB(void);
void sub_0041486F(void);
void sub_00414A47(void);
void sub_00414AE4(void);
void sub_00414B06(void);
void sub_00414B6E(void);
void sub_00414B91(void);
void sub_00414B9A(void);
void sub_00414D40(void);
void sub_00415203(void);
void sub_004153A3(void);
void sub_00415476(void);
void sub_004154C4(void);
void sub_00415797(void);
void sub_004157BE(void);
void sub_004157E1(void);
void sub_00415832(void);
void sub_00415884(void);
void sub_00415895(void);
void sub_004158A6(void);
void sub_0041593F(void);
void sub_00415959(void);
void sub_00415982(void);
void sub_004161B0(void);
void sub_004161D8(void);
void sub_0041620D(void);
void sub_0041623E(void);
void sub_00416276(void);
void sub_00416283(void);
void sub_00416293(void);
void sub_00416354(void);
void sub_004163BA(void);
void sub_004165FC(void);
void sub_004166FB(void);
void sub_0041693D(void);
void sub_00416796(void);
void sub_0041648C(void);
void sub_00416416(void);
void sub_004165F7(void);
void sub_00416680(void);
void sub_00416FF8(void);
void sub_0041704B(void);
void sub_0041758B(void);
void sub_004175AD(void);
void sub_00417742(void);
void sub_00416EC1(void);
void sub_00416E4C(void);
void sub_00416C0D(void);
void sub_00416C2F(void);
void sub_00416C37(void);
void sub_00416E6B(void);
void sub_00416ACE(void);
void sub_00416BFE(void);
void sub_004169E5(void);
void sub_00416C7D(void);
void sub_00416CA7(void);
void sub_00416B71(void);
void sub_00416E5F(void);
void sub_00416E63(void);
void sub_00416ECA(void);
void sub_00416F4C(void);
void sub_00416F89(void);
void sub_00416FDF(void);
void sub_00416FE3(void);
void sub_00416FE6(void);
void sub_00416FEA(void);
void sub_00416FF3(void);
void sub_00416ED2(void);
void sub_00417635(void);
void sub_0041765B(void);
void sub_00417680(void);
void sub_004176AD(void);
void sub_004176E8(void);
void sub_004176BF(void);
void sub_004177F8(void);
void sub_00417899(void);
void sub_00417972(void);
void sub_00417EA5(void);
static uint32_t spinwin_allocator_page_record(uint32_t page_index);
void sub_0041796D(void);
void sub_00417B60(void);
void sub_00417B63(void);
void sub_0041804A(void);
void sub_00418052(void);
void sub_004180EC(void);
void sub_00418237(void);
void sub_0041804D(void);
void sub_0041823F(void);
void sub_00418244(void);
void sub_0041825F(void);
void sub_0041829B(void);
void sub_00418933(void);
void sub_00418938(void);
void sub_004189E9(void);
void sub_004189E9(void);
void sub_00418ADF(void);
void sub_00418AE4(void);
void sub_00417803(void);
void sub_00417811(void);
void sub_00417820(void);
void sub_00417B70(void);

#define SPINWIN_RUNTIME_CALLBACK_BASE UINT32_C(0x00919D8C)
#define SPINWIN_RUNTIME_CALLBACK_BASE UINT32_C(0x00919D8C)
#define SPINWIN_RUNTIME_CALLBACK_END  UINT32_C(0x00919D88)
#define SPINWIN_GET_CURRENT_PROCESS_IAT UINT32_C(0x0041D0B0)
#define SPINWIN_TERMINATE_PROCESS_IAT UINT32_C(0x0041D0DC)
#define SPINWIN_EXIT_PROCESS_IAT UINT32_C(0x0041D0E4)
#define SPINWIN_RUNTIME_OBJECT_VTABLE UINT32_C(0x008EEEA0)

static uint32_t spinwin_runtime_call0(uint32_t target)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t result = hle_call_guest(target, 0, NULL);
    RECOMP_FLAGS_IN();
    (void)_cf; (void)_flag_a; (void)_flag_b; (void)_flag_k;
    return result;
}

static uint32_t spinwin_runtime_call1(uint32_t target, uint32_t argument)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t result = hle_call_guest(target, 1, &argument);
    RECOMP_FLAGS_IN();
    (void)_cf; (void)_flag_a; (void)_flag_b; (void)_flag_k;
    return result;
}

static uint32_t spinwin_runtime_call2(uint32_t target,
                                      uint32_t first,
                                      uint32_t second)
{
    const uint32_t args[2] = {first, second};
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t result = hle_call_guest(target, 2, args);
    RECOMP_FLAGS_IN();
    (void)_cf; (void)_flag_a; (void)_flag_b; (void)_flag_k;
    return result;
}

/* 0x00413F00 is a linker-style alternate entry to the resource tick. */
void sub_00413F00(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00413F00));
    mach_enter();
    (void)spinwin_invoke_hle(sub_00413E80, NULL, 0U);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00413F10: sample the high-resolution timer, feed its QWORD value to the
 * executable's floating-point frame-time converter, then run the frame setup.
 */
void sub_00413F10(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t timer, timer_args[2];
    double timer_as_double;

    RECOMP_ENTER(UINT32_C(0x00413F10));
    mach_enter();

    timer = spinwin_runtime_call0(UINT32_C(0x0040F3B0));
    timer_as_double = (double)(uint64_t)timer;
    memcpy(timer_args, &timer_as_double, sizeof timer_as_double);
    (void)hle_call_guest(UINT32_C(0x0040F1F0), 2, timer_args);
    RECOMP_FLAGS_IN();
    (void)spinwin_runtime_call0(UINT32_C(0x0040AA70));
    (void)spinwin_runtime_call0(UINT32_C(0x0040A2B0));

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00413F50: initialize the sixteen colour-map entries, register the
 * resource maps, construct the screen manager and load the selected package.
 * Each colour triple is converted using the display's active pixel depth.
 */
void sub_00413F50(void)
{
    static const uint8_t rgb[16][3] = {
        {0U, 0U, 255U},   {255U, 0U, 0U},
        {0U, 255U, 0U},   {255U, 0U, 255U},
        {0U, 255U, 255U}, {255U, 128U, 0U},
        {0U, 128U, 255U}, {128U, 0U, 255U},
        {255U, 0U, 128U}, {128U, 255U, 0U},
        {0U, 255U, 128U}, {128U, 128U, 128U},
        {255U, 255U, 255U}, {255U, 192U, 128U},
        {128U, 192U, 255U}, {192U, 128U, 255U}
    };
    const uint32_t entry_esp = g_esp;
    const uint32_t pixel_depth = MEM32(UINT32_C(0x008ECCB0));
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00413F50));
    mach_enter();

    (void)spinwin_invoke_hle(sub_004135D0, NULL, 0U);
    RECOMP_FLAGS_IN();

    for (uint32_t i = 0U; i < 16U; ++i) {
        const uint32_t args[4] = {
            rgb[i][0], rgb[i][1], rgb[i][2], pixel_depth
        };
        const uint32_t value =
            hle_call_guest(UINT32_C(0x00410200), 4, args);
        RECOMP_FLAGS_IN();
        MEM32(UINT32_C(0x008EF6E8) + i * 4U) = value;
    }

    (void)spinwin_runtime_call0(UINT32_C(0x0040F3A0));
    (void)spinwin_runtime_call0(UINT32_C(0x0040A900));

    {
        const uint32_t map_a_args[3] = {
            UINT32_C(0x00424CC4), 0U, 0U
        };
        g_ecx = SPINWIN_TABLE_A;
        (void)hle_call_guest(UINT32_C(0x0040CFE0), 3, map_a_args);
        RECOMP_FLAGS_IN();
    }
    {
        const uint32_t map_c_args[3] = {
            UINT32_C(0x00424CB8), 0U, 0U
        };
        g_ecx = SPINWIN_TABLE_C;
        (void)hle_call_guest(UINT32_C(0x0040CFE0), 3, map_c_args);
        RECOMP_FLAGS_IN();
    }
    {
        const uint32_t construct_args[4] = {
            0U, 0U,
            MEM32(UINT32_C(0x008ECBA8)),
            MEM32(UINT32_C(0x008ECE84))
        };
        g_ecx = SPINWIN_RUNTIME_OBJECT_VTABLE;
        (void)hle_call_guest(UINT32_C(0x0040B4D0), 4, construct_args);
        RECOMP_FLAGS_IN();
    }

    MEM32(UINT32_C(0x00917F84)) = SPINWIN_RUNTIME_OBJECT_VTABLE;
    (void)spinwin_invoke_hle(sub_00413E30, NULL, 0U);
    RECOMP_FLAGS_IN();

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* The DirectDraw integration harness provides its own trace shim at this
 * address; the dedicated runtime-helper test and production build keep this
 * complete resource-shutdown implementation. */
#ifndef SPINWIN_DDRAW_SELFTEST
/* sub_00414190: release the resource package and drain all four resource maps. */
void sub_00414190(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414190));
    mach_enter();

    (void)spinwin_runtime_call0(UINT32_C(0x0040A4F0));
    (void)spinwin_invoke_hle(sub_00412160, NULL, 0U);
    RECOMP_FLAGS_IN();
    (void)spinwin_runtime_call0(UINT32_C(0x0040CB20));
    (void)spinwin_invoke_hle(sub_00411C90, NULL, 0U);
    RECOMP_FLAGS_IN();
    (void)spinwin_runtime_call0(UINT32_C(0x0040A900));

    g_ecx = SPINWIN_TABLE_A;
    (void)cleanup_table_object(SPINWIN_TABLE_A);
    RECOMP_FLAGS_IN();
    g_ecx = SPINWIN_TABLE_B;
    (void)cleanup_table_object(SPINWIN_TABLE_B);
    RECOMP_FLAGS_IN();
    g_ecx = SPINWIN_TABLE_C;
    (void)cleanup_table_object(SPINWIN_TABLE_C);
    RECOMP_FLAGS_IN();
    g_ecx = SPINWIN_TABLE_D;
    g_eax = cleanup_table_object(SPINWIN_TABLE_D);

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
#endif

/* sub_004141E0: frame-boundary timing, resource reload and elapsed-time update. */
void sub_004141E0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t timer;

    RECOMP_ENTER(UINT32_C(0x004141E0));
    mach_enter();

    MEM32(UINT32_C(0x0091776C)) =
        spinwin_runtime_call0(UINT32_C(0x0040F3B0));
    (void)spinwin_invoke_hle(sub_00413830, NULL, 0U);
    RECOMP_FLAGS_IN();

    if (MEM32(UINT32_C(0x008ED550)) != 0U) {
        (void)spinwin_runtime_call0(UINT32_C(0x0040DDE0));
        (void)spinwin_runtime_call0(UINT32_C(0x0040C8E0));
    }

    (void)spinwin_invoke_hle(sub_00413670, NULL, 0U);
    RECOMP_FLAGS_IN();
    (void)spinwin_runtime_call0(UINT32_C(0x0040B940));

    timer = spinwin_runtime_call0(UINT32_C(0x0040F3B0));
    MEM32(UINT32_C(0x0091776C)) =
        timer - MEM32(UINT32_C(0x0091776C));

    timer = spinwin_runtime_call0(UINT32_C(0x0040F3B0));
    MEM32(UINT32_C(0x008EDE50)) =
        timer - MEM32(UINT32_C(0x008EDE50));
    timer = spinwin_runtime_call0(UINT32_C(0x0040F3B0));
    MEM32(UINT32_C(0x008EDE50)) = timer;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041429A: initialize the CRT floating-point tables and exception state. */
void sub_0041429A(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041429A));
    mach_enter();

    (void)spinwin_invoke_hle(sub_004142B2, NULL, 0U);
    RECOMP_FLAGS_IN();
    MEM32(UINT32_C(0x009187E0)) =
        spinwin_runtime_call0(UINT32_C(0x004153F3));
    (void)spinwin_runtime_call0(UINT32_C(0x004153A3));
    /* The original FNCLEx clears hardware exception flags; no sticky status
       register is exposed by the portable shared-x87 model. */

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004142B2: install the six CRT floating-point callback addresses. */
void sub_004142B2(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004142B2));
    mach_enter();

    MEM32(UINT32_C(0x00424D1C)) = UINT32_C(0x00415476);
    MEM32(UINT32_C(0x00424D18)) = UINT32_C(0x004157E1);
    MEM32(UINT32_C(0x00424D20)) = UINT32_C(0x004154DC);
    MEM32(UINT32_C(0x00424D24)) = UINT32_C(0x0041541C);
    MEM32(UINT32_C(0x00424D28)) = UINT32_C(0x004154C4);
    MEM32(UINT32_C(0x00424D2C)) = UINT32_C(0x004157E1);

    g_eax = UINT32_C(0x004157E1);
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004142EC: FISTP QWORD with the executable's truncation control word. */
void sub_004142EC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint16_t saved_control = g_fpu_cw;
    const double value = g_st[0];
    const int64_t shadow = g_st_i64[0];
    const long double wide = (long double)value;
    int64_t converted;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004142EC));
    mach_enter();

    g_fpu_cw = (uint16_t)(saved_control | UINT16_C(0x0C00));
    if (!isfinite(value) ||
        wide < -9223372036854775808.0L ||
        wide >= 9223372036854775808.0L) {
        converted = INT64_MIN; /* x87 integer-indefinite */
    } else {
        converted = fp_st0_to_i64(value, shadow, g_fpu_cw);
    }

    (void)fp_pop_impl(g_st, &g_fp_top);
    g_fpu_cw = saved_control;
    g_eax = (uint32_t)(uint64_t)converted;
    g_edx = (uint32_t)((uint64_t)converted >> 32U);

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00414320: overlap-safe guest-memory move, returning the destination. */
void sub_00414320(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t destination = 0U, source = 0U, length = 0U;

    RECOMP_ENTER(UINT32_C(0x00414320));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        destination = MEM32(entry_esp + 4U);
        source = MEM32(entry_esp + 8U);
        length = MEM32(entry_esp + 12U);
        if (length == 0U ||
            (stack_range(destination, length) &&
             stack_range(source, length))) {
            if (length != 0U) {
                memmove(hle_ptr(destination), hle_ptr(source), (size_t)length);
            }
            g_eax = destination;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00414655: append an exit callback to the growable CRT callback vector.
 * The vector stores function pointers in a DWORD array; two globals delimit
 * [base,end), and _msize/realloc provide capacity management.
 */
void sub_00414655(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t base, end, callback, capacity, used;

    RECOMP_ENTER(UINT32_C(0x00414655));
    mach_enter();

    if (!stack_range(entry_esp, 8U)) {
        g_eax = 0U;
        goto done;
    }

    callback = MEM32(entry_esp + 4U);
    base = MEM32(SPINWIN_RUNTIME_CALLBACK_BASE);
    end = MEM32(SPINWIN_RUNTIME_CALLBACK_END);
    if (base == 0U || end < base || !stack_range(base, 1U)) {
        g_eax = 0U;
        goto done;
    }

    used = end - base;
    capacity = spinwin_runtime_call1(UINT32_C(0x00415959), base);
    g_eax = capacity;

    if (capacity < used + 4U) {
        /* The executable re-queries _msize immediately before realloc. */
        capacity = spinwin_runtime_call1(UINT32_C(0x00415959), base);
        const uint32_t requested = capacity + 0x10U;
        const uint32_t new_base =
            spinwin_runtime_call2(UINT32_C(0x004150E3), base, requested);
        if (!stack_range(new_base, requested)) {
            g_eax = 0U;
            goto done;
        }
        base = new_base;
        end = new_base + used;
        MEM32(SPINWIN_RUNTIME_CALLBACK_BASE) = base;
        MEM32(SPINWIN_RUNTIME_CALLBACK_END) = end;
        g_eax = new_base;
    }

    if (stack_range(end, 4U)) {
        MEM32(end) = callback;
        MEM32(SPINWIN_RUNTIME_CALLBACK_END) = end + 4U;
    } else {
        g_eax = 0U;
    }

done:
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004146C2: append a callback and return the CRT's 0/-1 status encoding. */
void sub_004146C2(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004146C2));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t callback = MEM32(entry_esp + 4U);
        (void)spinwin_invoke_hle(sub_00414655, &callback, 1U);
        RECOMP_FLAGS_IN();
        g_eax = g_eax != 0U ? 0U : UINT32_MAX;
    } else {
        g_eax = UINT32_MAX;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004146D4: initialize the CRT callback vector with an 0x80-byte block. */
void sub_004146D4(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t requested = 0x80U;
    uint32_t base;

    RECOMP_ENTER(UINT32_C(0x004146D4));
    mach_enter();

    base = spinwin_runtime_call1(UINT32_C(0x00414FF2), requested);
    if (base == 0U) {
        requested = 0x18U;
        base = spinwin_runtime_call1(UINT32_C(0x0041535A), requested);
    }

    MEM32(SPINWIN_RUNTIME_CALLBACK_BASE) = base;
    MEM32(SPINWIN_RUNTIME_CALLBACK_END) = base;
    if (stack_range(base, 4U)) {
        MEM32(base) = 0U;
    }
    g_eax = base;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00414703: perform the CRT bounded-string conversion using a 0x42-byte
 * descriptor and its output-pointer scratch cell.
 */
void sub_00414703(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x00414703));
    mach_enter();

    if (stack_range(entry_esp, 16U) && entry_esp >= 0x24U) {
        const uint32_t local_pointer = entry_esp - 0x24U;
        const uint32_t local_capacity = entry_esp - 0x20U;
        const uint32_t local_bound = entry_esp - 0x18U;
        const uint32_t args[3] = {
            local_pointer, MEM32(entry_esp + 8U), entry_esp + 12U
        };

        MEM32(local_pointer) = MEM32(entry_esp + 4U);
        MEM32(local_capacity) = UINT32_C(0x7FFFFFFF);
        MEM32(local_bound) = 0x42U;

        result = hle_call_guest(UINT32_C(0x00415A97), 3, args);
        RECOMP_FLAGS_IN();
        {
            const uint32_t output = MEM32(local_pointer);
            if (stack_range(output, 1U)) {
                MEM8(output) = 0U;
            }
        }
    }

    g_eax = result;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00414755: close/release the descriptor's active stream resources. */
void sub_00414755(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;

    RECOMP_ENTER(UINT32_C(0x00414755));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t object = MEM32(entry_esp + 4U);
        if (stack_range(object, 0x20U)) {
            const uint32_t flags = MEM32(object + 0x0CU);
            if ((flags & 0x40U) != 0U) {
                result = UINT32_MAX;
            } else if ((flags & 0x83U) != 0U) {
                result = spinwin_runtime_call1(UINT32_C(0x004163BA), object);
                (void)spinwin_runtime_call1(UINT32_C(0x00416354), object);
                const uint32_t close_status =
                    spinwin_runtime_call1(UINT32_C(0x004162A1),
                                          MEM32(object + 0x10U));

                if ((int32_t)close_status < 0) {
                    result = UINT32_MAX;
                } else {
                    const uint32_t buffer = MEM32(object + 0x1CU);
                    if (buffer != 0U) {
                        (void)spinwin_runtime_call1(UINT32_C(0x00415203),
                                                    buffer);
                        MEM32(object + 0x1CU) = 0U;
                    }
                }
            }
            MEM32(object + 0x0CU) = 0U;
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004147AB: dispatch the stream's read/transfer operation when acquired. */
void sub_004147AB(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004147AB));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t stream = spinwin_runtime_call0(UINT32_C(0x004165FC));
        if (stream != 0U) {
            const uint32_t args[4] = {
                MEM32(entry_esp + 4U),
                MEM32(entry_esp + 8U),
                MEM32(entry_esp + 12U),
                stream
            };
            g_eax = hle_call_guest(UINT32_C(0x0041648C), 4, args);
            RECOMP_FLAGS_IN();
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_004147CB: request a fixed 0x40-byte stream transfer. */
void sub_004147CB(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004147CB));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t args[3] = {
            MEM32(entry_esp + 4U),
            MEM32(entry_esp + 8U),
            UINT32_C(0x40)
        };
        g_eax = spinwin_invoke_hle(sub_004147AB, args, 3U);

        /* Match the wrapper's add esp, 0x0C after the nested cdecl call. */
        _flag_a = entry_esp - 0x0CU;
        _flag_b = 0x0CU;
        _cf = (uint32_t)((_flag_a + _flag_b) < _flag_a);
        _flag_k = FK_ADD;
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041486F: bridge the caller's four arguments and incoming EAX to the
 * MSVC exception dispatcher. The three trailing zero arguments are part of
 * the original eight-DWORD call frame.
 */
void sub_0041486F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t incoming_eax = g_eax;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041486F));
    mach_enter();

    if (stack_range(entry_esp, 20U)) {
        const uint32_t args[8] = {
            MEM32(entry_esp + 4U),
            MEM32(entry_esp + 8U),
            MEM32(entry_esp + 12U),
            MEM32(entry_esp + 16U),
            incoming_eax,
            0U, 0U, 0U
        };
        const uint32_t result =
            hle_call_guest(UINT32_C(0x004166FB), 8, args);
        RECOMP_FLAGS_IN();
        MEM32(entry_esp + 16U) = result;
        g_eax = result;
    } else {
        g_eax = 0U;
    }

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00414A47: resolve a boundary in a table of 20-byte exception ranges.
 * The search walks backward from object.count, remembering the boundary
 * immediately above each interval containing the requested signed value.
 */
void sub_00414A47(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x00414A47));
    mach_enter();

    if (!stack_range(entry_esp, 24U)) {
        goto done;
    }

    {
        const uint32_t object = MEM32(entry_esp + 4U);
        int32_t remaining = (int32_t)MEM32(entry_esp + 8U);
        const int32_t key = (int32_t)MEM32(entry_esp + 12U);
        const uint32_t out_index = MEM32(entry_esp + 16U);
        const uint32_t out_boundary = MEM32(entry_esp + 20U);

        if (!stack_range(object, 0x14U) ||
            !stack_range(out_index, 4U) ||
            !stack_range(out_boundary, 4U)) {
            goto done;
        }

        const int32_t record_count = (int32_t)MEM32(object + 0x0CU);
        const uint32_t records = MEM32(object + 0x10U);
        if (record_count < 0) {
            (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
            RECOMP_FLAGS_IN();
            goto done;
        }

        const uint64_t record_bytes = (uint64_t)(uint32_t)record_count * 0x14U;
        if (record_bytes > UINT32_MAX ||
            (record_count != 0 &&
             !stack_range(records, (uint32_t)record_bytes))) {
            (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
            RECOMP_FLAGS_IN();
            goto done;
        }

        int32_t current = record_count;
        uint32_t boundary = (uint32_t)record_count;

        while (remaining >= 0) {
            if (current < 0) {
                (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
                RECOMP_FLAGS_IN();
                goto done;
            }

            const int32_t candidate = current - 1;
            const int64_t record_address =
                (int64_t)(uint64_t)records +
                (int64_t)candidate * INT64_C(0x14);
            if (record_address < 0 || record_address > UINT32_MAX ||
                !stack_range((uint32_t)record_address, 12U)) {
                (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
                RECOMP_FLAGS_IN();
                goto done;
            }

            const uint32_t low =
                MEM32((uint32_t)record_address + 4U);
            const uint32_t high =
                MEM32((uint32_t)record_address + 8U);
            if ((int32_t)low < key && key <= (int32_t)high) {
                boundary = (uint32_t)current;
                --remaining;
            }

            current = candidate;
        }

        const uint32_t index = (uint32_t)(current + 1);
        const uint64_t returned_address =
            (uint64_t)records + (uint64_t)index * 0x14U;
        MEM32(out_index) = index;
        MEM32(out_boundary) = boundary;

        if (boundary > (uint32_t)record_count || index > boundary ||
            returned_address > UINT32_MAX) {
            (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
            RECOMP_FLAGS_IN();
            goto done;
        }

        result = (uint32_t)returned_address;
        g_ecx = index;
        g_edx = boundary;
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



/*
 * sub_00414AE4: CRT exception-filter callback. The exception record's flags
 * select the disposition; the unwind case also publishes the second argument
 * through the fourth argument's output pointer.
 */
void sub_00414AE4(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414AE4));
    mach_enter();

    if (stack_range(entry_esp, 20U)) {
        const uint32_t record = MEM32(entry_esp + 4U);
        const uint32_t output = MEM32(entry_esp + 16U);
        if (stack_range(record, 8U)) {
            const uint32_t flags = MEM32(record + 4U);
            _flag_a = flags;
            _flag_b = 6U;
            _cf = 0U;
            _flag_k = FK_TEST;
            g_ecx = record;

            if ((flags & 6U) == 0U) {
                g_eax = 1U;
            } else {
                g_edx = output;
                if (stack_range(output, 4U)) {
                    MEM32(output) = MEM32(entry_esp + 8U);
                }
                g_eax = 3U;
            }
        } else {
            g_eax = 1U;
        }
    } else {
        g_eax = 1U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00414D40: MSVC-style 64-bit multiply helper. Four DWORD arguments form
 * two unsigned 64-bit operands; the low/high result is returned in EDX:EAX.
 */
/*
 * sub_00414B06: walk the active MSVC C++ scope table down to a target
 * try-level. The registration record is [old FS, filter, try-state, arg1];
 * each scope-table item is three DWORDs: next state, cleanup flag, funclet.
 * Cleanup calls inherit the caller's EBP, exactly as in the original CRT.
 */
void sub_00414B06(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t tib = FS_BASE;
    uint32_t argument = 0U;
    uint32_t target_state = 0U;
    uint32_t previous_fs = 0U;
    uint32_t registration = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414B06));
    mach_enter();

    if (entry_esp >= 0x2CU &&
        stack_range(entry_esp, 12U) &&
        stack_range(entry_esp - 0x2CU, 0x2CU) &&
        stack_range(tib, 4U)) {
        argument = MEM32(entry_esp + 4U);
        target_state = MEM32(entry_esp + 8U);
        result = argument;
        registration = entry_esp - 0x1CU;
        previous_fs = MEM32(tib);

        /*
         * Native pushes, from the top of the registration record upward:
         * old FS:[0], filter, initial try-state -2, and the local arg1.
         * The saved EDI/ESI/EBX slots follow at +0x10/+0x14/+0x18.
         */
        MEM32(registration + 0x00U) = previous_fs;
        MEM32(registration + 0x04U) = UINT32_C(0x00414AE4);
        MEM32(registration + 0x08U) = UINT32_C(0xFFFFFFFE);
        MEM32(registration + 0x0CU) = argument;
        MEM32(registration + 0x10U) = saved_edi;
        MEM32(registration + 0x14U) = saved_esi;
        MEM32(registration + 0x18U) = saved_ebx;
        MEM32(tib) = registration;
        g_esp = registration;

        if (stack_range(argument, 16U)) {
            const uint32_t scope_table = MEM32(argument + 8U);
            uint32_t state = MEM32(argument + 0x0CU);

            /*
             * Scope chains are normally short. Bound malformed/cyclic tables
             * and validate each twelve-byte record before dereferencing it.
             */
            for (uint32_t step = 0U; step < 4096U; ++step) {
                uint64_t scope_address64;
                uint32_t scope_record;
                uint32_t next_state;
                uint32_t cleanup_flag;
                uint32_t callback;

                g_eax = argument;
                g_ebx = scope_table;
                g_esi = state;
                _flag_a = state;
                _flag_b = UINT32_MAX;
                _cf = (uint32_t)(state < UINT32_MAX);
                _flag_k = FK_CMP;
                if (state == UINT32_MAX)
                    break;

                _flag_a = state;
                _flag_b = target_state;
                _cf = (uint32_t)(state < target_state);
                _flag_k = FK_CMP;
                if (state == target_state)
                    break;

                scope_address64 =
                    (uint64_t)scope_table + (uint64_t)state * 12U;
                if (scope_address64 > UINT32_MAX)
                    break;
                scope_record = (uint32_t)scope_address64;
                if (!stack_range(scope_record, 12U))
                    break;

                next_state = MEM32(scope_record);
                g_ecx = next_state;
                MEM32(registration + 8U) = next_state;
                MEM32(argument + 0x0CU) = next_state;
                cleanup_flag = MEM32(scope_record + 4U);

                _flag_a = cleanup_flag;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_CMP;
                if (cleanup_flag != 0U) {
                    state = next_state;
                    continue;
                }

                callback = MEM32(scope_record + 8U);
                g_eax = callback;

                /*
                 * The native sequence pushes 0x101, calls sub_00414B9A
                 * (RET 4), then CALLs the selected funclet indirectly.
                 * hle_call_guest supplies the corresponding guest call frame.
                 */
                {
                    const uint32_t metadata_argument[1] = {
                        UINT32_C(0x00000101)
                    };
                    (void)hle_call_guest(UINT32_C(0x00414B9A),
                                         1, metadata_argument);
                    RECOMP_FLAGS_IN();
                }

                /* The metadata saver preserves EAX, so it remains the target. */
                g_eax = callback;
                (void)hle_call_guest(callback, 0, NULL);
                RECOMP_FLAGS_IN();

                state = next_state;
            }
        }

        /* POP FS:[0], ADD ESP,0x0C, POP EDI/ESI/EBX, RET. */
        MEM32(tib) = MEM32(registration);
        _flag_a = registration + 4U;
        _flag_b = 0x0CU;
        _cf = (uint32_t)((_flag_a + _flag_b) < _flag_a);
        _flag_k = FK_ADD;
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00414B6E: recognize this CRT's active C++ exception registration.
 * The filter is true only when FS:[0] is one of the 0x414AE4 frames and
 * its saved context chain points back at the registration's stack marker.
 */
void sub_00414B6E(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414B6E));
    mach_enter();

    if (stack_range(FS_BASE, 4U)) {
        const uint32_t frame = MEM32(FS_BASE);
        if (stack_range(frame, 16U)) {
            g_ecx = frame;
            _flag_a = MEM32(frame + 4U);
            _flag_b = UINT32_C(0x00414AE4);
            _cf = (uint32_t)(_flag_a < _flag_b);
            _flag_k = FK_CMP;

            if (_flag_a == _flag_b) {
                const uint32_t context = MEM32(frame + 0x0CU);
                if (stack_range(context, 0x10U)) {
                    g_edx = MEM32(context + 0x0CU);
                    _flag_a = MEM32(frame + 8U);
                    _flag_b = g_edx;
                    _cf = (uint32_t)(_flag_a < _flag_b);
                    _flag_k = FK_CMP;
                    result = (_flag_a == _flag_b) ? 1U : 0U;
                }
            }
        }
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* Save EAX/ECX/EBP into the CRT's fixed exception-context record. */
void sub_00414B91(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ecx = g_ecx;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414B91));
    mach_enter();

    if (stack_range(UINT32_C(0x00424CF0), 0x10U)) {
        MEM32(UINT32_C(0x00424CF4)) = g_eax;
        MEM32(UINT32_C(0x00424CF8)) = saved_ecx;
        MEM32(UINT32_C(0x00424CFC)) = g_ebp;
    }

    g_ebx = saved_ebx;
    g_ecx = saved_ecx;
    mach_leave();
    g_esp = entry_esp + 8U; /* ret 4 */
    RECOMP_FLAGS_OUT();
}

/* Save the frame's [EBP+8] context value in the same CRT record. */
void sub_00414B9A(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ecx = g_ecx;
    uint32_t context_value = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414B9A));
    mach_enter();

    if ((uint64_t)g_ebp + 12U <= UINT32_MAX &&
        stack_range(g_ebp + 8U, 4U)) {
        context_value = MEM32(g_ebp + 8U);
    }

    if (stack_range(UINT32_C(0x00424CF0), 0x10U)) {
        MEM32(UINT32_C(0x00424CF4)) = g_eax;
        MEM32(UINT32_C(0x00424CF8)) = context_value;
        MEM32(UINT32_C(0x00424CFC)) = g_ebp;
    }

    g_ebx = saved_ebx;
    g_ecx = saved_ecx;
    mach_leave();
    g_esp = entry_esp + 8U; /* ret 4 */
    RECOMP_FLAGS_OUT();
}

void sub_00414D40(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414D40));
    mach_enter();

    if (stack_range(entry_esp, 20U)) {
        const uint32_t left_low = MEM32(entry_esp + 4U);
        const uint32_t left_high = MEM32(entry_esp + 8U);
        const uint32_t right_low = MEM32(entry_esp + 12U);
        const uint32_t right_high = MEM32(entry_esp + 16U);
        const uint64_t left = ((uint64_t)left_high << 32) | left_low;
        const uint64_t right = ((uint64_t)right_high << 32) | right_low;
        const uint64_t product = left * right;

        g_eax = (uint32_t)product;
        g_edx = (uint32_t)(product >> 32);

        if (left_high == 0U && right_high == 0U) {
            const uint32_t overflow = g_edx != 0U;
            _flag_a = overflow ? UINT32_C(0x801) : 0U;
            _flag_b = 0U;
            _cf = overflow;
            _flag_k = FK_EFLAGS;
        } else {
            const uint32_t low_product_high =
                (uint32_t)(((uint64_t)left_low * right_low) >> 32);
            const uint32_t cross_terms =
                (uint32_t)((uint64_t)left_high * right_low) +
                (uint32_t)((uint64_t)left_low * right_high);
            _flag_a = low_product_high;
            _flag_b = cross_terms;
            _cf = (uint32_t)((uint64_t)low_product_high + cross_terms > UINT32_MAX);
            _flag_k = FK_ADD;
        }
    } else {
        g_eax = 0U;
        g_edx = 0U;
    }

    g_ebx = saved_ebx;
    mach_leave();
    g_esp = entry_esp + 20U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00415203: release a CRT heap block. If the runtime's block registry
 * recognizes the pointer, release through its descriptor path; otherwise
 * fall back to HeapFree(heap, 0, pointer) using the imported function slot.
 */
/*
 * sub_00415030: obtain a cached CRT block when possible, otherwise allocate
 * from the process heap. Heap requests are rounded up to a 16-byte boundary;
 * zero-byte requests use the minimum 16-byte allocation.
 */
void sub_00415030(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415030));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t requested = MEM32(entry_esp + 4U);
        uint32_t aligned = requested;

        /* The original unsigned JA guard avoids the cache probe near wrap. */
        if (requested <= UINT32_C(0xFFFFFFE0)) {
            result = hle_call_guest(UINT32_C(0x0041862F), 1, &requested);
            RECOMP_FLAGS_IN();
        }

        if (result == 0U) {
            if (aligned == 0U) {
                aligned = 1U;
            }
            aligned = (aligned + UINT32_C(0x0F)) & UINT32_C(0xFFFFFFF0);

            const uint32_t args[3] = {
                MEM32(UINT32_C(0x00919D7C)),
                0U,
                aligned
            };
            result = hle_call_guest(
                MEM32(UINT32_C(0x0041D108)), 3, args);
            RECOMP_FLAGS_IN();
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_00415203(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_eax = g_eax;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415203));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t buffer = MEM32(entry_esp + 4U);
        _flag_a = buffer;
        _flag_b = buffer;
        _cf = 0U;
        _flag_k = FK_TEST;

        if (buffer != 0U) {
            const uint32_t descriptor =
                spinwin_runtime_call1(UINT32_C(0x004182D9), buffer);
            if (descriptor != 0U) {
                g_eax = spinwin_runtime_call2(
                    UINT32_C(0x00418304), descriptor, buffer);
            } else {
                const uint32_t args[3] = {
                    MEM32(UINT32_C(0x00919D7C)),
                    0U,
                    buffer
                };
                g_eax = hle_call_guest(
                    MEM32(UINT32_C(0x0041D100)), 3, args);
                RECOMP_FLAGS_IN();
            }
        } else {
            g_eax = saved_eax;
        }
    } else {
        g_eax = saved_eax;
    }

    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004153A3 forwards the two fixed startup parameters to sub_00419965. */
void sub_004153A3(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const uint32_t args[2] = {
        UINT32_C(0x00010000),
        UINT32_C(0x00030000)
    };

    RECOMP_ENTER(UINT32_C(0x004153A3));
    mach_enter();
    g_eax = hle_call_guest(UINT32_C(0x00419965), 2, args);
    RECOMP_FLAGS_IN();
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00415476: remove insignificant trailing zeros from a localized
 * fractional mantissa, preserving an optional exponent suffix.
 */
void sub_00415476(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415476));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t string = MEM32(entry_esp + 4U);
        const uint8_t separator = MEM8(UINT32_C(0x00424FB4));
        uint64_t cursor = string;
        int found_separator = 0;
        int valid = 1;

        g_edx = (g_edx & UINT32_C(0xFFFFFF00)) | separator;

        while (cursor <= UINT32_MAX &&
               stack_range((uint32_t)cursor, 1U)) {
            const uint8_t ch = MEM8((uint32_t)cursor);
            if (ch == 0U) break;
            if (ch == separator) {
                found_separator = 1;
                break;
            }
            ++cursor;
        }
        if (cursor > UINT32_MAX ||
            !stack_range((uint32_t)cursor, 1U)) {
            valid = 0;
        }

        if (valid && found_separator) {
            uint64_t suffix = cursor + 1U;
            uint64_t end = suffix;

            while (end <= UINT32_MAX &&
                   stack_range((uint32_t)end, 1U)) {
                const uint8_t ch = MEM8((uint32_t)end);
                if (ch == 0U || ch == (uint8_t)'e' ||
                    ch == (uint8_t)'E') {
                    break;
                }
                ++end;
            }
            if (end > UINT32_MAX ||
                !stack_range((uint32_t)end, 1U)) {
                valid = 0;
            }

            if (valid) {
                uint64_t destination = end;
                while (destination > suffix) {
                    const uint8_t previous =
                        MEM8((uint32_t)(destination - 1U));
                    if (previous != (uint8_t)'0') break;
                    --destination;
                }
                if (destination > (uint64_t)string &&
                    MEM8((uint32_t)(destination - 1U)) == separator) {
                    --destination;
                }

                /* Copy only the exponent/terminator suffix over the trimmed tail. */
                uint64_t source = end;
                for (;;) {
                    if (source > UINT32_MAX ||
                        destination > UINT32_MAX ||
                        !stack_range((uint32_t)source, 1U) ||
                        !stack_range((uint32_t)destination, 1U)) {
                        valid = 0;
                        break;
                    }
                    const uint8_t ch = MEM8((uint32_t)source);
                    MEM8((uint32_t)destination) = ch;
                    ++source;
                    ++destination;
                    if (ch == 0U) {
                        g_eax = (uint32_t)destination;
                        break;
                    }
                }
            }
        } else if (valid) {
            g_eax = (uint32_t)(cursor + 1U);
        }

        if (!valid) g_eax = 0U;
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004154C4: test whether a double is at least the CRT 2^33 cutoff. */
void sub_004154C4(void)
{
    const uint32_t entry_esp = g_esp;
    double value = 0.0;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004154C4));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t address = MEM32(entry_esp + 4U);
        if (stack_range(address, 8U)) {
            memcpy(&value, hle_ptr(address), sizeof value);
            /* An unordered x87 comparison follows the original JB path. */
            g_eax = value >= 8589934592.0 ? 1U : 0U;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00415797: guarded scientific-format wrapper. */
void sub_00415797(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415797));
    mach_enter();

    if (stack_range(entry_esp, 20U)) {
        const uint32_t args[4] = {
            MEM32(entry_esp + 4U), MEM32(entry_esp + 8U),
            MEM32(entry_esp + 12U), MEM32(entry_esp + 16U)
        };
        MEM8(UINT32_C(0x009187F4)) = 1U;
        g_eax = hle_call_guest(UINT32_C(0x0041551A), 4, args);
        RECOMP_FLAGS_IN();
        MEM8(UINT32_C(0x009187F4)) = 0U;
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004157BE: guarded fixed-format wrapper. */
void sub_004157BE(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004157BE));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t args[3] = {
            MEM32(entry_esp + 4U), MEM32(entry_esp + 8U),
            MEM32(entry_esp + 12U)
        };
        MEM8(UINT32_C(0x009187F4)) = 1U;
        g_eax = hle_call_guest(UINT32_C(0x0041561E), 3, args);
        RECOMP_FLAGS_IN();
        MEM8(UINT32_C(0x009187F4)) = 0U;
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004157E1: select the CRT numeric formatter from the conversion letter. */
void sub_004157E1(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004157E1));
    mach_enter();

    if (stack_range(entry_esp, 24U)) {
        const uint32_t value = MEM32(entry_esp + 4U);
        const uint32_t output = MEM32(entry_esp + 8U);
        const uint32_t format = MEM32(entry_esp + 12U);
        const uint32_t precision = MEM32(entry_esp + 16U);
        const uint32_t option = MEM32(entry_esp + 20U);

        if (format == (uint32_t)'e' || format == (uint32_t)'E') {
            const uint32_t args[4] = {value, output, precision, option};
            g_eax = hle_call_guest(UINT32_C(0x0041551A), 4, args);
        } else if (format == (uint32_t)'f') {
            const uint32_t args[3] = {value, output, precision};
            g_eax = hle_call_guest(UINT32_C(0x0041561E), 3, args);
        } else {
            const uint32_t args[4] = {value, output, precision, option};
            g_eax = hle_call_guest(UINT32_C(0x004156FC), 4, args);
        }
        RECOMP_FLAGS_IN();
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00415832: reserve a prefix by moving the existing string right. */
void sub_00415832(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415832));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t source = MEM32(entry_esp + 4U);
        const uint32_t shift = MEM32(entry_esp + 12U);

        if (shift != 0U) {
            const uint32_t length =
                spinwin_runtime_call1(UINT32_C(0x00416680), source);
            if (length < UINT32_MAX) {
                const uint32_t bytes = length + 1U;
                const uint64_t destination =
                    (uint64_t)source + (uint64_t)shift;
                if (destination <= UINT32_MAX &&
                    stack_range(source, bytes) &&
                    stack_range((uint32_t)destination, bytes)) {
                    const uint32_t args[3] = {
                        (uint32_t)destination, source, bytes
                    };
                    g_eax = hle_call_guest(
                        UINT32_C(0x00414320), 3, args);
                    RECOMP_FLAGS_IN();
                } else {
                    g_eax = 0U;
                }
            } else {
                g_eax = 0U;
            }
        }
    } else {
        g_eax = 0U;
    }

    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00415884: normal-termination wrapper with (mode, return) = (0, 0). */
void sub_00415884(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415884));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t args[3] = {
            MEM32(entry_esp + 4U), 0U, 0U
        };
        g_eax = hle_call_guest(UINT32_C(0x004158A6), 3, args);
        RECOMP_FLAGS_IN();
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00415895: reduced-cleanup termination wrapper with (mode, return) = (1, 0). */
void sub_00415895(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415895));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t args[3] = {
            MEM32(entry_esp + 4U), 1U, 0U
        };
        g_eax = hle_call_guest(UINT32_C(0x004158A6), 3, args);
        RECOMP_FLAGS_IN();
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



void sub_004158A6(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004158A6));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t exit_code = MEM32(entry_esp + 4U);
        const uint32_t mode = MEM32(entry_esp + 8U);
        const uint32_t return_to_caller = MEM32(entry_esp + 12U);

        g_edi = 1U;
        if (MEM32(UINT32_C(0x00918848)) == g_edi) {
            const uint32_t process =
                hle_call_guest(MEM32(SPINWIN_GET_CURRENT_PROCESS_IAT), 0,
                               NULL);
            RECOMP_FLAGS_IN();

            const uint32_t terminate_args[2] = {process, exit_code};
            g_eax = hle_call_guest(
                MEM32(SPINWIN_TERMINATE_PROCESS_IAT), 2, terminate_args);
            RECOMP_FLAGS_IN();
        }

        g_ebx = return_to_caller;
        MEM32(UINT32_C(0x00918844)) = 1U;
        MEM8(UINT32_C(0x00918840)) = (uint8_t)return_to_caller;

        if (mode == 0U) {
            const uint32_t callback_begin =
                MEM32(SPINWIN_RUNTIME_CALLBACK_BASE);

            if (callback_begin != 0U) {
                const uint32_t callback_end =
                    MEM32(SPINWIN_RUNTIME_CALLBACK_END);

                if (callback_end >= 4U) {
                    g_esi = callback_end - 4U;
                    while (g_esi >= callback_begin &&
                           stack_range(g_esi, 4U)) {
                        const uint32_t callback = MEM32(g_esi);
                        g_eax = callback;
                        if (callback != 0U) {
                            g_eax = spinwin_runtime_call0(callback);
                        }

                        if (g_esi - callback_begin < 4U) {
                            break;
                        }
                        g_esi -= 4U;
                    }
                }

                g_esi = saved_esi;
            }

            const uint32_t first_cleanup_table[2] = {
                UINT32_C(0x0041F04C), UINT32_C(0x0041F054)
            };
            g_eax = hle_call_guest(
                UINT32_C(0x0041593F), 2, first_cleanup_table);
            RECOMP_FLAGS_IN();
        }

        const uint32_t second_cleanup_table[2] = {
            UINT32_C(0x0041F058), UINT32_C(0x0041F060)
        };
        g_eax = hle_call_guest(
            UINT32_C(0x0041593F), 2, second_cleanup_table);
        RECOMP_FLAGS_IN();

        /* The native TEST EBX,EBX is the final flag producer on the
         * returning path. ExitProcess, when reached, supplies final flags. */
        _flag_a = return_to_caller;
        _flag_b = return_to_caller;
        _cf = 0U;
        _flag_k = FK_TEST;

        if (return_to_caller == 0U) {
            MEM32(UINT32_C(0x00918848)) = 1U;
            const uint32_t exit_args[1] = {exit_code};
            g_eax = hle_call_guest(
                MEM32(SPINWIN_EXIT_PROCESS_IAT), 1, exit_args);
            RECOMP_FLAGS_IN();
        }
    } else {
        g_eax = 0U;
    }

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00415857: run the optional CRT callback, then drain the two fixed
 * callback tables in their original order.
 */
void sub_00415857(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t optional_callback =
        MEM32(UINT32_C(0x00424CDC));
    const uint32_t first_table[2] = {
        UINT32_C(0x0041F034), UINT32_C(0x0041F048)
    };
    const uint32_t second_table[2] = {
        UINT32_C(0x0041F000), UINT32_C(0x0041F030)
    };
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415857));
    mach_enter();

    if (optional_callback != 0U) {
        g_eax = spinwin_runtime_call0(optional_callback);
        RECOMP_FLAGS_IN();
    }

    g_eax = hle_call_guest(UINT32_C(0x0041593F), 2, first_table);
    RECOMP_FLAGS_IN();
    g_eax = hle_call_guest(UINT32_C(0x0041593F), 2, second_table);
    RECOMP_FLAGS_IN();

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041593F: invoke non-null callbacks in the half-open DWORD table
 * [first, end), matching the CRT startup/cleanup callback walker.
 */
void sub_0041593F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041593F));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        uint64_t cursor = MEM32(entry_esp + 4U);
        const uint32_t end = MEM32(entry_esp + 8U);

        while (cursor < (uint64_t)end && cursor <= UINT32_MAX) {
            const uint32_t slot = (uint32_t)cursor;
            if (!stack_range(slot, 4U)) break;

            const uint32_t callback = MEM32(slot);
            g_eax = callback;
            if (callback != 0U) {
                g_eax = spinwin_runtime_call0(callback);
            }

            cursor += 4U;
        }
    }

    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00415959: return the runtime block's recorded usable size when the
 * pointer belongs to the private allocator; otherwise ask Win32 HeapSize.
 */
void sub_00415959(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415959));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t buffer = MEM32(entry_esp + 4U);
        const uint32_t descriptor =
            spinwin_runtime_call1(UINT32_C(0x004182D9), buffer);

        if (descriptor != 0U) {
            if (buffer >= 4U && stack_range(buffer - 4U, 4U)) {
                const uint32_t recorded = MEM32(buffer - 4U);
                _flag_a = recorded;
                _flag_b = 9U;
                _cf = (uint32_t)(recorded < 9U);
                _flag_k = FK_CMP;
                g_eax = recorded - 9U;
            } else {
                g_eax = 0U;
            }
        } else {
            const uint32_t args[3] = {
                MEM32(UINT32_C(0x00919D7C)),
                0U,
                buffer
            };
            g_eax = hle_call_guest(
                MEM32(UINT32_C(0x0041D0AC)), 3, args);
            RECOMP_FLAGS_IN();
        }
    } else {
        g_eax = 0U;
    }

    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00415982: CRT character output with buffered and unbuffered paths.
 *
 * The stream record uses ptr/count/base/flags/fd at offsets 0/4/8/0xC/0x10
 * and the buffer capacity at 0x18. Pending bytes are flushed before the new
 * character is stored at base, matching the original write-then-refill path.
 */
void sub_00415982(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415982));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t character_address = entry_esp + 4U;
        const uint32_t character = MEM8(character_address);
        const uint32_t stream = MEM32(entry_esp + 8U);

        if (stack_range(stream, 0x1CU)) {
            uint32_t flags = MEM32(stream + 0x0CU);
            const uint32_t descriptor = MEM32(stream + 0x10U);
            int rejected = (flags & 0x82U) == 0U ||
                           (flags & 0x40U) != 0U;

            if (!rejected && (flags & 1U) != 0U) {
                MEM32(stream + 4U) = 0U;
                if ((flags & 0x10U) != 0U) {
                    MEM32(stream) = MEM32(stream + 8U);
                    flags &= ~1U;
                    MEM32(stream + 0x0CU) = flags;
                } else {
                    rejected = 1;
                }
            }

            if (rejected) {
                flags = MEM32(stream + 0x0CU) | 0x20U;
                MEM32(stream + 0x0CU) = flags;
            } else {
                flags = MEM32(stream + 0x0CU);
                MEM32(stream + 4U) = 0U;
                flags = (flags & ~0x10U) | 2U;
                MEM32(stream + 0x0CU) = flags;

                if ((flags & 0x10CU) == 0U) {
                    if (stream == UINT32_C(0x00425220)) {
                        if (spinwin_runtime_call1(
                                UINT32_C(0x0041A29E), descriptor) == 0U) {
                            (void)spinwin_runtime_call1(
                                UINT32_C(0x0041A25A), stream);
                        }
                    } else {
                        (void)spinwin_runtime_call1(
                            UINT32_C(0x0041A25A), stream);
                    }
                }

                int write_failed = 0;
                if ((flags & 0x108U) != 0U) {
                    const uint32_t base = MEM32(stream + 8U);
                    const uint32_t pointer = MEM32(stream);
                    const uint32_t pending = pointer - base;
                    uint32_t written = 0U;

                    MEM32(stream) = base + 1U;
                    MEM32(stream + 4U) = MEM32(stream + 0x18U) - 1U;

                    if ((int32_t)pending > 0) {
                        const uint32_t args[3] = {
                            descriptor, base, pending
                        };
                        written = hle_call_guest(
                            UINT32_C(0x00417EA5), 3, args);
                        RECOMP_FLAGS_IN();
                    } else {
                        uint32_t descriptor_record = 0U;
                        if (descriptor == UINT32_MAX) {
                            descriptor_record = UINT32_C(0x00424F18);
                        } else {
                            const uint32_t slot =
                                UINT32_C(0x00919C60) +
                                ((descriptor >> 5U) * 4U);
                            if (stack_range(slot, 4U)) {
                                descriptor_record = MEM32(slot) +
                                    ((descriptor & 0x1FU) * 8U);
                            }
                        }

                        if (stack_range(descriptor_record + 4U, 1U) &&
                            (MEM8(descriptor_record + 4U) & 0x20U) != 0U) {
                            const uint32_t mode_args[3] = {
                                descriptor, 0U, 2U
                            };
                            (void)hle_call_guest(
                                UINT32_C(0x00418052), 3, mode_args);
                            RECOMP_FLAGS_IN();
                        }
                    }

                    if (stack_range(base, 1U)) {
                        MEM8(base) = (uint8_t)character;
                    } else {
                        write_failed = 1;
                    }
                    if (written != pending) write_failed = 1;
                } else {
                    const uint32_t args[3] = {
                        descriptor, character_address, 1U
                    };
                    const uint32_t written = hle_call_guest(
                        UINT32_C(0x00417EA5), 3, args);
                    RECOMP_FLAGS_IN();
                    if (written != 1U) write_failed = 1;
                }

                if (write_failed) {
                    flags = MEM32(stream + 0x0CU) | 0x20U;
                    MEM32(stream + 0x0CU) = flags;
                } else {
                    result = character & 0xFFU;
                }
            }

            if (rejected || result == UINT32_MAX) {
                result = UINT32_MAX;
            }
        }
    }

    g_eax = result;
    g_ebp = saved_ebp;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;

    _flag_a = result;
    _flag_b = result;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


#define SPINWIN_PRINTF_FLAG_LEFT  UINT32_C(0x01)
#define SPINWIN_PRINTF_FLAG_PLUS  UINT32_C(0x02)
#define SPINWIN_PRINTF_FLAG_SPACE UINT32_C(0x04)
#define SPINWIN_PRINTF_FLAG_ALT   UINT32_C(0x08)
#define SPINWIN_PRINTF_FLAG_ZERO  UINT32_C(0x10)
#define SPINWIN_PRINTF_BUFFER_SIZE 4096U
#define SPINWIN_PRINTF_FORMAT_LIMIT UINT32_C(0x10000)
#define SPINWIN_PRINTF_FIELD_LIMIT 3000

static int spinwin_printf_fetch(uint32_t va_slot, uint32_t bytes,
                                uint64_t *value)
{
    if (value == NULL || !stack_range(va_slot, 4U) ||
        (bytes != 2U && bytes != 4U && bytes != 8U))
        return 0;

    const uint32_t cursor = MEM32(va_slot);
    if (!stack_range(cursor, bytes) || cursor > UINT32_MAX - bytes)
        return 0;

    uint64_t result = 0U;
    memcpy(&result, hle_ptr(cursor), bytes);
    MEM32(va_slot) = cursor + bytes;
    g_ecx = cursor + bytes;
    *value = result;
    return 1;
}

static int spinwin_printf_emit(uint32_t stream, uint32_t count_slot,
                               const char *bytes, size_t length)
{
    if (bytes == NULL || !stack_range(count_slot, 4U))
        return 0;

    for (size_t i = 0U; i < length; ++i) {
        if (MEM32(count_slot) == UINT32_MAX)
            return 0;

        const uint32_t args[3] = {
            (uint32_t)(uint8_t)bytes[i], stream, count_slot
        };
        const uint32_t result = hle_call_guest(
            UINT32_C(0x004161D8), 3, args);
        if (result == UINT32_MAX || MEM32(count_slot) == UINT32_MAX)
            return 0;
    }
    return 1;
}

static int spinwin_printf_make_spec(char *spec, size_t capacity,
                                    uint32_t flags, int width,
                                    int precision, const char *length,
                                    char conversion)
{
    if (spec == NULL || capacity < 4U)
        return 0;

    size_t used = 0U;
    spec[used++] = '%';

    const char flag_chars[] = "-+ #0";
    const uint32_t flag_bits[] = {
        SPINWIN_PRINTF_FLAG_LEFT, SPINWIN_PRINTF_FLAG_PLUS,
        SPINWIN_PRINTF_FLAG_SPACE, SPINWIN_PRINTF_FLAG_ALT,
        SPINWIN_PRINTF_FLAG_ZERO
    };
    for (size_t i = 0U; i < sizeof flag_chars - 1U; ++i) {
        if ((flags & flag_bits[i]) != 0U) {
            if (used + 2U >= capacity)
                return 0;
            spec[used++] = flag_chars[i];
        }
    }

    char number[24];
    if (width > 0) {
        const int n = snprintf(number, sizeof number, "%d", width);
        if (n <= 0 || used + (size_t)n + 2U >= capacity)
            return 0;
        memcpy(spec + used, number, (size_t)n);
        used += (size_t)n;
    }
    if (precision >= 0) {
        const int n = snprintf(number, sizeof number, "%d", precision);
        if (n < 0 || used + (size_t)n + 3U >= capacity)
            return 0;
        spec[used++] = '.';
        if (n != 0) {
            memcpy(spec + used, number, (size_t)n);
            used += (size_t)n;
        }
    }
    if (length != NULL && length[0] != '\0') {
        const size_t n = strlen(length);
        if (used + n + 2U >= capacity)
            return 0;
        memcpy(spec + used, length, n);
        used += n;
    }

    if (used + 2U > capacity)
        return 0;
    spec[used++] = conversion;
    spec[used] = '\0';
    return 1;
}

static int spinwin_printf_copy_guest_string(uint32_t source,
                                            int precision,
                                            char *output,
                                            size_t capacity,
                                            size_t *length)
{
    if (output == NULL || capacity == 0U || length == NULL)
        return 0;

    if (source == 0U) {
        static const char null_text[] = "(null)";
        const size_t n = sizeof null_text - 1U;
        const size_t take = precision >= 0 && (size_t)precision < n
            ? (size_t)precision : n;
        if (take >= capacity)
            return 0;
        memcpy(output, null_text, take);
        output[take] = '\0';
        *length = take;
        return 1;
    }

    const size_t limit = precision >= 0
        ? (size_t)precision : capacity - 1U;
    size_t count = 0U;
    while (count < limit && count + 1U < capacity) {
        const uint64_t address = (uint64_t)source + count;
        if (address > UINT32_MAX ||
            !stack_range((uint32_t)address, 1U))
            return 0;
        const uint8_t ch = MEM8((uint32_t)address);
        if (ch == 0U)
            break;
        output[count++] = (char)ch;
    }
    output[count] = '\0';
    *length = count;
    return 1;
}

static int spinwin_printf_copy_utf16(uint32_t source,
                                     int precision,
                                     uint32_t scratch,
                                     char *output,
                                     size_t capacity,
                                     size_t *length)
{
    if (output == NULL || capacity == 0U || length == NULL ||
        !stack_range(scratch, 4U))
        return 0;

    if (source == 0U) {
        static const char null_text[] = "(null)";
        const size_t n = sizeof null_text - 1U;
        const size_t take = precision >= 0 && (size_t)precision < n
            ? (size_t)precision : n;
        if (take >= capacity)
            return 0;
        memcpy(output, null_text, take);
        output[take] = '\0';
        *length = take;
        return 1;
    }

    size_t written = 0U;
    const size_t limit = precision >= 0
        ? (size_t)precision : capacity - 1U;
    for (size_t i = 0U; i < limit && written + 4U < capacity; ++i) {
        const uint64_t address = (uint64_t)source + i * 2U;
        if (address > UINT32_MAX ||
            !stack_range((uint32_t)address, 2U))
            return 0;
        const uint16_t code_unit = MEM16((uint32_t)address);
        if (code_unit == 0U)
            break;

        MEM32(scratch) = 0U;
        const uint32_t args[2] = {scratch, code_unit};
        const uint32_t converted = hle_call_guest(
            UINT32_C(0x0041A37D), 2, args);
        if (converted == 0U || converted == UINT32_MAX ||
            converted > 4U || written + converted >= capacity)
            return 0;

        for (uint32_t j = 0U; j < converted; ++j)
            output[written++] = (char)MEM8(scratch + j);
    }

    output[written] = '\0';
    *length = written;
    return 1;
}

/* sub_00415A97: CRT variadic formatted-output parser. */
void sub_00415A97(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;

    RECOMP_ENTER(UINT32_C(0x00415A97));
    mach_enter();

    if (entry_esp >= UINT32_C(0x258) &&
        stack_range(entry_esp, 16U)) {
        const uint32_t frame_ebp = entry_esp - 4U;
        const uint32_t frame_bottom = entry_esp - UINT32_C(0x258);
        const uint32_t conversion_buffer = frame_ebp - UINT32_C(0x248);
        const uint32_t count_slot = frame_ebp - UINT32_C(0x14);
        const uint32_t wide_scratch = frame_ebp - UINT32_C(0x28);
        const uint32_t float_record = frame_ebp - UINT32_C(0x48);
        const uint32_t stream = MEM32(entry_esp + 4U);
        const uint32_t format = MEM32(entry_esp + 8U);
        const uint32_t va_slot = entry_esp + 12U;

        if (stack_range(frame_bottom, 0x258U) &&
            stack_range(conversion_buffer, 0x200U) &&
            stack_range(count_slot, 4U) &&
            stack_range(wide_scratch, 4U) &&
            stack_range(float_record, 8U) &&
            stack_range(format, 1U) &&
            stack_range(va_slot, 4U)) {
            char host_buffer[SPINWIN_PRINTF_BUFFER_SIZE];
            char spec[64];
            uint32_t cursor = format;
            uint32_t format_bytes = 0U;
            size_t text_length = 0U;
            int failed = 0;

            g_ebp = frame_ebp;
            g_esp = frame_bottom;
            g_ebx = 0U;
            g_esi = 0U;
            g_edi = format;
            MEM32(count_slot) = 0U;
            memset(hle_ptr(conversion_buffer), 0, 0x200U);

            while (!failed && format_bytes < SPINWIN_PRINTF_FORMAT_LIMIT) {
                if (!stack_range(cursor, 1U)) {
                    failed = 1;
                    break;
                }

                const char ch = (char)MEM8(cursor++);
                ++format_bytes;
                if (ch == '\0')
                    break;

                if (ch != '%') {
                    host_buffer[0] = ch;
                    if (!spinwin_printf_emit(stream, count_slot,
                                             host_buffer, 1U))
                        failed = 1;
                    continue;
                }

                if (format_bytes >= SPINWIN_PRINTF_FORMAT_LIMIT ||
                    !stack_range(cursor, 1U)) {
                    failed = 1;
                    break;
                }

                char conversion = (char)MEM8(cursor++);
                ++format_bytes;
                if (conversion == '\0') {
                    host_buffer[0] = '%';
                    if (!spinwin_printf_emit(stream, count_slot,
                                             host_buffer, 1U))
                        failed = 1;
                    break;
                }

                uint32_t flags = 0U;
                int width = 0;
                int precision = -1;
                int wide = 0;
                int is_i64 = 0;
                int is_short = 0;
                int is_long = 0;

                for (;;) {
                    if (conversion == '-') flags |= SPINWIN_PRINTF_FLAG_LEFT;
                    else if (conversion == '+') flags |= SPINWIN_PRINTF_FLAG_PLUS;
                    else if (conversion == ' ') flags |= SPINWIN_PRINTF_FLAG_SPACE;
                    else if (conversion == '#') flags |= SPINWIN_PRINTF_FLAG_ALT;
                    else if (conversion == '0') flags |= SPINWIN_PRINTF_FLAG_ZERO;
                    else if (conversion == '\'') { /* locale grouping flag */ }
                    else break;

                    if (format_bytes >= SPINWIN_PRINTF_FORMAT_LIMIT ||
                        !stack_range(cursor, 1U)) {
                        failed = 1;
                        break;
                    }
                    conversion = (char)MEM8(cursor++);
                    ++format_bytes;
                }
                if (failed)
                    break;

                if (conversion == '*') {
                    uint64_t value = 0U;
                    if (!spinwin_printf_fetch(va_slot, 4U, &value)) {
                        failed = 1;
                        break;
                    }
                    int32_t requested = (int32_t)(uint32_t)value;
                    if (requested < 0) {
                        flags |= SPINWIN_PRINTF_FLAG_LEFT;
                        requested = requested == INT32_MIN
                            ? SPINWIN_PRINTF_FIELD_LIMIT : -requested;
                    }
                    width = requested;
                    if (!stack_range(cursor, 1U)) {
                        failed = 1;
                        break;
                    }
                    conversion = (char)MEM8(cursor++);
                    ++format_bytes;
                } else {
                    while (conversion >= '0' && conversion <= '9') {
                        if (width < SPINWIN_PRINTF_FIELD_LIMIT)
                            width = width * 10 + (conversion - '0');
                        if (width > SPINWIN_PRINTF_FIELD_LIMIT)
                            width = SPINWIN_PRINTF_FIELD_LIMIT;
                        if (!stack_range(cursor, 1U)) {
                            failed = 1;
                            break;
                        }
                        conversion = (char)MEM8(cursor++);
                        ++format_bytes;
                    }
                }
                if (failed)
                    break;

                if (conversion == '.') {
                    precision = 0;
                    if (!stack_range(cursor, 1U)) {
                        failed = 1;
                        break;
                    }
                    conversion = (char)MEM8(cursor++);
                    ++format_bytes;
                    if (conversion == '*') {
                        uint64_t value = 0U;
                        if (!spinwin_printf_fetch(va_slot, 4U, &value)) {
                            failed = 1;
                            break;
                        }
                        const int32_t requested = (int32_t)(uint32_t)value;
                        precision = requested < 0 ? -1 : requested;
                        if (!stack_range(cursor, 1U)) {
                            failed = 1;
                            break;
                        }
                        conversion = (char)MEM8(cursor++);
                        ++format_bytes;
                    } else {
                        while (conversion >= '0' && conversion <= '9') {
                            if (precision < SPINWIN_PRINTF_FIELD_LIMIT)
                                precision = precision * 10 +
                                    (conversion - '0');
                            if (precision > SPINWIN_PRINTF_FIELD_LIMIT)
                                precision = SPINWIN_PRINTF_FIELD_LIMIT;
                            if (!stack_range(cursor, 1U)) {
                                failed = 1;
                                break;
                            }
                            conversion = (char)MEM8(cursor++);
                            ++format_bytes;
                        }
                    }
                }
                if (failed)
                    break;

                if (conversion == 'h') {
                    is_short = 1;
                    if (stack_range(cursor, 1U) && MEM8(cursor) == 'h') {
                        is_short = 1;
                        ++cursor;
                        ++format_bytes;
                    }
                    if (!stack_range(cursor, 1U)) {
                        failed = 1;
                        break;
                    }
                    conversion = (char)MEM8(cursor++);
                    ++format_bytes;
                } else if (conversion == 'l') {
                    is_long = 1;
                    if (stack_range(cursor, 1U) && MEM8(cursor) == 'l') {
                        is_i64 = 1;
                        ++cursor;
                        ++format_bytes;
                    }
                    if (!stack_range(cursor, 1U)) {
                        failed = 1;
                        break;
                    }
                    conversion = (char)MEM8(cursor++);
                    ++format_bytes;
                } else if (conversion == 'I') {
                    if (stack_range(cursor, 2U) &&
                        MEM8(cursor) == '6' && MEM8(cursor + 1U) == '4') {
                        is_i64 = 1;
                        is_long = 1;
                        cursor += 2U;
                        format_bytes += 2U;
                    } else {
                        is_long = 1;
                    }
                    if (!stack_range(cursor, 1U)) {
                        failed = 1;
                        break;
                    }
                    conversion = (char)MEM8(cursor++);
                    ++format_bytes;
                } else if (conversion == 'w') {
                    wide = 1;
                    if (!stack_range(cursor, 1U)) {
                        failed = 1;
                        break;
                    }
                    conversion = (char)MEM8(cursor++);
                    ++format_bytes;
                }

                if (conversion == '%') {
                    host_buffer[0] = '%';
                    if (!spinwin_printf_emit(stream, count_slot,
                                             host_buffer, 1U))
                        failed = 1;
                    continue;
                }

                if (conversion == 'n') {
                    uint64_t destination = 0U;
                    if (!spinwin_printf_fetch(va_slot, 4U, &destination) ||
                        !stack_range((uint32_t)destination,
                                     is_i64 ? 8U : (is_short ? 2U : 4U))) {
                        failed = 1;
                        break;
                    }
                    const uint32_t written = MEM32(count_slot);
                    if (is_i64) {
                        memcpy(hle_ptr((uint32_t)destination), &written, sizeof written);
                    } else if (is_short) {
                        MEM16((uint32_t)destination) = (uint16_t)written;
                    } else {
                        MEM32((uint32_t)destination) = written;
                    }
                    continue;
                }

                if (conversion == 's' || conversion == 'S') {
                    uint64_t pointer_value = 0U;
                    if (!spinwin_printf_fetch(va_slot, 4U, &pointer_value)) {
                        failed = 1;
                        break;
                    }
                    const uint32_t pointer = (uint32_t)pointer_value;
                    const int use_wide = (wide || is_long ||
                        conversion == 'S') && !is_short;
                    size_t text_length = 0U;
                    int copied = use_wide
                        ? spinwin_printf_copy_utf16(
                            pointer, precision, wide_scratch,
                            host_buffer, sizeof host_buffer, &text_length)
                        : spinwin_printf_copy_guest_string(
                            pointer, precision, host_buffer,
                            sizeof host_buffer, &text_length);
                    if (!copied ||
                        !spinwin_printf_make_spec(spec, sizeof spec,
                            flags, width, -1, "", 's')) {
                        failed = 1;
                        break;
                    }
                    char formatted[SPINWIN_PRINTF_BUFFER_SIZE];
                    const int n = snprintf(formatted, sizeof formatted,
                                            spec, host_buffer);
                    if (n < 0) {
                        failed = 1;
                        break;
                    }
                    const size_t output_length =
                        (size_t)n < sizeof formatted
                            ? (size_t)n : sizeof formatted - 1U;
                    if (!spinwin_printf_emit(stream, count_slot,
                                             formatted, output_length))
                        failed = 1;
                    continue;
                }

                if (conversion == 'Z') {
                    uint64_t descriptor_value = 0U;
                    if (!spinwin_printf_fetch(va_slot, 4U,
                                              &descriptor_value)) {
                        failed = 1;
                        break;
                    }
                    const uint32_t descriptor = (uint32_t)descriptor_value;
                    size_t text_length = 0U;
                    if (descriptor == 0U) {
                        memcpy(host_buffer, "(null)", 7U);
                        text_length = 6U;
                    } else if (!stack_range(descriptor, 8U)) {
                        failed = 1;
                        break;
                    } else {
                        const uint32_t byte_length = MEM16(descriptor);
                        const uint32_t text_pointer = MEM32(descriptor + 4U);
                        const int use_wide = wide || is_long;
                        if (use_wide) {
                            const int chars = (int)(byte_length / 2U);
                            if (!spinwin_printf_copy_utf16(
                                    text_pointer, chars, wide_scratch,
                                    host_buffer, sizeof host_buffer,
                                    &text_length)) {
                                failed = 1;
                                break;
                            }
                        } else {
                            if (byte_length >= sizeof host_buffer)
                                text_length = sizeof host_buffer - 1U;
                            else
                                text_length = byte_length;
                            if (text_pointer != 0U &&
                                !stack_range(text_pointer,
                                             (uint32_t)text_length)) {
                                failed = 1;
                                break;
                            }
                            if (text_pointer == 0U) {
                                memcpy(host_buffer, "(null)", 7U);
                                text_length = 6U;
                            } else {
                                memcpy(host_buffer, hle_ptr(text_pointer),
                                       text_length);
                                host_buffer[text_length] = '\0';
                            }
                        }
                    }

                    const size_t padding = width > 0 &&
                        (size_t)width > text_length
                            ? (size_t)width - text_length : 0U;
                    if ((flags & SPINWIN_PRINTF_FLAG_LEFT) == 0U) {
                        for (size_t i = 0U; i < padding; ++i) {
                            if (!spinwin_printf_emit(stream, count_slot,
                                                     " ", 1U)) {
                                failed = 1;
                                break;
                            }
                        }
                    }
                    if (!failed && !spinwin_printf_emit(
                            stream, count_slot, host_buffer, text_length))
                        failed = 1;
                    if (!failed &&
                        (flags & SPINWIN_PRINTF_FLAG_LEFT) != 0U) {
                        for (size_t i = 0U; i < padding; ++i) {
                            if (!spinwin_printf_emit(stream, count_slot,
                                                     " ", 1U)) {
                                failed = 1;
                                break;
                            }
                        }
                    }
                    continue;
                }

                if (conversion == 'c' || conversion == 'C') {
                    uint64_t character_value = 0U;
                    const uint32_t bytes = (wide || is_long ||
                        conversion == 'C') && !is_short ? 2U : 4U;
                    if (!spinwin_printf_fetch(va_slot, bytes,
                                              &character_value)) {
                        failed = 1;
                        break;
                    }
                    size_t text_length = 0U;
                    if (bytes == 2U) {
                        MEM32(wide_scratch) = 0U;
                        const uint32_t args[2] = {
                            wide_scratch, (uint32_t)character_value
                        };
                        const uint32_t converted = hle_call_guest(
                            UINT32_C(0x0041A37D), 2, args);
                        RECOMP_FLAGS_IN();
                        if (converted == 0U || converted == UINT32_MAX ||
                            converted > 4U) {
                            failed = 1;
                            break;
                        }
                        for (uint32_t i = 0U; i < converted; ++i)
                            host_buffer[text_length++] =
                                (char)MEM8(wide_scratch + i);
                    } else {
                        host_buffer[text_length++] =
                            (char)(uint8_t)character_value;
                    }
                    host_buffer[text_length] = '\0';
                    if (!spinwin_printf_make_spec(spec, sizeof spec,
                            flags, width, -1, "", 's')) {
                        failed = 1;
                        break;
                    }
                    char formatted[SPINWIN_PRINTF_BUFFER_SIZE];
                    const int n = snprintf(formatted, sizeof formatted,
                                            spec, host_buffer);
                    if (n < 0) {
                        failed = 1;
                        break;
                    }
                    const size_t output_length =
                        (size_t)n < sizeof formatted
                            ? (size_t)n : sizeof formatted - 1U;
                    if (!spinwin_printf_emit(stream, count_slot,
                                             formatted, output_length))
                        failed = 1;
                    continue;
                }

                if (conversion == 'e' || conversion == 'E' ||
                    conversion == 'f' || conversion == 'F' ||
                    conversion == 'g' || conversion == 'G') {
                    uint64_t bits = 0U;
                    if (!spinwin_printf_fetch(va_slot, 8U, &bits)) {
                        failed = 1;
                        break;
                    }
                    const uint32_t float_target =
                        MEM32(UINT32_C(0x00424D18));
                    size_t text_length = 0U;
                    if (float_target != 0U) {
                        MEM32(float_record) = (uint32_t)bits;
                        MEM32(float_record + 4U) =
                            (uint32_t)(bits >> 32U);
                        const uint32_t args[5] = {
                            float_record, conversion_buffer,
                            (uint32_t)(uint8_t)conversion,
                            (uint32_t)precision, 0U
                        };
                        (void)hle_call_guest(float_target, 5, args);
                        RECOMP_FLAGS_IN();
                        if (conversion == 'g' || conversion == 'G') {
                            const uint32_t general_target =
                                MEM32(UINT32_C(0x00424D1C));
                            if (general_target != 0U) {
                                const uint32_t trim_args[1] = {
                                    conversion_buffer
                                };
                                (void)hle_call_guest(
                                    general_target, 1, trim_args);
                                RECOMP_FLAGS_IN();
                            }
                        }
                        size_t n = 0U;
                        while (n + 1U < sizeof host_buffer &&
                               stack_range(conversion_buffer + (uint32_t)n,
                                           1U) &&
                               MEM8(conversion_buffer + (uint32_t)n) != 0U) {
                            host_buffer[n] =
                                (char)MEM8(conversion_buffer + (uint32_t)n);
                            ++n;
                        }
                        host_buffer[n] = '\0';
                        text_length = n;
                    } else {
                        if (!spinwin_printf_make_spec(spec, sizeof spec,
                                flags, width, precision, "", conversion)) {
                            failed = 1;
                            break;
                        }
                        double number;
                        memcpy(&number, &bits, sizeof number);
                        const int n = snprintf(host_buffer,
                            sizeof host_buffer, spec, number);
                        if (n < 0) {
                            failed = 1;
                            break;
                        }
                        text_length = (size_t)n < sizeof host_buffer
                            ? (size_t)n : sizeof host_buffer - 1U;
                    }
                    if (float_target != 0U) {
                        const size_t n = strlen(host_buffer);
                        if (!spinwin_printf_emit(stream, count_slot,
                                                 host_buffer, n))
                            failed = 1;
                    } else if (!spinwin_printf_emit(stream, count_slot,
                                                    host_buffer, text_length)) {
                        failed = 1;
                    }
                    continue;
                }

                if (conversion == 'd' || conversion == 'i' ||
                    conversion == 'u' || conversion == 'o' ||
                    conversion == 'x' || conversion == 'X' ||
                    conversion == 'p') {
                    uint64_t value = 0U;
                    const int signed_conversion =
                        conversion == 'd' || conversion == 'i';
                    const uint32_t bytes = is_i64 ? 8U : 4U;
                    if (!spinwin_printf_fetch(va_slot, bytes, &value)) {
                        failed = 1;
                        break;
                    }

                    if (conversion == 'p') {
                        flags |= SPINWIN_PRINTF_FLAG_ALT;
                        if (precision < 0)
                            precision = 8;
                        if (!spinwin_printf_make_spec(spec, sizeof spec,
                                flags, width, precision, "", 'x')) {
                            failed = 1;
                            break;
                        }
                        const int n = snprintf(host_buffer,
                            sizeof host_buffer, spec, (unsigned int)value);
                        if (n < 0) {
                            failed = 1;
                            break;
                        }
                        text_length = (size_t)n < sizeof host_buffer
                            ? (size_t)n : sizeof host_buffer - 1U;
                    } else if (signed_conversion) {
                        if (is_short)
                            value = (uint64_t)(int64_t)(int16_t)value;
                        if (!spinwin_printf_make_spec(spec, sizeof spec,
                                flags, width, precision,
                                is_i64 ? "ll" : "", conversion)) {
                            failed = 1;
                            break;
                        }
                        const int n = is_i64
                            ? snprintf(host_buffer, sizeof host_buffer,
                                       spec, (long long)(int64_t)value)
                            : snprintf(host_buffer, sizeof host_buffer,
                                       spec, (int)(int32_t)value);
                        if (n < 0) {
                            failed = 1;
                            break;
                        }
                        text_length = (size_t)n < sizeof host_buffer
                            ? (size_t)n : sizeof host_buffer - 1U;
                    } else {
                        if (is_short)
                            value = (uint16_t)value;
                        if (!spinwin_printf_make_spec(spec, sizeof spec,
                                flags, width, precision,
                                is_i64 ? "ll" : "", conversion)) {
                            failed = 1;
                            break;
                        }
                        const int n = is_i64
                            ? snprintf(host_buffer, sizeof host_buffer,
                                       spec, (unsigned long long)value)
                            : snprintf(host_buffer, sizeof host_buffer,
                                       spec, (unsigned int)value);
                        if (n < 0) {
                            failed = 1;
                            break;
                        }
                        text_length = (size_t)n < sizeof host_buffer
                            ? (size_t)n : sizeof host_buffer - 1U;
                    }

                    if (!spinwin_printf_emit(stream, count_slot,
                                             host_buffer, text_length))
                        failed = 1;
                    continue;
                }

                /* Unsupported conversion letters are copied literally. */
                host_buffer[0] = '%';
                host_buffer[1] = conversion;
                if (!spinwin_printf_emit(stream, count_slot,
                                         host_buffer, 2U))
                    failed = 1;
            }

            if (format_bytes >= SPINWIN_PRINTF_FORMAT_LIMIT)
                failed = 1;
            result = failed ? UINT32_MAX : MEM32(count_slot);
            if (MEM32(count_slot) == UINT32_MAX)
                result = UINT32_MAX;
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;

    _flag_a = result;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004161B0: shared formatter epilogue. The current stack pointer addresses
 * the saved EDI/ESI/EBX triplet; LEAVE then restores EBP and RET discards the
 * enclosing formatter's return address. The formatter result is [EBP-0x14].
 */
void sub_004161B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004161B0));
    mach_enter();

    if (stack_range(entry_esp, 12U) &&
        frame_ebp >= 0x14U &&
        stack_range(frame_ebp - 0x14U, 4U) &&
        stack_range(frame_ebp, 8U)) {
        const uint32_t result = MEM32(frame_ebp - 0x14U);
        const uint32_t restored_edi = MEM32(entry_esp);
        const uint32_t restored_esi = MEM32(entry_esp + 4U);
        const uint32_t restored_ebx = MEM32(entry_esp + 8U);
        const uint32_t restored_ebp = MEM32(frame_ebp);

        g_eax = result;
        g_edi = restored_edi;
        g_esi = restored_esi;
        g_ebx = restored_ebx;
        g_ebp = restored_ebp;
        g_esp = frame_ebp + 8U;
    } else {
        g_eax = UINT32_MAX;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041641F: walk the CRT FILE pointer table and close or flush streams.
 *
 * Mode 1 closes every live stream and returns the number whose close helper
 * did not report EOF. Mode 0 flushes only streams with the write flag and
 * returns -1 if any selected stream fails. The table limit is the CRT's
 * current stream capacity, not the number of non-null entries.
 */
void sub_0041641F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t mode = 0U;
    uint32_t close_count = 0U;
    uint32_t flush_error = 0U;

    RECOMP_ENTER(UINT32_C(0x0041641F));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        mode = MEM32(entry_esp + 4U);
        const uint32_t capacity = MEM32(UINT32_C(0x00919C40));
        const uint32_t table = MEM32(UINT32_C(0x00918C28));

        for (uint32_t index = 0U; index < capacity; ++index) {
            const uint64_t slot_address =
                (uint64_t)table + (uint64_t)index * 4U;
            if (table == 0U || slot_address > UINT32_MAX ||
                !stack_range((uint32_t)slot_address, 4U))
                break;

            const uint32_t stream = MEM32((uint32_t)slot_address);
            if (stream == 0U || !stack_range(stream, 16U))
                continue;

            const uint32_t flags = MEM32(stream + 0x0CU);
            if ((flags & UINT32_C(0x83)) == 0U)
                continue;

            if (mode == 1U) {
                const uint32_t close_result =
                    spinwin_runtime_call1(UINT32_C(0x0041637F), stream);
                RECOMP_FLAGS_IN();

                if (close_result != UINT32_MAX)
                    ++close_count;
            } else if (mode == 0U &&
                       (flags & UINT32_C(0x02)) != 0U) {
                const uint32_t flush_result =
                    spinwin_runtime_call1(UINT32_C(0x0041637F), stream);
                RECOMP_FLAGS_IN();

                /* Native OR EDI,EAX runs only when the result equals -1. */
                if (flush_result == UINT32_MAX)
                    flush_error |= flush_result;
            }
        }
    }

    g_eax = mode == 1U ? close_count : flush_error;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;

    /* The last native instruction that sets flags is CMP mode, 1. */
    _flag_a = mode;
    _flag_b = 1U;
    _cf = (uint32_t)(mode < 1U);
    _flag_k = FK_CMP;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_004165FC: acquire and initialize one CRT FILE record.
 *
 * Walk the FILE pointer table from index zero. Entries whose flag byte has
 * any of bits 0, 1, or 7 set are already occupied. A null table slot is
 * filled by allocating one 0x20-byte record; that new record is then
 * initialized through the same field-reset path as a reused free record.
 */
void sub_004165FC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t capacity = 0U;
    uint32_t table = 0U;
    uint32_t selected = 0U;
    uint32_t index = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int stack_ready = entry_esp >= 16U &&
                      stack_range(entry_esp - 16U, 20U);

    RECOMP_ENTER(UINT32_C(0x004165FC));
    mach_enter();

    if (stack_ready) {
        /* Native push order: EBX, EBP, ESI, EDI. */
        MEM32(entry_esp - 4U) = saved_ebx;
        MEM32(entry_esp - 8U) = saved_ebp;
        MEM32(entry_esp - 12U) = saved_esi;
        MEM32(entry_esp - 16U) = saved_edi;
        g_esp = entry_esp - 16U;
    }

    capacity = MEM32(UINT32_C(0x00919C40));
    table = MEM32(UINT32_C(0x00918C28));
    g_edx = capacity;
    g_ebp = 0U;
    g_esi = 0U;
    g_eax = 0U;

    /* Native CMP EDX,0 / JLE: an empty or negative signed capacity returns. */
    _flag_a = capacity;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_CMP;

    if ((int32_t)capacity > 0 && table != 0U) {
        for (index = 0U; (int32_t)index < (int32_t)capacity; ++index) {
            const uint64_t slot64 =
                (uint64_t)table + (uint64_t)index * 4U;
            uint32_t stream;

            if (slot64 > UINT32_MAX ||
                !stack_range((uint32_t)slot64, 4U)) {
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
                break;
            }

            g_edi = (uint32_t)slot64;
            stream = MEM32((uint32_t)slot64);
            g_ecx = stream;
            _flag_a = stream;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;

            if (stream == 0U) {
                const uint32_t allocation_size = 0x20U;
                const uint32_t allocated =
                    hle_call_guest(UINT32_C(0x00414FF2), 1,
                                   &allocation_size);
                RECOMP_FLAGS_IN();

                /* Store the allocator result into the first null slot. */
                MEM32((uint32_t)slot64) = allocated;
                g_ecx = table;
                g_edi = allocated;
                selected = allocated;
                _flag_a = allocated;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_CMP;
                break;
            }

            if (!stack_range(stream + 0x0CU, 1U)) {
                _flag_a = stream;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
                break;
            }

            if ((MEM8(stream + 0x0CU) & 0x83U) == 0U) {
                selected = stream;
                g_esi = stream;
                _flag_a = stream;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_CMP;
                break;
            }

            /* Native INC EAX; ADD EDI,4; CMP EAX,EDX; JL loop. */
            _flag_a = index + 1U;
            _flag_b = capacity;
            _cf = (uint32_t)((index + 1U) < capacity);
            _flag_k = FK_CMP;
        }

        if (selected == 0U && index >= capacity) {
            /* The loop exhausted every table slot; preserve its final CMP. */
            _flag_a = index;
            _flag_b = capacity;
            _cf = (uint32_t)(index < capacity);
            _flag_k = FK_CMP;
        }
    }

    if (selected != 0U && stack_range(selected, 0x20U)) {
        /* Exact native FILE initialization stores. */
        MEM32(selected + 0x10U) = UINT32_MAX;
        MEM32(selected + 0x04U) = 0U;
        MEM32(selected + 0x0CU) = 0U;
        MEM32(selected + 0x08U) = 0U;
        MEM32(selected + 0x00U) = 0U;
        MEM32(selected + 0x1CU) = 0U;
    } else if (selected == 0U && capacity > 0U && table != 0U &&
               index < capacity && _flag_k == FK_CMP &&
               _flag_a == 0U && _flag_b == 0U) {
        /* Allocation returned NULL (native CMP EDI,EBP). */
        selected = 0U;
    }

    g_eax = selected;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_esp = entry_esp + 4U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_004166FB: MSVC C++ exception-handler entry.
 *
 * The fifth parameter is the compiler's EH registration data. During an
 * unwind, the entry delegates local frame unwinding to sub_00416A42. During
 * exception dispatch, a modern MSVC exception may carry a language-specific
 * handler pointer at ExceptionInformation[0] + 8; otherwise the generic
 * catch-search routine sub_00416796 examines the record.
 */
void sub_004166FB(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t frame_ebp = entry_esp - 4U;
    uint32_t exception_record = 0U;
    uint32_t establisher_frame = 0U;
    uint32_t context_record = 0U;
    uint32_t dispatcher_context = 0U;
    uint32_t eh_registration = 0U;
    uint32_t nested_frame = 0U;
    uint32_t handler_context = 0U;
    uint32_t handler_flags = 0U;
    uint32_t exception_code = 0U;
    uint32_t result = 1U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid_frame = entry_esp >= 12U &&
                      stack_range(entry_esp - 12U, 12U) &&
                      stack_range(entry_esp, 36U) &&
                      stack_range(frame_ebp, 4U);

    RECOMP_ENTER(UINT32_C(0x004166FB));
    mach_enter();

    if (valid_frame) {
        /* push EBP; mov EBP,ESP; push ESI; push EDI. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(entry_esp - 8U) = saved_esi;
        MEM32(entry_esp - 12U) = saved_edi;
        g_ebp = frame_ebp;
        g_esp = entry_esp - 12U;

        exception_record = MEM32(frame_ebp + 8U);
        establisher_frame = MEM32(frame_ebp + 0x0CU);
        context_record = MEM32(frame_ebp + 0x10U);
        dispatcher_context = MEM32(frame_ebp + 0x14U);
        eh_registration = MEM32(frame_ebp + 0x18U);
        nested_frame = MEM32(frame_ebp + 0x1CU);
        handler_context = MEM32(frame_ebp + 0x20U);
        handler_flags = MEM32(frame_ebp + 0x24U);

        g_esi = eh_registration;
        g_edi = UINT32_C(0x19930520);

        if (!stack_range(eh_registration, 0x10U)) {
            /* The native helper is the CRT's invalid-parameter path. */
            (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
            RECOMP_FLAGS_IN();
            result = 1U;
            _flag_a = 1U;
            _flag_b = 1U;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            const uint32_t signature = MEM32(eh_registration);
            _flag_a = signature;
            _flag_b = UINT32_C(0x19930520);
            _cf = (uint32_t)(signature < UINT32_C(0x19930520));
            _flag_k = FK_CMP;

            if (signature != UINT32_C(0x19930520)) {
                (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
                RECOMP_FLAGS_IN();
            }

            if (!stack_range(exception_record, 0x20U)) {
                result = 1U;
                _flag_a = 1U;
                _flag_b = 1U;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else {
                exception_code = MEM32(exception_record);
                const uint8_t exception_flags =
                    MEM8(exception_record + 4U);
                _flag_a = (uint32_t)(exception_flags & 0x66U);
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;

                if ((exception_flags & 0x66U) != 0U) {
                    const uint32_t scope_table =
                        MEM32(eh_registration + 4U);
                    _flag_a = scope_table;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_CMP;

                    if (scope_table != 0U && nested_frame == 0U) {
                        const uint32_t unwind_args[4] = {
                            establisher_frame, dispatcher_context,
                            eh_registration, UINT32_MAX
                        };
                        (void)hle_call_guest(
                            UINT32_C(0x00416A42), 4, unwind_args);
                        RECOMP_FLAGS_IN();

                        /* add ESP,10h; PUSH 1 / POP EAX. */
                        {
                            const uint32_t before_add =
                                entry_esp - 12U - 16U;
                            _flag_a = before_add;
                            _flag_b = 16U;
                            _cf = (uint32_t)(before_add + 16U < before_add);
                            _flag_k = FK_ADD;
                        }
                    }

                    result = 1U;
                } else {
                    const uint32_t scope_state =
                        MEM32(eh_registration + 0x0CU);
                    _flag_a = scope_state;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_CMP;

                    if (scope_state != 0U) {
                        uint32_t language_handler = 0U;
                        uint32_t function_info = 0U;

                        if (exception_code == UINT32_C(0xE06D7363)) {
                            const uint32_t throw_magic =
                                MEM32(exception_record + 0x14U);
                            _flag_a = throw_magic;
                            _flag_b = UINT32_C(0x19930520);
                            _cf = (uint32_t)(
                                throw_magic < UINT32_C(0x19930520));
                            _flag_k = FK_CMP;

                            if (throw_magic > UINT32_C(0x19930520)) {
                                function_info =
                                    MEM32(exception_record + 0x1CU);
                                if (stack_range(function_info, 12U))
                                    language_handler =
                                        MEM32(function_info + 8U);
                            }
                        } else {
                            _flag_a = exception_code;
                            _flag_b = UINT32_C(0xE06D7363);
                            _cf = (uint32_t)(
                                exception_code < UINT32_C(0xE06D7363));
                            _flag_k = FK_CMP;
                        }

                        if (language_handler != 0U) {
                            const uint32_t language_args[8] = {
                                exception_record, establisher_frame,
                                context_record, dispatcher_context,
                                eh_registration, nested_frame,
                                handler_context, handler_flags & 0xFFU
                            };
                            g_ecx = language_handler;
                            g_edx = handler_flags & 0xFFU;
                            result = hle_call_guest(
                                language_handler, 8, language_args);
                            RECOMP_FLAGS_IN();

                            /* add ESP,20h after the indirect cdecl call. */
                            {
                                const uint32_t before_add =
                                    entry_esp - 12U - 32U;
                                _flag_a = before_add;
                                _flag_b = 32U;
                                _cf = (uint32_t)(before_add + 32U <
                                                 before_add);
                                _flag_k = FK_ADD;
                            }
                        } else {
                            /*
                             * Native push order is arg7, arg6, arg8, EH data,
                             * arg4, arg3, arg2, exception record. The callee
                             * therefore receives arg8 in its sixth slot.
                             */
                            const uint32_t search_args[8] = {
                                exception_record, establisher_frame,
                                context_record, dispatcher_context,
                                eh_registration, handler_flags,
                                nested_frame, handler_context
                            };
                            result = hle_call_guest(
                                UINT32_C(0x00416796), 8, search_args);
                            RECOMP_FLAGS_IN();

                            /* add ESP,20h after the shared search call. */
                            {
                                const uint32_t before_add =
                                    entry_esp - 12U - 32U;
                                _flag_a = before_add;
                                _flag_b = 32U;
                                _cf = (uint32_t)(before_add + 32U <
                                                 before_add);
                                _flag_k = FK_ADD;
                            }
                        }
                    } else {
                        result = 1U;
                    }
                }
            }
        }

        g_eax = result;
        /* POP EDI / POP ESI / POP EBP / RET; POP and RET preserve flags. */
        g_edi = MEM32(entry_esp - 12U);
        g_esi = MEM32(entry_esp - 8U);
        g_ebp = MEM32(frame_ebp);
        g_esp = entry_esp + 4U;
    } else {
        /* Malformed harness frame: fail closed without reading guest memory. */
        g_eax = 1U;
        _flag_a = 1U;
        _flag_b = 1U;
        _cf = 0U;
        _flag_k = FK_TEST;
        g_esp = entry_esp + 4U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416796: search the active C++ function's try/catch table for a
 * catchable type compatible with the thrown object's CatchableTypeArray.
 * The 20-byte try-block records contain the level range, handler count, and
 * an array of 16-byte HandlerType records. A match is handed to the existing
 * exception-object invoker at sub_00416AF6.
 */
void sub_00416796(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t frame_ebp = entry_esp - 4U;
    uint32_t exception_record = 0U;
    uint32_t establisher_frame = 0U;
    uint32_t context_record = 0U;
    uint32_t dispatcher_context = 0U;
    uint32_t eh_registration = 0U;
    uint32_t handler_flags = 0U;
    uint32_t nested_frame = 0U;
    uint32_t handler_context = 0U;
    uint32_t try_level = 0U;
    uint32_t result = 1U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const int valid_frame =
        entry_esp >= 0x28U &&
        stack_range(entry_esp - 0x28U, 0x28U) &&
        stack_range(entry_esp, 0x24U) &&
        stack_range(frame_ebp, 4U);

    RECOMP_ENTER(UINT32_C(0x00416796));
    mach_enter();

    if (valid_frame) {
        /* push EBP; sub ESP,18h; push EBX/ESI/EDI. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(entry_esp - 0x20U) = saved_ebx;
        MEM32(entry_esp - 0x24U) = saved_esi;
        MEM32(entry_esp - 0x28U) = saved_edi;
        MEM32(entry_esp - 0x18U) = 0U;
        g_ebp = frame_ebp;
        g_esp = entry_esp - 0x28U;

        exception_record = MEM32(entry_esp + 4U);
        establisher_frame = MEM32(entry_esp + 8U);
        context_record = MEM32(entry_esp + 12U);
        dispatcher_context = MEM32(entry_esp + 16U);
        eh_registration = MEM32(entry_esp + 20U);
        handler_flags = MEM32(entry_esp + 24U);
        nested_frame = MEM32(entry_esp + 28U);
        handler_context = MEM32(entry_esp + 32U);

        g_esi = exception_record;
        g_ebx = UINT32_C(0xE06D7363);
        g_edi = UINT32_C(0x19930520);

        if (!stack_range(establisher_frame, 12U) ||
            !stack_range(eh_registration, 0x14U)) {
            const uint32_t invalid_args[1] = { 0U };
            (void)hle_call_guest(UINT32_C(0x00416FA2), 0, invalid_args);
            RECOMP_FLAGS_IN();
            _flag_a = 1U;
            _flag_b = 1U;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            try_level = MEM32(establisher_frame + 8U);
            MEM32(entry_esp - 0x14U) = try_level;
            _flag_a = try_level;
            _flag_b = UINT32_MAX;
            _cf = 0U;
            _flag_k = FK_CMP;

            /* The native helper accepts -1, but rejects smaller signed states. */
            if ((int32_t)try_level < -1 ||
                (int32_t)try_level >= (int32_t)MEM32(eh_registration + 4U)) {
                (void)hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
                RECOMP_FLAGS_IN();
            }

            if (!stack_range(exception_record, 0x20U)) {
                _flag_a = 1U;
                _flag_b = 1U;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else {
                uint32_t exception_code = MEM32(exception_record);
                uint32_t exception_parameters = MEM32(exception_record + 0x10U);
                uint32_t throw_magic = MEM32(exception_record + 0x14U);
                uint32_t throw_info = MEM32(exception_record + 0x1CU);
                int use_generic_search = 0;

                /*
                 * A zero third information parameter is the CRT's active
                 * exception-state form. Resolve it through the two process
                 * globals before doing the normal catchable-type search.
                 */
                if (exception_code == UINT32_C(0xE06D7363) &&
                    exception_parameters == 3U &&
                    throw_magic == UINT32_C(0x19930520) &&
                    throw_info == 0U) {
                    exception_record = MEM32(UINT32_C(0x0091884C));
                    g_esi = exception_record;
                    if (exception_record == 0U) {
                        result = 0U;
                        _flag_a = 0U;
                        _flag_b = 0U;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    } else if (!stack_range(exception_record, 0x20U)) {
                        _flag_a = 1U;
                        _flag_b = 1U;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    } else {
                        const uint32_t validation_args[2] = {
                            exception_record, 1U
                        };
                        const uint32_t validation = hle_call_guest(
                            UINT32_C(0x0041AA93), 2, validation_args);
                        RECOMP_FLAGS_IN();
                        if (validation == 0U) {
                            (void)hle_call_guest(
                                UINT32_C(0x00416FA2), 0, NULL);
                            RECOMP_FLAGS_IN();
                        }

                        /* mov [EBP+10h], [00918850]; mark active state. */
                        context_record = MEM32(UINT32_C(0x00918850));
                        MEM32(entry_esp + 12U) = context_record;
                        MEM32(entry_esp - 0x18U) = 1U;

                        exception_code = MEM32(exception_record);
                        exception_parameters =
                            MEM32(exception_record + 0x10U);
                        throw_magic = MEM32(exception_record + 0x14U);
                        throw_info = MEM32(exception_record + 0x1CU);

                        if (exception_code != UINT32_C(0xE06D7363) ||
                            exception_parameters != 3U ||
                            throw_magic != UINT32_C(0x19930520)) {
                            use_generic_search = 1;
                        } else if (throw_info == 0U) {
                            /* The native invalid-parameter helper is fatal here. */
                            (void)hle_call_guest(
                                UINT32_C(0x00416FA2), 0, NULL);
                            RECOMP_FLAGS_IN();
                            _flag_a = 1U;
                            _flag_b = 1U;
                            _cf = 0U;
                            _flag_k = FK_TEST;
                        } else {
                            (void)hle_call_guest(
                                UINT32_C(0x00416FA2), 0, NULL);
                            RECOMP_FLAGS_IN();
                        }
                    }
                } else if (exception_code != UINT32_C(0xE06D7363) ||
                           exception_parameters != 3U ||
                           throw_magic != UINT32_C(0x19930520)) {
                    use_generic_search = 1;
                }

                if (exception_record != 0U && use_generic_search == 0 &&
                    stack_range(exception_record, 0x20U) &&
                    MEM32(exception_record) == UINT32_C(0xE06D7363) &&
                    MEM32(exception_record + 0x10U) == 3U &&
                    MEM32(exception_record + 0x14U) ==
                        UINT32_C(0x19930520)) {
                    throw_info = MEM32(exception_record + 0x1CU);
                    if (!stack_range(throw_info, 0x10U)) {
                        _flag_a = 1U;
                        _flag_b = 1U;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    } else {
                        const uint32_t catchable_array =
                            MEM32(throw_info + 0x0CU);
                        if (!stack_range(catchable_array, 4U)) {
                            _flag_a = 1U;
                            _flag_b = 1U;
                            _cf = 0U;
                            _flag_k = FK_TEST;
                        } else {
                            const uint32_t catchable_count =
                                MEM32(catchable_array);
                            const uint32_t catchable_bytes =
                                catchable_count <= 0x1000U ?
                                4U + catchable_count * 4U : 0U;

                            if (catchable_bytes == 0U ||
                                !stack_range(catchable_array,
                                             catchable_bytes)) {
                                _flag_a = 1U;
                                _flag_b = 1U;
                                _cf = 0U;
                                _flag_k = FK_TEST;
                            } else {
                                const uint32_t first_index_address =
                                    entry_esp - 8U;
                                const uint32_t limit_address =
                                    entry_esp - 0x1CU;
                                const uint32_t table_args[5] = {
                                    eh_registration, nested_frame, try_level,
                                    first_index_address, limit_address
                                };
                                MEM32(first_index_address) = 0U;
                                MEM32(limit_address) = 0U;
                                const uint32_t handler_table = hle_call_guest(
                                    UINT32_C(0x00414A47), 5, table_args);
                                RECOMP_FLAGS_IN();
                                g_ebx = handler_table;
                                g_edi = try_level;

                                uint32_t handler_index =
                                    MEM32(first_index_address);
                                const uint32_t handler_limit =
                                    MEM32(limit_address);
                                uint32_t handler_record = handler_table;
                                uint32_t visited = 0U;
                                int valid_table =
                                    handler_limit >= handler_index &&
                                    handler_limit - handler_index <= 0x1000U;

                                while (valid_table &&
                                       handler_index < handler_limit) {
                                    uint32_t handler_count;
                                    uint32_t handler_types;
                                    int handler_matches_level;
                                    int matched = 0;

                                    if (!stack_range(handler_record, 0x14U)) {
                                        valid_table = 0;
                                        break;
                                    }

                                    g_ebx = handler_record;
                                    handler_matches_level =
                                        (int32_t)MEM32(handler_record) <=
                                            (int32_t)try_level &&
                                        (int32_t)MEM32(handler_record + 4U) >=
                                            (int32_t)try_level;
                                    handler_count =
                                        MEM32(handler_record + 0x0CU);
                                    handler_types =
                                        MEM32(handler_record + 0x10U);

                                    if (handler_matches_level &&
                                        (int32_t)handler_count > 0 &&
                                        handler_count <= 0x1000U &&
                                        stack_range(handler_types,
                                                    handler_count * 0x10U)) {
                                        uint32_t request_index;
                                        for (request_index = 0U;
                                             request_index < handler_count;
                                             ++request_index) {
                                            const uint32_t requested_type =
                                                handler_types +
                                                request_index * 0x10U;
                                            uint32_t catchable_index;

                                            for (catchable_index = 0U;
                                                 catchable_index <
                                                     catchable_count;
                                                 ++catchable_index) {
                                                g_edi = catchable_array + 4U +
                                                         catchable_index * 4U;
                                                const uint32_t catchable_type =
                                                    MEM32(g_edi);
                                                const uint32_t match_args[3] = {
                                                    requested_type,
                                                    catchable_type,
                                                    throw_info
                                                };
                                                const uint32_t type_matches =
                                                    hle_call_guest(
                                                        UINT32_C(0x004169E5),
                                                        3, match_args);
                                                RECOMP_FLAGS_IN();

                                                if (type_matches != 0U) {
                                                    const uint32_t invoke_args[11] = {
                                                        exception_record,
                                                        establisher_frame,
                                                        context_record,
                                                        dispatcher_context,
                                                        eh_registration,
                                                        requested_type,
                                                        catchable_type,
                                                        handler_record,
                                                        nested_frame,
                                                        handler_context,
                                                        MEM32(entry_esp - 0x18U)
                                                    };
                                                    (void)hle_call_guest(
                                                        UINT32_C(0x00416AF6),
                                                        11, invoke_args);
                                                    RECOMP_FLAGS_IN();
                                                    matched = 1;
                                                    break;
                                                }
                                            }
                                            if (matched)
                                                break;
                                        }
                                    }

                                    g_edi = try_level;
                                    ++handler_index;
                                    handler_record += 0x14U;
                                    ++visited;
                                    if (visited > 0x1000U)
                                        valid_table = 0;
                                }

                                result = handler_index;
                                /* cmp byte [EBP+1Ch],0; POP/LEAVE/RET preserve flags. */
                                _flag_a = handler_flags & 0xFFU;
                                _flag_b = 0U;
                                _cf = 0U;
                                _flag_k = FK_CMP;

                                if ((handler_flags & 0xFFU) != 0U) {
                                    const uint32_t cleanup_args[2] = {
                                        exception_record, 1U
                                    };
                                    result = hle_call_guest(
                                        UINT32_C(0x00416E6B), 2, cleanup_args);
                                    RECOMP_FLAGS_IN();
                                }
                            }
                        }
                    }
                }

                if (use_generic_search != 0) {
                    if ((handler_flags & 0xFFU) == 0U) {
                        const uint32_t generic_args[8] = {
                            exception_record, establisher_frame,
                            context_record, dispatcher_context,
                            eh_registration, try_level, nested_frame,
                            handler_context
                        };
                        result = hle_call_guest(
                            UINT32_C(0x0041693D), 8, generic_args);
                        RECOMP_FLAGS_IN();
                    } else {
                        result = hle_call_guest(
                            UINT32_C(0x00416F4C), 0, NULL);
                        RECOMP_FLAGS_IN();
                    }
                }
            }
        }

        g_eax = result;
        g_ebx = MEM32(entry_esp - 0x20U);
        g_esi = MEM32(entry_esp - 0x24U);
        g_edi = MEM32(entry_esp - 0x28U);
        g_ebp = MEM32(frame_ebp);
        g_esp = entry_esp + 4U;
    } else {
        /* Invalid harness frame: do not read guest memory outside the stack. */
        g_eax = 1U;
        _flag_a = 1U;
        _flag_b = 1U;
        _cf = 0U;
        _flag_k = FK_TEST;
        g_esp = entry_esp + 4U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041648C: parse an fopen mode and initialize a CRT FILE record.
 *
 * 0x004164D0 is the in-frame modifier loop. It is represented here as part
 * of this entry rather than as an independent callable routine.
 */
void sub_0041648C(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebx = g_ebx;
    const uint32_t caller_esi = g_esi;
    const uint32_t caller_edi = g_edi;
    const uint32_t caller_ebp = g_ebp;
    const uint32_t caller_edx = g_edx;
    uint32_t frame_ebp = 0U;
    uint32_t saved_regs_esp = 0U;
    uint32_t filename = 0U;
    uint32_t mode_string = 0U;
    uint32_t sharing = 0U;
    uint32_t file_record = 0U;
    uint32_t file_flags = 0U;
    uint32_t open_flags = 0U;
    uint32_t edx_value = caller_edx; /* Replaced by PUSH 1 / POP EDX on valid modes. */
    uint32_t rs_seen = 0U;
    uint32_t cn_seen = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int frame_ready = 0;
    int initial_mode_valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041648C));
    mach_enter();

    if (entry_esp >= 0x18U && stack_range(entry_esp, 20U)) {
        frame_ebp = entry_esp - 4U;
        saved_regs_esp = frame_ebp - 0x14U;
        if (stack_range(saved_regs_esp, 0x1CU) &&
            stack_range(frame_ebp, 8U)) {
            frame_ready = 1;
        }
    }

    if (!frame_ready) {
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        g_esp = entry_esp + 4U;
        goto finish;
    }

    filename = MEM32(entry_esp + 4U);
    mode_string = MEM32(entry_esp + 8U);
    sharing = MEM32(entry_esp + 12U);
    file_record = MEM32(entry_esp + 16U);

    /* Native prologue: EBP frame, two locals, then EBX/ESI/EDI saves. */
    MEM32(frame_ebp) = caller_ebp;
    MEM32(frame_ebp - 0x08U) = 0U;
    MEM32(frame_ebp - 0x04U) = 0U;
    MEM32(frame_ebp - 0x0CU) = caller_ebx;
    MEM32(frame_ebp - 0x10U) = caller_esi;
    MEM32(frame_ebp - 0x14U) = caller_edi;
    g_ebp = frame_ebp;
    g_esp = saved_regs_esp;
    g_ebx = 0U;
    g_esi = MEM32(UINT32_C(0x009189B4));
    file_flags = g_esi;
    g_edi = mode_string;

    if (stack_range(mode_string, 1U)) {
        const uint8_t first = MEM8(mode_string);
        if (first == (uint8_t)'a') {
            open_flags = UINT32_C(0x109);
            open_flags |= 2U;
            initial_mode_valid = 1;
        } else if (first == (uint8_t)'r') {
            open_flags = 0U;
            file_flags |= 1U;
            initial_mode_valid = 1;
        } else if (first == (uint8_t)'w') {
            open_flags = UINT32_C(0x301);
            open_flags |= 2U;
            initial_mode_valid = 1;
        }
    }

    if (!initial_mode_valid) {
        /* The initial character dispatch jumps straight to XOR EAX,EAX. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        uint64_t cursor = (uint64_t)mode_string + 1U;
        uint32_t iterations = 0U;

        edx_value = 1U;
        g_edx = edx_value;

        /*
         * Each pass reads [EDI+1], increments EDI, then dispatches the
         * character. An invalid/duplicate modifier clears EDX; the next
         * iteration takes the shared open path without parsing further.
         */
        while (iterations++ < 4096U) {
            uint8_t raw;
            uint32_t ch_address;

            if (cursor > UINT32_MAX ||
                !stack_range((uint32_t)cursor, 1U))
                break;

            ch_address = (uint32_t)cursor;
            raw = MEM8(ch_address);
            ++cursor;
            g_edi = (uint32_t)(cursor <= UINT32_MAX ? cursor : UINT32_MAX);

            if (raw == 0U || edx_value == 0U)
                break;

            switch (raw) {
            case (uint8_t)'+':
                if ((open_flags & 0x02U) != 0U) {
                    edx_value = 0U;
                } else {
                    open_flags &= ~1U;
                    file_flags &= ~3U;
                    open_flags |= 2U;
                    file_flags |= 0x80U;
                }
                break;

            case (uint8_t)'D':
                if ((open_flags & 0x40U) != 0U)
                    edx_value = 0U;
                else
                    open_flags |= 0x40U;
                break;

            case (uint8_t)'R':
                if (rs_seen != 0U)
                    edx_value = 0U;
                else {
                    rs_seen = 1U;
                    open_flags |= 0x10U;
                }
                break;

            case (uint8_t)'S':
                if (rs_seen != 0U)
                    edx_value = 0U;
                else {
                    rs_seen = 1U;
                    open_flags |= 0x20U;
                }
                break;

            case (uint8_t)'T':
                if ((open_flags & 0x1000U) != 0U)
                    edx_value = 0U;
                else
                    open_flags |= 0x1000U;
                break;

            case (uint8_t)'b':
                if ((open_flags & 0xC000U) != 0U)
                    edx_value = 0U;
                else
                    open_flags |= 0x8000U;
                break;

            case (uint8_t)'c':
                if (cn_seen != 0U)
                    edx_value = 0U;
                else {
                    cn_seen = 1U;
                    file_flags |= 0x4000U;
                }
                break;

            case (uint8_t)'n':
                if (cn_seen != 0U)
                    edx_value = 0U;
                else {
                    cn_seen = 1U;
                    file_flags &= ~0x4000U;
                }
                break;

            case (uint8_t)'t':
                if ((open_flags & 0xC000U) != 0U)
                    edx_value = 0U;
                else
                    open_flags |= 0x4000U;
                break;

            default:
                edx_value = 0U;
                break;
            }
        }

        MEM32(frame_ebp - 0x08U) = cn_seen;
        MEM32(frame_ebp - 0x04U) = rs_seen;
        g_ecx = open_flags;
        g_esi = file_flags;
        g_edx = edx_value;

        {
            const uint32_t open_args[4] = {
                filename, open_flags, sharing, UINT32_C(0x1A4)
            };
            const uint32_t descriptor = hle_call_guest(
                UINT32_C(0x0041A756), 4, open_args);
            RECOMP_FLAGS_IN();

            /* Native MOV ECX,EAX; CMP ECX,EBX (EBX is zero). */
            g_ecx = descriptor;
            _flag_a = descriptor;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;

            if ((int32_t)descriptor < 0) {
                g_eax = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else {
                ++MEM32(UINT32_C(0x009189B0));
                if (stack_range(file_record, 0x20U)) {
                    MEM32(file_record + 0x0CU) = file_flags;
                    MEM32(file_record + 0x04U) = 0U;
                    MEM32(file_record) = 0U;
                    MEM32(file_record + 0x08U) = 0U;
                    MEM32(file_record + 0x1CU) = 0U;
                    MEM32(file_record + 0x10U) = descriptor;
                }
                g_eax = file_record;
            }
        }
    }

    /* Shared 0x004165F7 epilogue: POP EDI/ESI/EBX; LEAVE; RET. */
    g_edi = MEM32(saved_regs_esp);
    g_esi = MEM32(saved_regs_esp + 4U);
    g_ebx = MEM32(saved_regs_esp + 8U);
    g_ebp = MEM32(frame_ebp);
    g_esp = frame_ebp + 8U;

finish:
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416416: visit all registered CRT streams in close/flush mode.
 * The original wrapper pushes the constant mode value 1, calls the worker,
 * then pops that value into ECX before returning.
 */
void sub_00416416(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t mode = 1U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416416));
    mach_enter();

    if (stack_range(entry_esp, 4U)) {
        g_eax = hle_call_guest(UINT32_C(0x0041641F), 1, &mode);
        RECOMP_FLAGS_IN();
    } else {
        g_eax = 0U;
    }

    /* The original POP ECX consumes the wrapper's pushed mode argument. */
    g_ecx = mode;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004165F7: shared epilogue for the CRT stream-open mode parser entries.
 * The current stack points at saved EDI/ESI/EBX; LEAVE restores EBP and RET
 * discards the function return address. EAX is deliberately left untouched.
 */
void sub_004165F7(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004165F7));
    mach_enter();

    if (stack_range(entry_esp, 12U) &&
        stack_range(frame_ebp, 8U)) {
        const uint32_t restored_edi = MEM32(entry_esp);
        const uint32_t restored_esi = MEM32(entry_esp + 4U);
        const uint32_t restored_ebx = MEM32(entry_esp + 8U);
        const uint32_t restored_ebp = MEM32(frame_ebp);

        g_edi = restored_edi;
        g_esi = restored_esi;
        g_ebx = restored_ebx;
        g_ebp = restored_ebp;
        g_esp = frame_ebp + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004161D8: emit one character through the CRT stream state. Use the
 * caller's buffer while its signed remaining-byte count is nonnegative;
 * otherwise delegate the flush/write path to sub_00415982.
 */
void sub_004161D8(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004161D8));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint8_t character = MEM8(entry_esp + 4U);
        const uint32_t stream = MEM32(entry_esp + 8U);
        const uint32_t output_count = MEM32(entry_esp + 12U);

        if (stack_range(stream, 8U) &&
            stack_range(output_count, 4U)) {
            const uint32_t remaining = MEM32(stream + 4U) - 1U;
            MEM32(stream + 4U) = remaining;
            _flag_a = remaining;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;

            if ((int32_t)remaining >= 0) {
                const uint32_t cursor = MEM32(stream);
                if (stack_range(cursor, 1U)) {
                    MEM8(cursor) = character;
                    MEM32(stream) = cursor + 1U;
                    g_eax = character;
                } else {
                    g_eax = UINT32_MAX;
                }
            } else {
                const uint32_t args[2] = {character, stream};
                g_eax = hle_call_guest(
                    UINT32_C(0x00415982), 2, args);
                RECOMP_FLAGS_IN();
            }

            if (g_eax == UINT32_MAX) {
                MEM32(output_count) = UINT32_MAX;
            } else {
                MEM32(output_count) = MEM32(output_count) + 1U;
            }
        } else {
            g_eax = UINT32_MAX;
        }
    } else {
        g_eax = UINT32_MAX;
    }

    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041620D: write a character repeatedly through sub_004161D8.
 * The fourth argument points to the running output count; -1 there stops
 * the loop immediately after the first failed character write.
 */
void sub_0041620D(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041620D));
    mach_enter();

    if (stack_range(entry_esp, 20U)) {
        const uint32_t character = MEM8(entry_esp + 4U);
        int32_t remaining = (int32_t)MEM32(entry_esp + 8U);
        const uint32_t stream = MEM32(entry_esp + 12U);
        const uint32_t output_count = MEM32(entry_esp + 16U);

        if (remaining <= 0) {
            g_eax = (uint32_t)remaining;
        } else if (!stack_range(output_count, 4U)) {
            g_eax = 0U;
        } else {
            while (remaining > 0) {
                const uint32_t args[3] = {
                    character, stream, output_count
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x004161D8), 3, args);
                RECOMP_FLAGS_IN();

                if (MEM32(output_count) == UINT32_MAX) {
                    break;
                }

                --remaining;
                if (remaining == 0) {
                    g_eax = 0U;
                    break;
                }
            }
        }
    } else {
        g_eax = 0U;
    }

    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041623E: write exactly the requested number of bytes from a source
 * buffer through the stream's buffered character writer. Embedded NUL bytes
 * are data; the output-count sentinel terminates the loop on failure.
 */
void sub_0041623E(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041623E));
    mach_enter();

    if (stack_range(entry_esp, 20U)) {
        const uint32_t source = MEM32(entry_esp + 4U);
        const int32_t requested = (int32_t)MEM32(entry_esp + 8U);
        const uint32_t stream = MEM32(entry_esp + 12U);
        const uint32_t output_count = MEM32(entry_esp + 16U);

        if (requested <= 0) {
            g_eax = (uint32_t)requested;
        } else if (!stack_range(output_count, 4U)) {
            g_eax = UINT32_MAX;
        } else {
            g_eax = 0U;
            for (int32_t i = 0; i < requested; ++i) {
                const uint64_t address = (uint64_t)source + (uint32_t)i;
                if (address > UINT32_MAX ||
                    !stack_range((uint32_t)address, 1U)) {
                    g_eax = UINT32_MAX;
                    break;
                }

                const uint32_t character =
                    (uint32_t)(int32_t)(int8_t)MEM8((uint32_t)address);
                const uint32_t args[3] = {
                    character, stream, output_count
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x004161D8), 3, args);
                RECOMP_FLAGS_IN();

                if (MEM32(output_count) == UINT32_MAX) {
                    break;
                }

                if (i + 1 == requested) {
                    g_eax = 0U;
                }
            }
        }
    } else {
        g_eax = UINT32_MAX;
    }

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00416276: fetch one DWORD from a va_list cursor. */
void sub_00416276(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416276));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t cursor_slot = MEM32(entry_esp + 4U);
        if (stack_range(cursor_slot, 4U)) {
            const uint32_t cursor = MEM32(cursor_slot);
            MEM32(cursor_slot) = cursor + 4U;
            g_eax = stack_range(cursor, 4U) ? MEM32(cursor) : 0U;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00416283: fetch a QWORD from a va_list cursor into EDX:EAX. */
void sub_00416283(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416283));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t cursor_slot = MEM32(entry_esp + 4U);
        if (stack_range(cursor_slot, 4U)) {
            const uint32_t cursor = MEM32(cursor_slot);
            const uint32_t next = cursor + 8U;
            MEM32(cursor_slot) = next;
            g_ecx = next;
            if (stack_range(cursor, 8U)) {
                g_eax = MEM32(cursor);
                g_edx = MEM32(cursor + 4U);
            } else {
                g_eax = 0U;
                g_edx = 0U;
            }
        } else {
            g_eax = 0U;
            g_edx = 0U;
        }
    } else {
        g_eax = 0U;
        g_edx = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00416293: fetch the low WORD of the next DWORD slot. The cursor still
 * advances by four bytes, and the original pointer's upper EAX half survives
 * the 16-bit load.
 */
void sub_00416293(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416293));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t cursor_slot = MEM32(entry_esp + 4U);
        if (stack_range(cursor_slot, 4U)) {
            const uint32_t cursor = MEM32(cursor_slot);
            MEM32(cursor_slot) = cursor + 4U;
            g_eax = stack_range(cursor, 2U)
                ? ((cursor & UINT32_C(0xFFFF0000)) | MEM16(cursor))
                : 0U;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static uint32_t spinwin_call_import_slot(uint32_t slot,
                                         int argument_count,
                                         const uint32_t *arguments);

/*
 * sub_004162A1: close a CRT descriptor and release its page-table record.
 * Descriptors 1 and 2 share a kernel handle in some startup configurations;
 * that shared handle is not closed while either standard descriptor remains.
 */
void sub_004162A1(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;
    uint32_t descriptor = UINT32_MAX;
    uint32_t page_slot = 0U;
    uint32_t page_record = 0U;
    uint32_t page_offset = 0U;
    uint32_t last_error = 0U;
    int valid_record = 0;

    RECOMP_ENTER(UINT32_C(0x004162A1));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        descriptor = MEM32(entry_esp + 4U);
        const uint32_t page_count = MEM32(UINT32_C(0x00919D60));
        _flag_a = descriptor;
        _flag_b = page_count;
        _cf = (uint32_t)(descriptor < page_count);
        _flag_k = FK_CMP;

        if (descriptor < page_count) {
            const uint64_t slot_address =
                UINT64_C(0x00919C60) +
                (uint64_t)(descriptor >> 5U) * 4U;
            page_offset = (descriptor & 0x1FU) * 8U;
            if (slot_address <= UINT32_MAX &&
                stack_range((uint32_t)slot_address, 4U)) {
                page_slot = (uint32_t)slot_address;
                const uint32_t region = MEM32(page_slot);
                const uint64_t record_address =
                    (uint64_t)region + page_offset;
                if (region != 0U && record_address <= UINT32_MAX &&
                    stack_range((uint32_t)record_address, 8U)) {
                    page_record = (uint32_t)record_address;
                    valid_record = (MEM8(page_record + 4U) & 1U) != 0U;
                }
            }
        }
    }

    if (!valid_record) {
        MEM32(UINT32_C(0x00918804)) = 0U;
        MEM32(UINT32_C(0x00918800)) = 9U;
        result = UINT32_MAX;
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        g_ebx = page_slot;
        g_esi = page_offset;
        g_edi = descriptor;

        /* The first lookup validates that the descriptor still has a handle. */
        const uint32_t existing_handle =
            spinwin_runtime_call1(UINT32_C(0x0041A6C2), descriptor);

        if (existing_handle != UINT32_MAX) {
            int shared_standard_handle = 0;
            if (descriptor == 1U || descriptor == 2U) {
                const uint32_t standard_error =
                    spinwin_runtime_call1(UINT32_C(0x0041A6C2), 2U);
                const uint32_t standard_output =
                    spinwin_runtime_call1(UINT32_C(0x0041A6C2), 1U);
                shared_standard_handle =
                    standard_error == standard_output;
            }

            if (!shared_standard_handle) {
                const uint32_t handle =
                    spinwin_runtime_call1(UINT32_C(0x0041A6C2), descriptor);
                const uint32_t close_result =
                    spinwin_call_import_slot(
                        UINT32_C(0x0041D0A4), 1, &handle);
                RECOMP_FLAGS_IN();

                if (close_result == 0U) {
                    last_error = spinwin_call_import_slot(
                        UINT32_C(0x0041D0A8), 0, NULL);
                    RECOMP_FLAGS_IN();
                }
            }
        }

        g_ebp = last_error;
        (void)spinwin_runtime_call1(UINT32_C(0x0041A648), descriptor);

        /* The native AND clears the complete per-descriptor flag byte. */
        MEM8(page_record + 4U) = 0U;

        if (last_error != 0U) {
            g_ebp = last_error;
            (void)spinwin_runtime_call1(UINT32_C(0x0041A4D5), last_error);
            result = UINT32_MAX;
            _flag_a = UINT32_MAX;
            _flag_b = UINT32_MAX;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            g_ebp = 0U;
            result = 0U;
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

/*
 * sub_00416354: release a stream's active output buffer and reset its
 * cursor/count fields when the stream is in a buffered write state.
 */
void sub_00416354(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416354));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t stream = MEM32(entry_esp + 4U);
        if (stack_range(stream, 16U)) {
            const uint32_t flags = MEM32(stream + 12U);
            g_eax = flags;
            if ((flags & UINT32_C(0x83)) != 0U &&
                (flags & UINT32_C(0x08)) != 0U) {
                const uint32_t buffer = MEM32(stream + 8U);
                (void)hle_call_guest(
                    UINT32_C(0x00415203), 1, &buffer);
                RECOMP_FLAGS_IN();

                MEM16(stream + 12U) =
                    (uint16_t)(MEM16(stream + 12U) & UINT16_C(0xFBF7));
                MEM32(stream) = 0U;
                MEM32(stream + 8U) = 0U;
                MEM32(stream + 4U) = 0U;
                g_eax = 0U;
            }
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041637F: close a CRT stream after flushing its pending output.
 *
 * A null FILE pointer selects the close-all dispatcher. For an individual
 * stream, flush failure stops the close; otherwise the 0x40 stream flag
 * requests the descriptor/page-release callback at sub_0041A6FF.
 */
void sub_0041637F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x0041637F));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t stream = MEM32(entry_esp + 4U);
        g_esi = stream;

        if (stream == 0U) {
            /* push 0; call sub_0041641F; caller removes the argument. */
            result = spinwin_runtime_call1(UINT32_C(0x0041641F), 0U);
            RECOMP_FLAGS_IN();
        } else if (!stack_range(stream, 0x14U)) {
            result = UINT32_MAX;
            _flag_a = UINT32_MAX;
            _flag_b = UINT32_MAX;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            const uint32_t flushed =
                spinwin_runtime_call1(UINT32_C(0x004163BA), stream);
            RECOMP_FLAGS_IN();

            /* Native TEST EAX,EAX; a failed flush returns -1 immediately. */
            _flag_a = flushed;
            _flag_b = flushed;
            _cf = 0U;
            _flag_k = FK_TEST;
            if (flushed != 0U) {
                result = UINT32_MAX;
                _flag_a = UINT32_MAX;
                _flag_b = UINT32_MAX;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else if ((MEM8(stream + 0x0DU) & UINT8_C(0x40)) != 0U) {
                const uint32_t descriptor = MEM32(stream + 0x10U);
                const uint32_t close_result =
                    spinwin_runtime_call1(UINT32_C(0x0041A6FF), descriptor);
                RECOMP_FLAGS_IN();

                /* NEG followed by SBB EAX,EAX collapses the status to 0/-1. */
                result = close_result != 0U ? UINT32_MAX : 0U;
                _flag_a = 0U;
                _flag_b = close_result != 0U ? 1U : 0U;
                _cf = close_result != 0U ? 1U : 0U;
                _flag_k = FK_CMP;
            } else {
                /* XOR EAX,EAX in the native no-callback branch. */
                result = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        }
    } else {
        result = UINT32_MAX;
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004163BA: flush pending bytes to the stream's low-level descriptor
 * writer, set the stream error bit on a short write, then reset its buffer.
 */
void sub_004163BA(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004163BA));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t stream = MEM32(entry_esp + 4U);
        if (stack_range(stream, 20U)) {
            uint32_t result = 0U;
            uint32_t flags = MEM32(stream + 12U);

            if ((flags & 3U) == 2U &&
                (flags & UINT32_C(0x108)) != 0U) {
                const uint32_t start = MEM32(stream + 8U);
                const uint32_t end = MEM32(stream);
                const uint32_t length = end - start;

                if ((int32_t)length > 0) {
                    const uint32_t args[3] = {
                        MEM32(stream + 16U), start, length
                    };
                    const uint32_t written = hle_call_guest(
                        UINT32_C(0x00417EA5), 3, args);
                    RECOMP_FLAGS_IN();

                    if (written != length) {
                        flags |= UINT32_C(0x20);
                        MEM32(stream + 12U) = flags;
                        result = UINT32_MAX;
                    } else if ((flags & UINT32_C(0x80)) != 0U) {
                        flags &= ~UINT32_C(0x02);
                        MEM32(stream + 12U) = flags;
                    }
                }
            }

            MEM32(stream + 4U) = 0U;
            MEM32(stream) = MEM32(stream + 8U);
            g_eax = result;
        } else {
            g_eax = UINT32_MAX;
        }
    } else {
        g_eax = UINT32_MAX;
    }

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00416680: compute the byte length of a NUL-terminated string. The
 * original uses an alignment prologue and word-at-a-time zero-byte test;
 * byte-wise HLE preserves its return value and input-pointer register.
 */
void sub_00416680(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416680));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t source = MEM32(entry_esp + 4U);
        uint64_t cursor = source;

        g_ecx = source;
        while (cursor <= UINT32_MAX &&
               stack_range((uint32_t)cursor, 1U) &&
               MEM8((uint32_t)cursor) != 0U) {
            ++cursor;
        }
        g_eax = (cursor <= UINT32_MAX)
            ? (uint32_t)(cursor - source)
            : 0U;
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00416ACE: finish the CRT scope-table walk and leave its SEH frame.
 * This is entered with the parent sub_00416A42 frame still active.
 */
void sub_00416ACE(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    const uint32_t object = g_ebx;
    const uint32_t scope_index = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416ACE));
    mach_enter();

    if (frame_ebp >= 0x10U && frame_ebp <= UINT32_MAX - 8U &&
        stack_range(entry_esp, 12U) &&
        stack_range(frame_ebp - 0x10U, 4U) &&
        stack_range(frame_ebp, 8U) &&
        stack_range(FS_BASE, 4U)) {
        const uint32_t previous_fs = MEM32(frame_ebp - 0x10U);
        const uint64_t object_field64 = (uint64_t)object + 8U;

        if (object_field64 <= UINT32_MAX &&
            stack_range((uint32_t)object_field64, 4U)) {
            MEM32((uint32_t)object_field64) = scope_index;
        }

        g_ecx = previous_fs;
        MEM32(FS_BASE) = previous_fs;
        g_edi = MEM32(entry_esp);
        g_esi = MEM32(entry_esp + 4U);
        g_ebx = MEM32(entry_esp + 8U);
        g_ebp = MEM32(frame_ebp);
        g_esp = frame_ebp + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00416BFE: shared SEH-frame epilogue for sub_00416B71.
 * EAX already contains the handler result on entry and is preserved.
 */
void sub_00416BFE(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416BFE));
    mach_enter();

    if (frame_ebp >= 0x10U && frame_ebp <= UINT32_MAX - 8U &&
        stack_range(entry_esp, 12U) &&
        stack_range(frame_ebp - 0x10U, 4U) &&
        stack_range(frame_ebp, 8U) &&
        stack_range(FS_BASE, 4U)) {
        const uint32_t previous_fs = MEM32(frame_ebp - 0x10U);

        g_ecx = previous_fs;
        MEM32(FS_BASE) = previous_fs;
        g_edi = MEM32(entry_esp);
        g_esi = MEM32(entry_esp + 4U);
        g_ebx = MEM32(entry_esp + 8U);
        g_ebp = MEM32(frame_ebp);
        g_esp = frame_ebp + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00416C17: unwind the active exception frame before the shared epilogue.
 *
 * The frame's saved ESP points at the three saved nonvolatile registers. Clear
 * the current try-state, ask __local_unwind2 (0x00414B06) to unwind the scope
 * table at [EBP-0x10] through state -1, then continue through the 0x416BFE
 * epilogue. The helper call is guest code so registered scope callbacks keep
 * their native order and calling convention.
 */
void sub_00416C17(void)
{
    const uint32_t frame_ebp = g_ebp;
    const uint32_t tib = FS_BASE;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416C17));
    mach_enter();

    if (frame_ebp >= 0x2CU && frame_ebp <= UINT32_MAX - 8U &&
        stack_range(frame_ebp - 0x2CU, 4U) &&
        stack_range(frame_ebp - 0x18U, 4U) &&
        stack_range(frame_ebp - 0x10U, 4U) &&
        stack_range(frame_ebp, 8U) &&
        stack_range(tib, 4U)) {
        const uint32_t unwind_esp = MEM32(frame_ebp - 0x18U);

        if (stack_range(unwind_esp, 12U)) {
            const uint32_t unwind_args[2] = {
                frame_ebp - 0x10U, UINT32_MAX
            };

            /* MOV ESP,[EBP-18h]; AND [EBP-2Ch],0. */
            g_esp = unwind_esp;
            MEM32(frame_ebp - 0x2CU) = 0U;

            /* CALL 0x414B06; hle_call_guest supplies the two pushed args and
             * return address, then restores ESP to the post-POP-ECX state. */
            (void)hle_call_guest(UINT32_C(0x00414B06), 2, unwind_args);
            RECOMP_FLAGS_IN();
            g_esp = unwind_esp;

            /* XOR EAX,EAX; JMP 0x416BFE. The XOR's flags survive the tail. */
            g_eax = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;

            {
                const uint32_t previous_fs = MEM32(frame_ebp - 0x10U);
                g_ecx = previous_fs;
                MEM32(tib) = previous_fs;
                g_edi = MEM32(unwind_esp);
                g_esi = MEM32(unwind_esp + 4U);
                g_ebx = MEM32(unwind_esp + 8U);
                g_ebp = MEM32(frame_ebp);
                g_esp = frame_ebp + 8U;
            }
        }
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416C2F: publish the current catch metadata and gate the protected
 * exception-object cleanup on the MSVC C++ exception signature and parent
 * frame state. This routine inherits its EBP frame from the dispatch caller.
 */
/*
 * Shared tail of the MSVC C++ exception dispatcher. The C2F entry establishes
 * EBX/ESI/EDI from its arguments; the interior C37 entry inherits those
 * registers from the preceding three instructions.
 */
static void spinwin_cpp_exception_dispatch_tail(uint32_t entry_esp,
                                                 uint32_t frame_ebp)
{
    const uint32_t exception_record = g_edi;
    const uint32_t output = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_FLAGS_IN();

    if (entry_esp <= UINT32_MAX - 4U &&
        stack_range(entry_esp, 4U) &&
        frame_ebp >= 0x2CU &&
        stack_range(frame_ebp - 0x2CU, 0x14U) &&
        output >= 4U &&
        stack_range(output - 4U, 4U) &&
        stack_range(exception_record, 0x20U) &&
        stack_range(UINT32_C(0x0091884C), 4U) &&
        stack_range(UINT32_C(0x00918850), 4U)) {
        /* Publish the catch-object slot and the current type/catch metadata. */
        g_eax = MEM32(frame_ebp - 0x28U);
        MEM32(output - 4U) = g_eax;
        g_eax = MEM32(frame_ebp - 0x1CU);
        MEM32(UINT32_C(0x0091884C)) = g_eax;
        g_eax = MEM32(frame_ebp - 0x20U);
        MEM32(UINT32_C(0x00918850)) = g_eax;

        /* EXCEPTION_RECORD.ExceptionCode == 0xE06D7363. */
        _flag_a = MEM32(exception_record);
        _flag_b = UINT32_C(0xE06D7363);
        _cf = (uint32_t)(_flag_a < _flag_b);
        _flag_k = FK_CMP;

        if (_flag_a == _flag_b) {
            /* NumberParameters == 3. */
            _flag_a = MEM32(exception_record + 0x10U);
            _flag_b = 3U;
            _cf = (uint32_t)(_flag_a < _flag_b);
            _flag_k = FK_CMP;

            if (_flag_a == _flag_b) {
                /* The MSVC C++ exception magic is 0x19930520. */
                _flag_a = MEM32(exception_record + 0x14U);
                _flag_b = UINT32_C(0x19930520);
                _cf = (uint32_t)(_flag_a < _flag_b);
                _flag_k = FK_CMP;

                if (_flag_a == _flag_b) {
                    /* Parent catch-state and cleanup-state gates. */
                    _flag_a = MEM32(frame_ebp - 0x24U);
                    _flag_b = g_ebx;
                    _cf = (uint32_t)(_flag_a < _flag_b);
                    _flag_k = FK_CMP;

                    if (_flag_a == _flag_b) {
                        _flag_a = MEM32(frame_ebp - 0x2CU);
                        _flag_b = g_ebx;
                        _cf = (uint32_t)(_flag_a < _flag_b);
                        _flag_k = FK_CMP;

                        if (_flag_a != _flag_b &&
                            entry_esp >= 12U &&
                            stack_range(entry_esp - 12U, 12U)) {
                            /*
                             * CALL 0x414B6E. It is an HLE entry too, so
                             * model the return slot and execute it directly.
                             */
                            MEM32(entry_esp - 4U) =
                                UINT32_C(0x00416C73);
                            g_esp = entry_esp - 4U;
                            sub_00414B6E();
                            RECOMP_FLAGS_IN();

                            /*
                             * PUSH EAX; PUSH EDI; CALL 0x416E6B.
                             * The ignored second argument remains caller-owned.
                             */
                            MEM32(entry_esp - 4U) = g_eax;
                            MEM32(entry_esp - 8U) = exception_record;
                            MEM32(entry_esp - 12U) =
                                UINT32_C(0x00416C7A);
                            g_esp = entry_esp - 12U;
                            sub_00416E6B();
                            RECOMP_FLAGS_IN();

                            /* POP ECX; POP ECX. These do not alter flags. */
                            if (stack_range(g_esp, 8U)) {
                                g_ecx = MEM32(g_esp);
                                g_esp += 4U;
                                g_ecx = MEM32(g_esp);
                                g_esp += 4U;
                            }
                        }
                    }
                }
            }
        }
    }

    RECOMP_FLAGS_OUT();
}


void sub_00416C2F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416C2F));
    mach_enter();

    if (entry_esp <= UINT32_MAX - 4U &&
        stack_range(entry_esp, 4U) &&
        frame_ebp >= 0x2CU &&
        frame_ebp <= UINT32_MAX - 0x10U &&
        stack_range(frame_ebp - 0x2CU, 0x3CU)) {
        /* XOR EBX,EBX; MOV ESI,[EBP+0Ch]; MOV EDI,[EBP+8]. */
        g_ebx = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        g_esi = MEM32(frame_ebp + 0x0CU);
        g_edi = MEM32(frame_ebp + 8U);

        RECOMP_FLAGS_OUT();
        spinwin_cpp_exception_dispatch_tail(entry_esp, frame_ebp);
        RECOMP_FLAGS_IN();
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U; /* RET */
    mach_leave();
    RECOMP_FLAGS_OUT();
}


void sub_00416C37(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416C37));
    mach_enter();
    spinwin_cpp_exception_dispatch_tail(entry_esp, frame_ebp);
    RECOMP_FLAGS_IN();

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U; /* RET */
    mach_leave();
    RECOMP_FLAGS_OUT();
}



/*
 * sub_0041693D: walk the active function's try-block table and invoke the
 * exception-object handler for entries whose handler TypeDescriptor is
 * absent or has an empty decorated name. The actual table bounds and search
 * cursor are produced by sub_00414A47.
 */
void sub_0041693D(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t frame_ebp = entry_esp - 4U;
    const uint32_t saved_esi_address = entry_esp - 16U;
    const uint32_t saved_edi_address = entry_esp - 20U;
    uint32_t exception_record = 0U;
    uint32_t establisher_frame = 0U;
    uint32_t context_record = 0U;
    uint32_t dispatcher_context = 0U;
    uint32_t eh_registration = 0U;
    uint32_t try_level = 0U;
    uint32_t nested_frame = 0U;
    uint32_t handler_context = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    const int valid_frame =
        entry_esp >= 20U &&
        stack_range(entry_esp - 20U, 20U) &&
        stack_range(entry_esp, 36U) &&
        stack_range(frame_ebp, 4U);

    RECOMP_ENTER(UINT32_C(0x0041693D));
    mach_enter();

    if (valid_frame) {
        /* push EBP; reserve two DWORD locals; save ESI and EDI. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(entry_esp - 8U) = 0U;   /* [EBP-4]: first try-block index */
        MEM32(entry_esp - 12U) = 0U;  /* [EBP-8]: exclusive end index */
        MEM32(saved_esi_address) = g_esi;
        MEM32(saved_edi_address) = g_edi;
        g_ebp = frame_ebp;
        g_esp = entry_esp - 20U;

        exception_record = MEM32(frame_ebp + 8U);
        establisher_frame = MEM32(frame_ebp + 0x0CU);
        context_record = MEM32(frame_ebp + 0x10U);
        dispatcher_context = MEM32(frame_ebp + 0x14U);
        eh_registration = MEM32(frame_ebp + 0x18U);
        try_level = MEM32(frame_ebp + 0x1CU);
        nested_frame = MEM32(frame_ebp + 0x20U);
        handler_context = MEM32(frame_ebp + 0x24U);

        /*
         * When the optional CRT exception callback is installed, it gets
         * first refusal. Its seven arguments deliberately omit try_level.
         */
        if (stack_range(UINT32_C(0x00918854), 4U) &&
            MEM32(UINT32_C(0x00918854)) != 0U) {
            const uint32_t precheck_args[7] = {
                exception_record, establisher_frame, context_record,
                dispatcher_context, eh_registration,
                nested_frame, handler_context
            };
            const uint32_t precheck = hle_call_guest(
                UINT32_C(0x0041491E), 7, precheck_args);
            RECOMP_FLAGS_IN();
            _flag_a = precheck;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
            if (precheck != 0U) {
                result = precheck;
                goto sub_0041693D_epilogue;
            }
        }

        /*
         * This helper computes the inclusive search cursor and exclusive
         * bound, returning the corresponding 20-byte try-block record.
         * Its out-parameters are the two local DWORDs reserved above.
         */
        {
            const uint32_t table_args[5] = {
                eh_registration, nested_frame, try_level,
                entry_esp - 8U, entry_esp - 12U
            };
            const uint32_t table = hle_call_guest(
                UINT32_C(0x00414A47), 5, table_args);
            RECOMP_FLAGS_IN();
            g_esi = table;
            g_edi = try_level;

            {
                uint32_t handler_index = MEM32(entry_esp - 8U);
                const uint32_t handler_limit = MEM32(entry_esp - 12U);
                uint32_t visited = 0U;
                int valid_table =
                    handler_limit >= handler_index &&
                    handler_limit - handler_index <= 0x1000U;

                while (valid_table && handler_index < handler_limit) {
                    uint32_t handler_count;
                    uint32_t handler_types;
                    uint32_t handler_record;

                    _flag_a = handler_index;
                    _flag_b = handler_limit;
                    _cf = handler_index < handler_limit ? 1U : 0U;
                    _flag_k = FK_CMP;

                    if (!stack_range(g_esi, 0x14U)) {
                        valid_table = 0;
                        break;
                    }

                    if ((int32_t)try_level <
                            (int32_t)MEM32(g_esi) ||
                        (int32_t)try_level >
                            (int32_t)MEM32(g_esi + 4U)) {
                        _flag_a = try_level;
                        _flag_b = MEM32(g_esi + 4U);
                        _cf = (uint32_t)(
                            (int32_t)try_level <
                            (int32_t)MEM32(g_esi + 4U));
                        _flag_k = FK_CMP;
                    } else {
                        handler_count = MEM32(g_esi + 0x0CU);
                        handler_types = MEM32(g_esi + 0x10U);

                        /*
                         * Native code examines the final 16-byte handler
                         * entry in this try-block record.
                         */
                        if (handler_count != 0U &&
                            handler_count <= 0x1000U &&
                            stack_range(handler_types,
                                        handler_count * 0x10U)) {
                            const uint64_t descriptor_slot =
                                (uint64_t)handler_types +
                                (uint64_t)handler_count * 0x10U - 0x0CU;
                            uint32_t type_descriptor = 0U;
                            int eligible = 0;

                            if (descriptor_slot <= UINT32_MAX &&
                                stack_range((uint32_t)descriptor_slot, 4U)) {
                                type_descriptor =
                                    MEM32((uint32_t)descriptor_slot);
                                eligible = type_descriptor == 0U ||
                                    (stack_range(type_descriptor + 8U, 1U) &&
                                     MEM8(type_descriptor + 8U) == 0U);
                            }

                            if (eligible) {
                                handler_record = handler_types +
                                    handler_count * 0x10U - 0x10U;
                                const uint32_t invoke_args[11] = {
                                    exception_record,
                                    establisher_frame,
                                    context_record,
                                    dispatcher_context,
                                    eh_registration,
                                    handler_record,
                                    0U,
                                    g_esi,
                                    nested_frame,
                                    handler_context,
                                    1U
                                };
                                (void)hle_call_guest(
                                    UINT32_C(0x00416AF6), 11, invoke_args);
                                RECOMP_FLAGS_IN();
                            }
                        }
                    }

                    ++handler_index;
                    MEM32(entry_esp - 8U) = handler_index;
                    g_esi += 0x14U;
                    ++visited;
                    if (visited > 0x1000U)
                        valid_table = 0;
                }

                result = handler_index;
                _flag_a = handler_index;
                _flag_b = handler_limit;
                _cf = (uint32_t)(handler_index < handler_limit);
                _flag_k = FK_CMP;
            }
        }

sub_0041693D_epilogue:
        g_eax = result;
        g_edi = MEM32(saved_edi_address);
        g_esi = MEM32(saved_esi_address);
        g_ebp = MEM32(frame_ebp);
        g_esp = entry_esp + 4U;
    } else {
        /* Malformed harness frame: avoid dereferencing untrusted guest data. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        g_esp = entry_esp + 4U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_004169E5: test whether a thrown object's catchable type is compatible
 * with the current exception type. The original compares TypeDescriptor
 * names through the CRT type_info comparison helper when pointers differ,
 * then applies the catchable-type and exception-attribute flag rules.
 */
void sub_004169E5(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004169E5));
    mach_enter();

    uint32_t result = 0U;
    if (stack_range(entry_esp, 16U)) {
        const uint32_t catchable = MEM32(entry_esp + 4U);
        const uint32_t exception_type = MEM32(entry_esp + 8U);
        const uint32_t exception_attributes = MEM32(entry_esp + 12U);

        if (stack_range(catchable, 8U)) {
            const uint32_t catchable_properties = MEM8(catchable);
            const uint32_t thrown_type = MEM32(catchable + 4U);

            /*
             * The executable treats a missing descriptor or an empty type
             * name as a permissive match, before testing the other flags.
             */
            if (thrown_type == 0U ||
                (stack_range(thrown_type + 8U, 1U) &&
                 MEM8(thrown_type + 8U) == 0U)) {
                result = 1U;
            } else if (stack_range(thrown_type + 8U, 1U) &&
                       stack_range(exception_type, 8U) &&
                       stack_range(exception_attributes, 4U)) {
                const uint32_t current_type =
                    MEM32(exception_type + 4U);
                int type_matches = (thrown_type == current_type);

                if (!type_matches && current_type != 0U &&
                    stack_range(current_type + 8U, 1U)) {
                    const uint32_t compare_args[2] = {
                        thrown_type + 8U,
                        current_type + 8U
                    };
                    const uint32_t compare_result = hle_call_guest(
                        UINT32_C(0x0041AAF0), 2, compare_args);
                    RECOMP_FLAGS_IN();
                    type_matches = (compare_result == 0U);
                }

                if (type_matches) {
                    const uint32_t exception_type_flags =
                        MEM8(exception_type);
                    if ((exception_type_flags & 2U) == 0U ||
                        (catchable_properties & 8U) != 0U) {
                        const uint32_t attributes =
                            MEM32(exception_attributes);
                        if (((attributes & 1U) == 0U) ||
                            ((catchable_properties & 1U) != 0U)) {
                            if ((attributes & 2U) == 0U ||
                                (catchable_properties & 2U) == 0U) {
                                result = 1U;
                            }
                        }
                    }
                }
            }
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416AF6: invoke the selected C++ catch-object handler.
 *
 * The caller supplies the current exception, frame/context records, the
 * HandlerType and CatchableType records, the active try-block, and the
 * nested/handler contexts. The original eleven-argument entry uses the
 * HandlerType callback at +0x0C and advances the establisher's try state
 * before asking the protected copy helper to construct the catch object.
 */
void sub_00416AF6(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_TEST;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x00416AF6));
    mach_enter();

    if (stack_range(entry_esp, 0x34U)) {
        const uint32_t exception_record = MEM32(entry_esp + 4U);
        const uint32_t establisher_frame = MEM32(entry_esp + 8U);
        const uint32_t context_record = MEM32(entry_esp + 12U);
        const uint32_t dispatcher_context = MEM32(entry_esp + 16U);
        const uint32_t eh_registration = MEM32(entry_esp + 20U);
        const uint32_t handler_type = MEM32(entry_esp + 24U);
        const uint32_t catchable_type = MEM32(entry_esp + 28U);
        const uint32_t try_block = MEM32(entry_esp + 32U);
        const uint32_t nested_frame = MEM32(entry_esp + 36U);
        const uint32_t handler_context = MEM32(entry_esp + 40U);

        if (establisher_frame <= UINT32_MAX - 8U &&
            stack_range(establisher_frame + 8U, 4U) &&
            stack_range(handler_type, 0x10U) &&
            stack_range(try_block, 8U)) {
            if (catchable_type != 0U) {
                const uint32_t adjust_args[4] = {
                    exception_record,
                    establisher_frame,
                    handler_type,
                    catchable_type
                };
                (void)hle_call_guest(UINT32_C(0x00416CA7), 4, adjust_args);
                RECOMP_FLAGS_IN();
            }

            /*
             * sub_00414820 is stdcall: it receives the selected handler
             * context (or the establisher frame when none was supplied),
             * followed by the exception record.
             */
            const uint32_t context_args[2] = {
                handler_context != 0U ? handler_context : establisher_frame,
                exception_record
            };
            (void)hle_call_guest(UINT32_C(0x00414820), 2, context_args);
            RECOMP_FLAGS_IN();

            const uint32_t frame_handler_args[4] = {
                establisher_frame,
                dispatcher_context,
                eh_registration,
                MEM32(try_block)
            };
            (void)hle_call_guest(UINT32_C(0x00416A42), 4,
                                 frame_handler_args);
            RECOMP_FLAGS_IN();

            /* The active frame resumes at the state immediately after this try. */
            MEM32(establisher_frame + 8U) = MEM32(try_block + 4U) + 1U;

            const uint32_t copy_args[7] = {
                exception_record,
                establisher_frame,
                context_record,
                eh_registration,
                MEM32(handler_type + 0x0CU),
                nested_frame,
                UINT32_C(0x100)
            };
            result = hle_call_guest(UINT32_C(0x00416B71), 7, copy_args);
            RECOMP_FLAGS_IN();

            /* TEST EAX,EAX selects the catch-object transfer only when nonzero. */
            _flag_a = result;
            _flag_b = result;
            _cf = 0U;
            _flag_k = FK_TEST;

            if (result != 0U) {
                const uint32_t transfer_args[2] = {
                    result,
                    establisher_frame
                };
                result = hle_call_guest(UINT32_C(0x004147DE), 2,
                                        transfer_args);
                RECOMP_FLAGS_IN();
            }
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416C7D: identify the game's Microsoft C++ exception records.
 * The argument points to EXCEPTION_POINTERS, whose first field is the
 * EXCEPTION_RECORD pointer. The accepted record has code 0xE06D7363,
 * three parameters, the compiler magic 0x19930520, and a zero third
 * exception-information parameter.
 */

/* Validate the game's three-parameter MSVC C++ exception record. */
static uint32_t validate_cpp_exception_record(uint32_t exception_pointers)
{
    if (!stack_range(exception_pointers, 4U)) {
        return 0U;
    }

    const uint32_t record = MEM32(exception_pointers);
    if (!stack_range(record, 0x20U)) {
        return 0U;
    }

    return MEM32(record) == UINT32_C(0xE06D7363) &&
           MEM32(record + 0x10U) == 3U &&
           MEM32(record + 0x14U) == UINT32_C(0x19930520) &&
           MEM32(record + 0x1CU) == 0U ? 1U : 0U;
}

/* sub_00416C0D: frame-relative wrapper around the exception-record validator. */
void sub_00416C0D(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416C0D));
    mach_enter();

    uint32_t exception_pointers = 0U;
    if (frame_ebp >= 0x14U &&
        stack_range(frame_ebp - 0x14U, 4U)) {
        exception_pointers = MEM32(frame_ebp - 0x14U);
    }

    g_eax = validate_cpp_exception_record(exception_pointers);
    g_ecx = exception_pointers; /* The original caller pops its argument into ECX. */

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00416C7D: cdecl exception-record validation entry. */
void sub_00416C7D(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416C7D));
    mach_enter();

    const uint32_t exception_pointers =
        stack_range(entry_esp, 8U) ? MEM32(entry_esp + 4U) : 0U;
    g_eax = validate_cpp_exception_record(exception_pointers);

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00416E4C: shared SEH cleanup epilogue for the exception dispatcher. */
void sub_00416E4C(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00416E4C));
    mach_enter();

    if (frame_ebp >= 0x10U && frame_ebp <= UINT32_MAX - 8U &&
        stack_range(frame_ebp - 0x10U, 4U) &&
        stack_range(frame_ebp - 4U, 4U) &&
        stack_range(entry_esp, 12U) &&
        stack_range(frame_ebp, 8U) &&
        stack_range(FS_BASE, 4U)) {
        const uint32_t previous_fs = MEM32(frame_ebp - 0x10U);

        MEM32(frame_ebp - 4U) = UINT32_MAX;
        g_ecx = previous_fs;
        MEM32(FS_BASE) = previous_fs;
        g_edi = MEM32(entry_esp);
        g_esi = MEM32(entry_esp + 4U);
        g_ebx = MEM32(entry_esp + 8U);
        g_ebp = MEM32(frame_ebp);
        g_esp = frame_ebp + 8U;
    }

    mach_leave();

    /* OR [EBP-4], -1 sets an all-one TEST result and clears CF/OF. */
    _flag_a = UINT32_MAX;
    _flag_b = UINT32_MAX;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/* sub_00416EC1: return whether the inherited frame byte at EBP+0x0C is nonzero. */
void sub_00416EC1(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint8_t value = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416EC1));
    mach_enter();

    if (frame_ebp <= UINT32_MAX - 0x0CU &&
        stack_range(frame_ebp + 0x0CU, 1U)) {
        value = MEM8(frame_ebp + 0x0CU);
    }

    /* RECOMP_ENTER reloads the incoming flags; replace them with CMP's byte tuple. */
    _flag_a = (uint32_t)value << 24U;
    _flag_b = 0U;
    _cf = 0U; /* Unsigned comparison against zero cannot borrow. */
    _flag_k = FK_NARROW(FK_CMP, 24);
    g_eax = value != 0U ? 1U : 0U;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00416E5F: constant-success C++ exception callback. */
void sub_00416E5F(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 1U, _flag_b = 1U, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00416E5F));
    mach_enter();
    g_eax = 1U;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00416F89: constant-success CRT cleanup callback. */
void sub_00416F89(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 1U, _flag_b = 1U, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00416F89));
    mach_enter();
    g_eax = 1U;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00416FDF: constant-success CRT exception callback. */
void sub_00416FDF(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 1U, _flag_b = 1U, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00416FDF));
    mach_enter();
    g_eax = 1U;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00416ED2: apply an MSVC RTTI PMD (pointer-to-member displacement).
 * The base is first adjusted by mdisp. If pdisp is nonnegative, read the
 * vbtable pointer from (base + pdisp), fetch its vdisp entry, and add both
 * the vbtable adjustment and pdisp. A negative pdisp means non-virtual.
 */
/*
 * sub_00416CA7: construct or assign the catch object described by MSVC RTTI.
 *
 * HandlerType supplies the catch-object displacement and catch adjectives;
 * CatchableType supplies its PMD, size and optional user copy function. The
 * original installs an SEH frame around all pointer checks and copy callbacks.
 * The portable HLE mirrors that registration and the explicit validation
 * failure path; guest SEH unwinding itself remains a host limitation.
 */
void sub_00416CA7(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t tib = FS_BASE;
    uint32_t old_fs_head = 0U;
    uint32_t frame_ebp = 0U;
    uint32_t frame_esp = 0U;
    uint32_t seh_record = 0U;
    uint32_t result = 0U;
    uint32_t exception_record = 0U;
    uint32_t establisher_frame = 0U;
    uint32_t handler_type = 0U;
    uint32_t catchable_type = 0U;
    uint32_t destination = 0U;
    uint32_t descriptor = 0U;
    uint32_t source = 0U;
    uint32_t object_size = 0U;
    uint32_t properties = 0U;
    int failure = 0;
    int skip_copy = 0;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416CA7));
    mach_enter();

    /*
     * Native layout after PUSH EBP / MOV EBP,ESP:
     *   -04 try state, -08 scope table, -0C handler, -10 previous FS:[0]
     *   -18 saved ESP, -20 EBX, -24 ESI, -28 EDI.
     */
    if (entry_esp >= 0x2CU &&
        stack_range(entry_esp, 20U) &&
        stack_range(entry_esp - 0x2CU, 0x2CU) &&
        stack_range(tib, 4U)) {
        frame_ebp = entry_esp - 4U;
        frame_esp = frame_ebp - 0x28U;
        seh_record = frame_ebp - 0x10U;
        old_fs_head = MEM32(tib);

        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 0x04U) = UINT32_MAX;
        MEM32(frame_ebp - 0x08U) = UINT32_C(0x0041D558);
        MEM32(frame_ebp - 0x0CU) = UINT32_C(0x004196CC);
        MEM32(seh_record) = old_fs_head;
        MEM32(frame_ebp - 0x14U) = 0U;
        MEM32(frame_ebp - 0x18U) = frame_esp;
        MEM32(frame_ebp - 0x1CU) = 0U;
        MEM32(frame_ebp - 0x20U) = saved_ebx;
        MEM32(frame_ebp - 0x24U) = saved_esi;
        MEM32(frame_ebp - 0x28U) = saved_edi;
        MEM32(tib) = seh_record;
        g_ebp = frame_ebp;
        g_esp = frame_esp;
        MEM32(frame_ebp - 0x04U) = 0U;

        exception_record = MEM32(entry_esp + 4U);
        establisher_frame = MEM32(entry_esp + 8U);
        handler_type = MEM32(entry_esp + 12U);
        catchable_type = MEM32(entry_esp + 16U);

        if (stack_range(handler_type, 0x10U)) {
            descriptor = MEM32(handler_type + 4U);
            if (descriptor == 0U) {
                /* Native fast path: a null TypeDescriptor means no catch object. */
                skip_copy = 1;
            } else if (!stack_range(descriptor + 8U, 1U)) {
                failure = 1;
            } else if (MEM8(descriptor + 8U) == 0U) {
                /* The decorated name is empty; retain the descriptor in EAX. */
                result = descriptor;
                skip_copy = 1;
            } else {
                const uint32_t object_displacement =
                    MEM32(handler_type + 8U);
                const uint64_t destination64 =
                    (uint64_t)establisher_frame +
                    (uint64_t)object_displacement + 0x0CU;
                if (object_displacement == 0U) {
                    skip_copy = 1;
                } else if (destination64 > UINT32_MAX) {
                    failure = 1;
                } else {
                    destination = (uint32_t)destination64;
                    if (!stack_range(exception_record + 0x18U, 4U) ||
                        !stack_range(destination, 1U) ||
                        !stack_range(catchable_type, 0x1CU)) {
                        failure = 1;
                    } else {
                        source = MEM32(exception_record + 0x18U);
                        properties = MEM8(catchable_type);
                        object_size = MEM32(catchable_type + 0x14U);

                        if ((MEM8(handler_type) & 0x08U) != 0U) {
                            /* Reference catch: write the source pointer, then adjust it. */
                            const uint32_t read_args[2] = {source, 1U};
                            const uint32_t write_args[2] = {destination, 1U};
                            if (hle_call_guest(UINT32_C(0x0041AA93), 2,
                                               read_args) == 0U) {
                                RECOMP_FLAGS_IN();
                                failure = 1;
                            } else {
                                RECOMP_FLAGS_IN();
                                if (hle_call_guest(UINT32_C(0x0041AAAF), 2,
                                                   write_args) == 0U) {
                                    RECOMP_FLAGS_IN();
                                    failure = 1;
                                } else {
                                    RECOMP_FLAGS_IN();
                                    if (!stack_range(destination, 4U)) {
                                        failure = 1;
                                    } else {
                                        MEM32(destination) = source;
                                        const uint32_t pmd_args[2] = {
                                            source, catchable_type + 8U
                                        };
                                        result = hle_call_guest(
                                            UINT32_C(0x00416ED2), 2, pmd_args);
                                        RECOMP_FLAGS_IN();
                                        if (!stack_range(destination, 4U)) {
                                            failure = 1;
                                        } else {
                                            MEM32(destination) = result;
                                        }
                                    }
                                }
                            }
                        } else if ((properties & 0x01U) != 0U) {
                            /* Simple catch: byte-copy the object representation. */
                            const uint32_t read_args[2] = {source, 1U};
                            const uint32_t write_args[2] = {destination, 1U};
                            if (hle_call_guest(UINT32_C(0x0041AA93), 2,
                                               read_args) == 0U) {
                                RECOMP_FLAGS_IN();
                                failure = 1;
                            } else {
                                RECOMP_FLAGS_IN();
                                if (hle_call_guest(UINT32_C(0x0041AAAF), 2,
                                                   write_args) == 0U) {
                                    RECOMP_FLAGS_IN();
                                    failure = 1;
                                } else {
                                    RECOMP_FLAGS_IN();
                                    if ((object_size != 0U &&
                                         (!stack_range(source, object_size) ||
                                          !stack_range(destination, object_size)))) {
                                        failure = 1;
                                    } else {
                                        const uint32_t copy_args[3] = {
                                            destination, source, object_size
                                        };
                                        result = hle_call_guest(
                                            UINT32_C(0x00414320), 3, copy_args);
                                        RECOMP_FLAGS_IN();
                                        if (object_size == 4U &&
                                            stack_range(destination, 4U) &&
                                            MEM32(destination) != 0U) {
                                            const uint32_t pmd_args[2] = {
                                                MEM32(destination),
                                                catchable_type + 8U
                                            };
                                            result = hle_call_guest(
                                                UINT32_C(0x00416ED2), 2,
                                                pmd_args);
                                            RECOMP_FLAGS_IN();
                                            MEM32(destination) = result;
                                        }
                                    }
                                }
                            }
                        } else {
                            const uint32_t copy_function =
                                MEM32(catchable_type + 0x18U);
                            const uint32_t read_args[2] = {source, 1U};
                            const uint32_t write_args[2] = {destination, 1U};

                            if (hle_call_guest(UINT32_C(0x0041AA93), 2,
                                               read_args) == 0U) {
                                RECOMP_FLAGS_IN();
                                failure = 1;
                            } else {
                                RECOMP_FLAGS_IN();
                                if (hle_call_guest(UINT32_C(0x0041AAAF), 2,
                                                   write_args) == 0U) {
                                    RECOMP_FLAGS_IN();
                                    failure = 1;
                                } else {
                                    RECOMP_FLAGS_IN();
                                    if (object_size != 0U &&
                                        (!stack_range(source, object_size) ||
                                         !stack_range(destination, object_size))) {
                                        failure = 1;
                                    } else if (copy_function == 0U) {
                                        const uint32_t pmd_args[2] = {
                                            source, catchable_type + 8U
                                        };
                                        const uint32_t adjusted = hle_call_guest(
                                            UINT32_C(0x00416ED2), 2, pmd_args);
                                        RECOMP_FLAGS_IN();
                                        if (object_size != 0U &&
                                            !stack_range(adjusted, object_size)) {
                                            failure = 1;
                                        } else {
                                            const uint32_t copy_args[3] = {
                                                destination, adjusted, object_size
                                            };
                                            result = hle_call_guest(
                                                UINT32_C(0x00414320), 3,
                                                copy_args);
                                            RECOMP_FLAGS_IN();
                                        }
                                    } else {
                                        const uint32_t code_args[1] = {
                                            copy_function
                                        };
                                        if (hle_call_guest(UINT32_C(0x0041AACB),
                                                           1, code_args) == 0U) {
                                            RECOMP_FLAGS_IN();
                                            failure = 1;
                                        } else {
                                            RECOMP_FLAGS_IN();
                                            const uint32_t pmd_args[2] = {
                                                source, catchable_type + 8U
                                            };
                                            const uint32_t adjusted =
                                                hle_call_guest(
                                                    UINT32_C(0x00416ED2), 2,
                                                    pmd_args);
                                            RECOMP_FLAGS_IN();
                                            g_ecx = destination;
                                            if ((properties & 0x04U) != 0U) {
                                                const uint32_t callback_args[2] = {
                                                    adjusted, 1U
                                                };
                                                result = hle_call_guest(
                                                    copy_function, 2,
                                                    callback_args);
                                            } else {
                                                const uint32_t callback_args[1] = {
                                                    adjusted
                                                };
                                                result = hle_call_guest(
                                                    copy_function, 1,
                                                    callback_args);
                                            }
                                            RECOMP_FLAGS_IN();
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        } else {
            failure = 1;
        }

        if (failure) {
            result = hle_call_guest(UINT32_C(0x00416FA2), 0, NULL);
            RECOMP_FLAGS_IN();
        } else if (skip_copy) {
            /* No callback or object copy is required by the native fast path. */
        }

        /* OR [EBP-4], -1; restore the previous FS link and saved frame. */
        MEM32(frame_ebp - 0x04U) = UINT32_MAX;
        g_ecx = old_fs_head;
        MEM32(tib) = old_fs_head;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;

    /* The final OR of all ones has CF=OF=ZF=0 and SF=PF=1. */
    _flag_a = UINT32_MAX;
    _flag_b = UINT32_MAX;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416B71: protected C++ catch-object copy/handler bridge.
 *
 * Temporarily publish the exception record and dispatch context through the
 * two CRT globals, set the parent try-state to one, and call the native
 * five-argument bridge at 0x004148A5. The original frame then restores the
 * previous try-state and globals. If the bridge reports a matching active
 * C++ exception, the original path asks 0x00414B6E whether its nested cleanup
 * handler is active and conditionally releases the catch object via
 * 0x00416E6B. Guest SEH unwinding itself remains a portable-host limitation.
 */
void sub_00416B71(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t tib = FS_BASE;
    uint32_t result = 0U;
    uint32_t old_fs_head = 0U;
    uint32_t frame_ebp = 0U;
    uint32_t frame_esp = 0U;
    uint32_t seh_record = 0U;
    uint32_t exception_record = 0U;
    uint32_t try_state_pointer = 0U;
    uint32_t dispatch_context = 0U;
    uint32_t old_try_state = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416B71));
    mach_enter();

    if (entry_esp >= 0x3CU &&
        stack_range(entry_esp, 0x20U) &&
        stack_range(entry_esp - 0x3CU, 0x3CU) &&
        stack_range(tib, 4U)) {
        exception_record = MEM32(entry_esp + 4U);
        try_state_pointer = MEM32(entry_esp + 8U);
        dispatch_context = MEM32(entry_esp + 12U);

        if (try_state_pointer >= 4U &&
            stack_range(try_state_pointer - 4U, 4U) &&
            stack_range(UINT32_C(0x0091884C), 8U)) {
            frame_ebp = entry_esp - 4U;
            frame_esp = frame_ebp - 0x38U;
            seh_record = frame_ebp - 0x10U;
            old_fs_head = MEM32(tib);

            /* Re-create the compiler's registration record and local frame. */
            MEM32(frame_ebp) = saved_ebp;
            MEM32(frame_ebp - 0x04U) = UINT32_MAX;
            MEM32(frame_ebp - 0x08U) = UINT32_C(0x0041D540);
            MEM32(frame_ebp - 0x0CU) = UINT32_C(0x004196CC);
            MEM32(seh_record) = old_fs_head;
            MEM32(frame_ebp - 0x18U) = frame_esp;
            MEM32(frame_ebp - 0x1CU) =
                MEM32(UINT32_C(0x0091884C));
            MEM32(frame_ebp - 0x20U) =
                MEM32(UINT32_C(0x00918850));
            MEM32(frame_ebp - 0x24U) = 0U;
            old_try_state = MEM32(try_state_pointer - 4U);
            MEM32(frame_ebp - 0x28U) = old_try_state;
            MEM32(frame_ebp - 0x2CU) = MEM32(entry_esp + 20U);
            MEM32(frame_ebp - 0x30U) = saved_ebx;
            MEM32(frame_ebp - 0x34U) = saved_esi;
            MEM32(frame_ebp - 0x38U) = saved_edi;
            MEM32(tib) = seh_record;

            g_ebp = frame_ebp;
            g_esp = frame_esp;
            g_ebx = 0U;
            g_esi = try_state_pointer;
            g_edi = exception_record;

            MEM32(UINT32_C(0x0091884C)) = exception_record;
            MEM32(UINT32_C(0x00918850)) = dispatch_context;
            g_ecx = dispatch_context;

            MEM32(frame_ebp - 0x04U) = 1U;
            {
                const uint32_t bridge_args[5] = {
                    try_state_pointer,
                    MEM32(entry_esp + 16U),
                    MEM32(entry_esp + 20U),
                    MEM32(entry_esp + 24U),
                    MEM32(entry_esp + 28U)
                };
                result = hle_call_guest(UINT32_C(0x004148A5), 5,
                                        bridge_args);
                RECOMP_FLAGS_IN();
            }
            MEM32(frame_ebp - 0x2CU) = result;
            MEM32(frame_ebp - 0x04U) = 0U;
            MEM32(frame_ebp - 0x04U) = UINT32_MAX;

            /*
             * Inline the 0x416C37 shared restoration continuation. The
             * [EBP-0x24] local was initialized to zero by XOR EBX,EBX.
             */
            g_ebx = 0U;
            g_esi = try_state_pointer;
            g_edi = exception_record;
            MEM32(try_state_pointer - 4U) =
                MEM32(frame_ebp - 0x28U);
            MEM32(UINT32_C(0x0091884C)) =
                MEM32(frame_ebp - 0x1CU);
            MEM32(UINT32_C(0x00918850)) =
                MEM32(frame_ebp - 0x20U);

            if (stack_range(exception_record, 0x18U)) {
                _flag_a = MEM32(exception_record);
                _flag_b = UINT32_C(0xE06D7363);
                _cf = (uint32_t)(_flag_a < _flag_b);
                _flag_k = FK_CMP;
                if (_flag_a == UINT32_C(0xE06D7363)) {
                    _flag_a = MEM32(exception_record + 0x10U);
                    _flag_b = 3U;
                    _cf = (uint32_t)(_flag_a < _flag_b);
                    _flag_k = FK_CMP;
                    if (_flag_a == 3U) {
                        _flag_a = MEM32(exception_record + 0x14U);
                        _flag_b = UINT32_C(0x19930520);
                        _cf = (uint32_t)(_flag_a < _flag_b);
                        _flag_k = FK_CMP;
                        if (_flag_a == UINT32_C(0x19930520)) {
                            _flag_a = 0U;
                            _flag_b = 0U;
                            _cf = 0U;
                            _flag_k = FK_CMP;
                            if (result != 0U) {
                                const uint32_t active = hle_call_guest(
                                    UINT32_C(0x00414B6E), 0, NULL);
                                RECOMP_FLAGS_IN();
                                {
                                    const uint32_t cleanup_args[2] = {
                                        exception_record, active
                                    };
                                    (void)hle_call_guest(
                                        UINT32_C(0x00416E6B), 2,
                                        cleanup_args);
                                    RECOMP_FLAGS_IN();
                                }
                            }
                        }
                    }
                }
            }

            /* The real epilogue unlinks this frame and restores nonvolatiles. */
            g_ecx = old_fs_head;
            MEM32(tib) = old_fs_head;
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416E6B: protected catch-object destructor.
 *
 * The descriptor supplies the object at +0x18 and a type/callback record at
 * +0x1C.  Its +4 DWORD is invoked as a zero-argument thiscall with the object
 * in ECX.  The compiler-owned SEH record keeps try-state zero only while the
 * destructor executes, then marks the scope complete before unlinking FS:[0].
 */
void sub_00416E6B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t tib = FS_BASE;
    uint32_t result = 0U;
    uint32_t object_descriptor = 0U;
    uint32_t old_fs_head = 0U;
    uint32_t frame_ebp = 0U;
    uint32_t frame_esp = 0U;
    uint32_t seh_record = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416E6B));
    mach_enter();

    if (entry_esp >= 0x28U &&
        stack_range(entry_esp, 8U) &&
        stack_range(entry_esp - 0x28U, 0x28U) &&
        stack_range(tib, 4U)) {
        object_descriptor = MEM32(entry_esp + 4U);
        result = object_descriptor;
        frame_ebp = entry_esp - 4U;
        frame_esp = frame_ebp - 0x24U;
        seh_record = frame_ebp - 0x10U;
        old_fs_head = MEM32(tib);

        /* push -1, scope table, handler, and the previous FS:[0] link. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 0x04U) = UINT32_MAX;
        MEM32(frame_ebp - 0x08U) = UINT32_C(0x0041D568);
        MEM32(frame_ebp - 0x0CU) = UINT32_C(0x004196CC);
        MEM32(seh_record) = old_fs_head;

        /* Two compiler scratch pushes precede the saved nonvolatile registers. */
        MEM32(frame_ebp - 0x14U) = saved_ecx;
        MEM32(frame_ebp - 0x18U) = frame_esp;
        MEM32(frame_ebp - 0x1CU) = saved_ebx;
        MEM32(frame_ebp - 0x20U) = saved_esi;
        MEM32(frame_ebp - 0x24U) = saved_edi;
        MEM32(tib) = seh_record;

        g_ebp = frame_ebp;
        g_esp = frame_esp;
        g_eax = object_descriptor;

        if (object_descriptor != 0U &&
            stack_range(object_descriptor, 0x20U)) {
            const uint32_t type_record =
                MEM32(object_descriptor + 0x1CU);
            g_ecx = type_record;

            if (stack_range(type_record, 8U)) {
                const uint32_t destructor = MEM32(type_record + 4U);
                _flag_a = destructor;
                _flag_b = destructor;
                _cf = 0U;
                _flag_k = FK_TEST;

                if (destructor != 0U) {
                    const uint32_t object =
                        MEM32(object_descriptor + 0x18U);

                    /* The native thunk consumes its two temporary stack
                     * arguments and tail-jumps to a zero-argument thiscall.
                     * hle_call_guest supplies the matching return address. */
                    MEM32(frame_ebp - 0x04U) = 0U;
                    g_ecx = object;
                    result = hle_call_guest(destructor, 0, NULL);
                    RECOMP_FLAGS_IN();

                    /* OR [EBP-4], -1: the protected call has completed. */
                    MEM32(frame_ebp - 0x04U) = UINT32_MAX;
                    _flag_a = UINT32_MAX;
                    _flag_b = UINT32_MAX;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                }
            } else {
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        } else {
            _flag_a = object_descriptor;
            _flag_b = object_descriptor;
            _cf = 0U;
            _flag_k = FK_TEST;
        }

        /* mov ECX,[EBP-10h]; mov FS:[0],ECX */
        g_ecx = old_fs_head;
        MEM32(tib) = old_fs_head;
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


void sub_00416ED2(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416ED2));
    mach_enter();

    uint32_t result = 0U;
    if (stack_range(entry_esp, 12U)) {
        const uint32_t object = MEM32(entry_esp + 4U);
        const uint32_t pmd = MEM32(entry_esp + 8U);
        if (stack_range(pmd, 12U)) {
            const uint32_t member_displacement = MEM32(pmd);
            const uint32_t vbtable_displacement = MEM32(pmd + 4U);
            const uint32_t virtual_displacement = MEM32(pmd + 8U);
            result = object + member_displacement;
            g_ecx = pmd;
            g_edx = vbtable_displacement;
            _flag_a = vbtable_displacement;
            _flag_b = vbtable_displacement;
            _cf = 0U;
            _flag_k = FK_TEST;

            if ((int32_t)vbtable_displacement >= 0) {
                const uint64_t vbtable_slot64 =
                    (uint64_t)object + vbtable_displacement;
                if (vbtable_slot64 <= UINT32_MAX &&
                    stack_range((uint32_t)vbtable_slot64, 4U)) {
                    const uint32_t vbtable =
                        MEM32((uint32_t)vbtable_slot64);
                    const uint64_t vbtable_entry64 =
                        (uint64_t)vbtable + virtual_displacement;
                    if (vbtable_entry64 <= UINT32_MAX &&
                        stack_range((uint32_t)vbtable_entry64, 4U)) {
                        const uint32_t vbtable_offset =
                            MEM32((uint32_t)vbtable_entry64);
                        const uint32_t virtual_adjustment =
                            vbtable_offset + vbtable_displacement;
                        g_ecx = virtual_adjustment;
                        _flag_a = vbtable_offset;
                        _flag_b = vbtable_displacement;
                        _cf = (uint32_t)(
                            virtual_adjustment < vbtable_offset);
                        _flag_k = FK_ADD;
                        const uint32_t adjusted =
                            result + virtual_adjustment;
                        _flag_a = result;
                        _flag_b = virtual_adjustment;
                        _cf = (uint32_t)(adjusted < result);
                        _flag_k = FK_ADD;
                        result = adjusted;
                    }
                }
            }
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00416F00: publish the active catch-handler metadata, invoke the
 * selected language handler with (EDI, ESI, frame), then publish the
 * callback result and normalized handler state. The callback runs with
 * EBP = metadata + 0x0c and ECX = the original handler state.
 */
void sub_00416F00(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t metadata = UINT32_C(0x00424CF0);
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416F00));
    mach_enter();
    RECOMP_FLAGS_IN();

    if (entry_esp >= 32U && entry_esp <= UINT32_MAX - 16U &&
        stack_range(entry_esp, 16U) &&
        stack_range(entry_esp - 4U, 4U) &&
        stack_range(entry_esp - 32U, 16U) &&
        stack_range(metadata, 16U)) {
        const uint32_t handler = MEM32(entry_esp + 4U);
        const uint32_t metadata_base = MEM32(entry_esp + 8U);
        const uint32_t handler_state = MEM32(entry_esp + 12U);
        const uint32_t adjusted_frame = metadata_base + 0x0CU;
        const uint32_t callback_args[3] = {
            saved_edi, saved_esi, entry_esp - 4U
        };

        /* Exact side effects of the first call to 0x00414B91. */
        MEM32(metadata + 4U) = handler;
        MEM32(metadata + 8U) = handler_state;
        MEM32(metadata + 0x0CU) = adjusted_frame;

        g_eax = handler;
        g_ecx = handler_state;
        g_ebp = adjusted_frame;

        /*
         * The native frame has already pushed EBX/ECX and retained its
         * pushed frame pointer. hle_call_guest pushes the three callback
         * arguments plus the synthetic return address from ESP-0x10.
         */
        g_esp = entry_esp - 16U;
        result = hle_call_guest(handler, 3, callback_args);
        RECOMP_FLAGS_IN();

        /* The callback's cdecl return leaves the saved frame argument. */
        g_esp = entry_esp - 20U;

        _flag_a = handler_state;
        _flag_b = UINT32_C(0x100);
        _cf = (uint32_t)(handler_state < UINT32_C(0x100));
        _flag_k = FK_CMP;

        /* The second 0x00414B91 call publishes EAX, ECX, and EBP. */
        g_ebx = adjusted_frame;
        g_ebp = adjusted_frame;
        g_ecx = handler_state == UINT32_C(0x100)
            ? 2U : handler_state;
        MEM32(metadata + 4U) = result;
        MEM32(metadata + 8U) = g_ecx;
        MEM32(metadata + 0x0CU) = adjusted_frame;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_ecx = saved_ecx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    g_esp = entry_esp + 16U; /* RET 0x0c */
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/* sub_00417635: publish the CRT math-error mode and return its category. */
void sub_00417635(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00417635));
    mach_enter();

    uint32_t category = 0U;
    if (stack_range(entry_esp, 8U)) {
        category = MEM32(entry_esp + 4U);
        _flag_a = category; _flag_b = 1U;
        _cf = (uint32_t)(category < 1U); _flag_k = FK_CMP;
        if (category == 1U) {
            if (stack_range(UINT32_C(0x00918800), 4U))
                MEM32(UINT32_C(0x00918800)) = UINT32_C(0x21);
        } else if ((int32_t)category > 1) {
            _flag_a = category; _flag_b = 3U;
            _cf = (uint32_t)(category < 3U); _flag_k = FK_CMP;
            if ((int32_t)category <= 3 &&
                stack_range(UINT32_C(0x00918800), 4U))
                MEM32(UINT32_C(0x00918800)) = UINT32_C(0x22);
        }
    }
    g_eax = category;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041765B: search the fixed 27-entry CRT math-error callback table. */
void sub_0041765B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t table_begin = UINT32_C(0x00424D68);
    const uint32_t table_end = UINT32_C(0x00424E40);
    const uint32_t entry_count = (table_end - table_begin) / 8U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x0041765B));
    mach_enter();

    uint32_t result = 0U, index = 0U;
    int found = 0;
    if (stack_range(entry_esp, 8U)) {
        const uint32_t wanted = MEM32(entry_esp + 4U);
        for (index = 0U; index < entry_count; ++index) {
            const uint32_t record = table_begin + index * 8U;
            if (!stack_range(record, 8U)) break;
            const uint32_t key = MEM32(record);
            _flag_a = key; _flag_b = wanted;
            _cf = (uint32_t)(key < wanted); _flag_k = FK_CMP;
            g_edx = key;
            if (key == wanted) {
                result = MEM32(record + 4U);
                found = 1;
                break;
            }
        }
        if (!found) {
            _flag_a = table_end; _flag_b = table_end;
            _cf = 0U; _flag_k = FK_CMP;
        }
    }
    g_ecx = index;
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00417680: prioritize the low-byte floating-point exception flags. */
void sub_00417680(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00417680));
    mach_enter();

    uint32_t result = 0U;
    if (stack_range(entry_esp, 5U)) {
        const uint32_t flags = MEM8(entry_esp + 4U);
        if ((flags & 0x20U) != 0U) {
            result = 5U; _flag_a = 0x20U << 24;
            _flag_b = 0x20U << 24; _flag_k = FK_NARROW(FK_TEST, 24);
        } else if ((flags & 0x08U) != 0U) {
            result = 1U; _flag_a = 0x08U << 24;
            _flag_b = 0x08U << 24; _flag_k = FK_NARROW(FK_TEST, 24);
        } else if ((flags & 0x04U) != 0U) {
            result = 2U; _flag_a = 0x04U << 24;
            _flag_b = 0x04U << 24; _flag_k = FK_NARROW(FK_TEST, 24);
        } else if ((flags & 0x01U) != 0U) {
            result = 3U; _flag_a = 0x01U << 24;
            _flag_b = 0x01U << 24; _flag_k = FK_NARROW(FK_TEST, 24);
        } else {
            result = (flags & 0x02U) << 1;
            _flag_a = recomp_flags_pack(result, 0U, 0, 0);
            _flag_b = 0U; _flag_k = FK_EFLAGS;
        }
    }
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00414BB2: convert the CRT's floating-point rounding exception.
 *
 * The executable first installs the process x87 control word, then examines
 * the input double. Infinities are returned unchanged; quiet NaNs use the
 * matherr callback; other exceptional values use the CRT float-error bridge.
 * Finite values are rounded with FRNDINT. An inexact result is reported only
 * when the caller's previous precision-exception mask was clear.
 *
 * This wrapper deliberately delegates classification, rounding and error
 * translation to the neighbouring byte-verified CRT helpers.
 */
void sub_00414BB2(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414BB2));
    mach_enter();

    if (entry_esp <= UINT32_MAX - 12U && stack_range(entry_esp, 12U)) {
        const uint32_t input_words[2] = {
            MEM32(entry_esp + 4U), MEM32(entry_esp + 8U)
        };
        double input;
        memcpy(&input, input_words, sizeof input);

        /* Save the caller's CW while selecting the executable's CRT CW. */
        const uint32_t install_control_args[2] = {
            MEM32(UINT32_C(0x00424D00)), UINT32_C(0xFFFF)
        };
        const uint32_t old_control =
            hle_call_guest(UINT32_C(0x00417820), 2, install_control_args);
        RECOMP_FLAGS_IN();
        g_eax = old_control;

        if ((input_words[1] & UINT32_C(0x7FF00000)) ==
            UINT32_C(0x7FF00000)) {
            const uint32_t classification =
                hle_call_guest(UINT32_C(0x004176E8), 2, input_words);
            RECOMP_FLAGS_IN();
            g_eax = classification;
            g_edx = 0U; /* sub_004176E8 zeros EDX; the caller restores ECX. */
            g_ecx = saved_ecx;

            if (classification == 1U || classification == 2U) {
                const uint32_t restore_control_args[2] = {
                    old_control, UINT32_C(0xFFFF)
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x00417820), 2, restore_control_args);
                RECOMP_FLAGS_IN();
                push_x87_result(input);
            } else if (classification == 3U) {
                const uint32_t matherr_args[4] = {
                    UINT32_C(0x0B), input_words[0], input_words[1],
                    old_control
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x00416FF8), 4, matherr_args);
                RECOMP_FLAGS_IN();

                /* The native caller's final instruction is ADD ESP,10h. */
                _flag_a = entry_esp - 36U;
                _flag_b = UINT32_C(0x10);
                _cf = (uint32_t)(_flag_a + _flag_b < _flag_a);
                _flag_k = FK_ADD;
            } else {
                double adjustment = 1.0;
                if (stack_range(UINT32_C(0x0041D448), 8U))
                    memcpy(&adjustment, hle_ptr(UINT32_C(0x0041D448)),
                           sizeof adjustment);
                const double adjusted = input + adjustment;
                uint32_t adjusted_words[2];
                memcpy(adjusted_words, &adjusted, sizeof adjusted_words);
                const uint32_t float_error_args[7] = {
                    UINT32_C(0x08), UINT32_C(0x0B),
                    input_words[0], input_words[1],
                    adjusted_words[0], adjusted_words[1], old_control
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x0041704B), 7, float_error_args);
                RECOMP_FLAGS_IN();

                /* The native caller's final instruction is ADD ESP,1Ch. */
                _flag_a = entry_esp - 48U;
                _flag_b = UINT32_C(0x1C);
                _cf = (uint32_t)(_flag_a + _flag_b < _flag_a);
                _flag_k = FK_ADD;
            }
        } else {
            const int initial_fp_top = g_fp_top;
            (void)hle_call_guest(UINT32_C(0x004176AD), 2, input_words);
            RECOMP_FLAGS_IN();

            double rounded = input;
            if (g_fp_top > initial_fp_top)
                rounded = fp_pop_impl(g_st, &g_fp_top);

            if (rounded == input || (old_control & UINT32_C(0x20)) != 0U) {
                const uint32_t restore_control_args[2] = {
                    old_control, UINT32_C(0xFFFF)
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x00417820), 2, restore_control_args);
                RECOMP_FLAGS_IN();
                push_x87_result(rounded);
            } else {
                uint32_t rounded_words[2];
                memcpy(rounded_words, &rounded, sizeof rounded_words);
                const uint32_t float_error_args[7] = {
                    UINT32_C(0x10), UINT32_C(0x0B),
                    input_words[0], input_words[1],
                    rounded_words[0], rounded_words[1], old_control
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x0041704B), 7, float_error_args);
                RECOMP_FLAGS_IN();

                /* The native caller's final instruction is ADD ESP,1Ch. */
                _flag_a = entry_esp - 48U;
                _flag_b = UINT32_C(0x1C);
                _cf = (uint32_t)(_flag_a + _flag_b < _flag_a);
                _flag_k = FK_ADD;
            }
        }
    }

    g_ebx = saved_ebx;
    g_ecx = saved_ecx;
    g_esi = saved_esi;
    g_ebp = saved_ebp;
    g_esp = entry_esp + 4U; /* cdecl: RET consumes only the return address. */

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_004176AD: FRNDINT using the active x87 control-word rounding mode. */
void sub_004176AD(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x004176AD));
    mach_enter();

    if (stack_range(entry_esp + 4U, 8U)) {
        double value;
        memcpy(&value, hle_ptr(entry_esp + 4U), sizeof value);
        push_x87_result(fp_round_cw(value, g_fpu_cw));
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004176E8: classify an IEEE-754 double passed by value. */
void sub_004176E8(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x004176E8));
    mach_enter();

    uint32_t result = 0U;
    if (stack_range(entry_esp + 4U, 8U)) {
        const uint32_t low = MEM32(entry_esp + 4U);
        const uint32_t high = MEM32(entry_esp + 8U);
        g_edx = 0U;
        if (high == UINT32_C(0x7FF00000) && low == 0U) {
            result = 1U;
            _flag_a = high; _flag_b = UINT32_C(0x7FF00000);
            _flag_k = FK_CMP;
        } else if (high == UINT32_C(0xFFF00000) && low == 0U) {
            result = 2U;
            _flag_a = high; _flag_b = UINT32_C(0xFFF00000);
            _flag_k = FK_CMP;
        } else {
            const uint32_t upper_word = high >> 16;
            const uint32_t classified = upper_word & UINT32_C(0x7FF8);
            g_ecx = classified;
            _flag_a = classified << 16;
            _flag_b = UINT32_C(0x7FF8) << 16;
            _flag_k = FK_NARROW(FK_CMP, 16);
            if (classified == UINT32_C(0x7FF8)) {
                result = 3U;
            } else if (classified == UINT32_C(0x7FF0) &&
                       ((high & UINT32_C(0x0007FFFF)) != 0U || low != 0U)) {
                result = 4U;
            }
        }
    }
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * The lifted local comparison state in these two status readers is equal,
 * yielding status word 0x4000. FNclex has no additional pending-exception
 * state to clear in the current HLE model.
 */
void sub_00417803(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00417803));
    mach_enter();
    g_eax = (uint32_t)(int32_t)(int16_t)spinwin_fpu_status_word;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_00417811(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00417811));
    mach_enter();
    g_eax = (uint32_t)(int32_t)(int16_t)spinwin_fpu_status_word;
    spinwin_fpu_status_word &= UINT16_C(0x7F00); /* FNCLEX clears IE..ES and B. */
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00417820: update the x87 control word and return its previous value. */
void sub_00417820(void)
{
    const uint32_t entry_esp = g_esp;
    const uint16_t old_control = g_fpu_cw;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00417820));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t mask = MEM32(entry_esp + 4U);
        const uint32_t requested = MEM32(entry_esp + 8U);
        const uint32_t updated =
            (requested & mask) | (~requested & (uint32_t)old_control);
        MEM32(entry_esp + 8U) = updated;
        g_ecx = updated;
        g_fpu_cw = (uint16_t)MEM16(entry_esp + 8U);
        _flag_a = updated; _flag_b = updated;
        _cf = 0U; _flag_k = FK_TEST;
    }
    g_eax = (uint32_t)(int32_t)(int16_t)old_control;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_004176BF: split an IEEE-754 double into the CRT's packed exponent
 * word while returning the original value in ST(0).
 *
 * The unaligned DWORD read at [EBP+0x0E] deliberately spans the high word
 * of the input double and the low word of the following integer argument.
 * The original stores the low word in a temporary stack slot, then returns
 * the packed value in EAX and the original double in the x87 stack.
 */
void sub_004176BF(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = entry_esp - 4U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004176BF));
    mach_enter();

    if (entry_esp >= 12U &&
        stack_range(frame_ebp, 0x18U) &&
        stack_range(frame_ebp - 8U, 8U)) {
        const uint32_t caller_ebp = MEM32(frame_ebp);
        const uint32_t overlapping_word = MEM32(frame_ebp + 0x0EU);
        const uint32_t ecx =
            (overlapping_word & UINT32_C(0xFFFF0000)) |
            (overlapping_word & UINT32_C(0x0000800F));
        uint32_t eax = MEM32(frame_ebp + 0x10U) + UINT32_C(0x3FE);
        double value;

        memcpy(&value, hle_ptr(frame_ebp + 8U), sizeof value);
        memcpy(hle_ptr(frame_ebp - 8U), &value, sizeof value);
        eax = (eax << 4U) | ecx;
        MEM16(frame_ebp - 2U) = (uint16_t)eax;
        /* The packed word aliases the last two bytes of the local QWORD. */
        memcpy(&value, hle_ptr(frame_ebp - 8U), sizeof value);

        g_eax = eax;
        g_ecx = ecx;
        g_ebp = caller_ebp;
        _flag_a = eax;
        _flag_b = eax;
        _cf = 0U;
        _flag_k = FK_TEST;
        push_x87_result(value);
        g_esp = entry_esp + 4U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004177F8: shared floating-point formatter epilogue.
 *
 * The entry inherits the frame established by sub_00417742. It publishes
 * the final exponent, returns the pending double in ST(0), restores ESI
 * from the parent's saved-register slot, then performs LEAVE; RET.
 */
void sub_004177F8(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004177F8));
    mach_enter();

    if (frame_ebp >= 8U &&
        stack_range(frame_ebp, 0x14U) &&
        stack_range(frame_ebp - 8U, 8U) &&
        stack_range(entry_esp, 4U)) {
        const uint32_t output = MEM32(frame_ebp + 0x10U);
        if (stack_range(output, 4U)) {
            const uint32_t caller_ebp = MEM32(frame_ebp);
            const uint32_t restored_esi = MEM32(entry_esp);
            double value;

            memcpy(&value, hle_ptr(frame_ebp - 8U), sizeof value);
            MEM32(output) = g_esi;
            push_x87_result(value);
            g_eax = output;
            g_esi = restored_esi;
            g_ebp = caller_ebp;
            g_esp = frame_ebp + 8U;
        }
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}



/* Restore a CRT routine's saved EDI/ESI/EBX and its inherited EBP frame. */
static void spinwin_crt_restore_saved_frame(uint32_t entry_esp,
                                             uint32_t frame_ebp)
{
    if (frame_ebp <= UINT32_MAX - 8U &&
        stack_range(entry_esp, 12U) &&
        stack_range(frame_ebp, 8U)) {
        const uint32_t restored_edi = MEM32(entry_esp);
        const uint32_t restored_esi = MEM32(entry_esp + 4U);
        const uint32_t restored_ebx = MEM32(entry_esp + 8U);
        const uint32_t restored_ebp = MEM32(frame_ebp);

        g_edi = restored_edi;
        g_esi = restored_esi;
        g_ebx = restored_ebx;
        g_ebp = restored_ebp;
        g_esp = frame_ebp + 8U;
    }
}

/* Restore the common CRT cleanup tail after two stack arguments. */
static void spinwin_crt_restore_cleanup_frame(uint32_t entry_esp)
{
    if (stack_range(entry_esp, 28U)) {
        const uint32_t restored_edi = MEM32(entry_esp);
        const uint32_t restored_esi = MEM32(entry_esp + 4U);
        const uint32_t restored_ebp = MEM32(entry_esp + 8U);
        const uint32_t restored_ebx = MEM32(entry_esp + 12U);
        const uint32_t restored_ecx = MEM32(entry_esp + 20U);

        g_edi = restored_edi;
        g_esi = restored_esi;
        g_ebp = restored_ebp;
        g_ebx = restored_ebx;
        g_ecx = restored_ecx;
        g_esp = entry_esp + 28U;
    }
}



/*
 * sub_00417843: perform the small set of x87 operations selected by CL.
 * The constants are the executable's 80-bit values at 0x00424E68
 * (2^1041) and 0x00424E74 (a positive value below binary64 range).
 *
 * FWAIT raises an unmasked pending x87 exception on native x86. This HLE
 * records the architected status bits, but the host runtime still does not
 * dispatch an unmasked #MF through the guest SEH chain.
 */
void sub_00417843(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00417843));
    mach_enter();

    if (entry_esp >= 12U &&
        stack_range(entry_esp - 12U, 8U) &&
        stack_range(entry_esp - 4U, 4U) &&
        stack_range(entry_esp, 8U)) {
        const uint8_t control = MEM8(entry_esp + 4U);
        const uint32_t scratch = entry_esp - 12U;

        MEM32(entry_esp - 4U) = saved_ebp; /* PUSH EBP */
        g_ebp = entry_esp - 4U;
        g_ecx = (g_ecx & UINT32_C(0xFFFFFF00)) | control;

        /* FLDT 2^1041; FISTP m32int -> integer-indefinite + IE. */
        if ((control & 0x01U) != 0U) {
            MEM32(entry_esp + 4U) = UINT32_C(0x80000000);
            spinwin_fpu_record_exceptions(UINT16_C(0x0001));
        }

        /*
         * The selected status branch stores the enormous extended value
         * as binary64. It overflows to +infinity and sets OE|PE. FNSTSW AX
         * is executed after that conversion and preserves EAX's upper word.
         */
        if ((control & 0x08U) != 0U) {
            const double huge = INFINITY; /* 2^1041 -> masked binary64 overflow. */
            spinwin_fpu_record_exceptions(UINT16_C(0x0028));
            memcpy(hle_ptr(scratch), &huge, sizeof huge);
            g_eax = (g_eax & UINT32_C(0xFFFF0000)) |
                    (uint32_t)spinwin_fpu_status_word;
        }

        /* FLDT tiny; FSTP m64real -> zero with UE|PE. */
        if ((control & 0x10U) != 0U) {
            const double tiny = 0.0; /* 2^-4095 -> masked binary64 underflow. */
            spinwin_fpu_record_exceptions(UINT16_C(0x0030));
            memcpy(hle_ptr(scratch), &tiny, sizeof tiny);
        }

        /*
         * FLDZ; FLD1; FDIVP ST(1),ST(0); FSTP ST(0) computes 0/1
         * and balances the x87 stack. It does not divide by zero.
         */
        if ((control & 0x04U) != 0U) {
            /* No externally visible state change beyond the balanced x87 stack. */
        }

        /* FLDPI; FSTP m64real rounds pi to binary64 and sets PE. */
        if ((control & 0x20U) != 0U) {
            const double pi = 3.14159265358979323846264338327950288;
            memcpy(hle_ptr(scratch), &pi, sizeof pi);
            spinwin_fpu_record_exceptions(UINT16_C(0x0020));
        }

        g_ebp = MEM32(entry_esp - 4U); /* LEAVE restores the saved frame. */
        g_esp = entry_esp + 4U;

        /* The last native instruction is TEST CL,20h. */
        _flag_a = (uint32_t)control << 24U;
        _flag_b = UINT32_C(0x20) << 24U;
        _cf = 0U;
        _flag_k = FK_NARROW(FK_TEST, 24);
    } else {
        g_ebp = saved_ebp;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00417899: buffered CRT character reader.
 *
 * A FILE-like stream supplies its descriptor, buffer, cursor, count, flags,
 * and buffer size. The lower-level text-mode reader remains the lifted
 * sub_00417972; this entry owns stream initialization and the one-byte
 * buffered return.
 */
void sub_00417899(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00417899));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t stream = MEM32(entry_esp + 4U);
        if (stack_range(stream, 0x1CU)) {
            uint32_t stream_flags = MEM32(stream + 0x0CU);

            if ((stream_flags & UINT32_C(0x83)) != 0U &&
                (stream_flags & UINT32_C(0x40)) == 0U) {
                if ((stream_flags & UINT32_C(0x02)) != 0U) {
                    MEM32(stream + 0x0CU) =
                        stream_flags | UINT32_C(0x20);
                } else {
                    stream_flags |= UINT32_C(0x01);
                    MEM32(stream + 0x0CU) = stream_flags;
                    g_esi = stream;

                    if ((stream_flags & UINT32_C(0x10C)) == 0U) {
                        const uint32_t init_args[1] = {stream};
                        (void)hle_call_guest(UINT32_C(0x0041A25A),
                                             1, init_args);
                        RECOMP_FLAGS_IN();
                        g_ecx = stream; /* Original POP ECX removes the pushed stream arg. */
                    } else {
                        const uint32_t base = MEM32(stream + 0x08U);
                        MEM32(stream) = base;
                    }

                    const uint32_t read_args[3] = {
                        MEM32(stream + 0x10U),
                        MEM32(stream + 0x08U),
                        MEM32(stream + 0x18U)
                    };
                    result = hle_call_guest(UINT32_C(0x00417972),
                                            3, read_args);
                    RECOMP_FLAGS_IN();
                    MEM32(stream + 0x04U) = result;

                    if (result == 0U || result == UINT32_MAX) {
                        const uint32_t error_flag =
                            result == 0U ? UINT32_C(0x10)
                                         : UINT32_C(0x20);
                        MEM32(stream + 0x0CU) |= error_flag;
                        MEM32(stream + 0x04U) = 0U;
                        result = UINT32_MAX;
                    } else {
                        stream_flags = MEM32(stream + 0x0CU);
                        if ((stream_flags & UINT32_C(0x82)) == 0U) {
                            const uint32_t descriptor =
                                MEM32(stream + 0x10U);
                            uint32_t descriptor_record = 0U;

                            if (descriptor == UINT32_MAX) {
                                descriptor_record = UINT32_C(0x00424F18);
                            } else if ((int32_t)descriptor >= 0) {
                                const uint32_t page = descriptor >> 5U;
                                const uint32_t table_slot =
                                    UINT32_C(0x00919C60) + page * 4U;
                                if (page < 64U &&
                                    stack_range(table_slot, 4U)) {
                                    const uint32_t records =
                                        MEM32(table_slot);
                                    const uint64_t record_address =
                                        (uint64_t)records +
                                        (uint64_t)(descriptor & 31U) * 8U;
                                    if (records != 0U &&
                                        record_address <= UINT32_MAX &&
                                        stack_range((uint32_t)record_address,
                                                    8U)) {
                                        descriptor_record =
                                            (uint32_t)record_address;
                                    }
                                }
                            }

                            if (descriptor_record != 0U &&
                                stack_range(descriptor_record + 4U, 1U) &&
                                (MEM8(descriptor_record + 4U) &
                                 UINT8_C(0x82)) == UINT8_C(0x82)) {
                                stream_flags |= UINT32_C(0x20);
                                MEM32(stream + 0x0CU) = stream_flags;
                            }
                        }

                        if (MEM32(stream + 0x18U) == UINT32_C(0x200) &&
                            (stream_flags & UINT32_C(0x08)) != 0U &&
                            (stream_flags & UINT32_C(0x400)) == 0U) {
                            MEM32(stream + 0x18U) = UINT32_C(0x1000);
                        }

                        const uint32_t cursor = MEM32(stream);
                        if (stack_range(cursor, 1U)) {
                            const uint32_t remaining = result - 1U;
                            const uint32_t next_cursor = cursor + 1U;
                            result = MEM8(cursor);
                            MEM32(stream + 0x04U) = remaining;
                            MEM32(stream) = next_cursor;
                            g_ecx = next_cursor;
                            _flag_a = cursor;
                            _flag_b = 1U;
                            _cf = 0U;
                            _flag_k = FK_ADD;
                        } else {
                            result = UINT32_MAX;
                        }
                        g_edx = stream_flags;
                    }
                }
            }
        }
    }

    g_esi = saved_esi;
    g_eax = result;
    if (result == UINT32_MAX) {
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00417972: CRT descriptor-level text-mode read.
 *
 * ReadFile performs the actual transfer. This routine validates the CRT
 * descriptor, handles the descriptor's one-byte pushback slot, maps Win32
 * read errors to errno, translates CR/LF and Ctrl-Z in text mode, and
 * rewinds one byte when a trailing CR requires the next call to see LF.
 */
void sub_00417972(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t frame_ebp = entry_esp - 4U;
    const uint32_t bytes_read_address = frame_ebp - 0x0CU;
    const uint32_t local_count_address = frame_ebp - 0x08U;
    const uint32_t peek_address = frame_ebp - 1U;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00417972));
    mach_enter();

    if (entry_esp >= 0x1CU &&
        stack_range(entry_esp - 0x1CU, 0x2CU) &&
        stack_range(bytes_read_address, 4U) &&
        stack_range(peek_address, 1U)) {
        const uint32_t descriptor = MEM32(entry_esp + 4U);
        const uint32_t destination = MEM32(entry_esp + 8U);
        const uint32_t requested = MEM32(entry_esp + 0x0CU);
        const uint32_t descriptor_count =
            MEM32(UINT32_C(0x00919D60));
        const uint32_t record =
            descriptor < descriptor_count
                ? spinwin_allocator_page_record(descriptor) : 0U;

        MEM32(frame_ebp) = caller_ebp;
        MEM32(frame_ebp - 0x10U) = saved_ebx;
        MEM32(frame_ebp - 0x14U) = saved_esi;
        MEM32(frame_ebp - 0x18U) = saved_edi;
        MEM32(local_count_address) = 0U;
        MEM32(bytes_read_address) = 0U;
        g_ebp = frame_ebp;
        g_esp = entry_esp - 0x1CU;

        if (record == 0U || (MEM8(record + 4U) & 1U) == 0U) {
            MEM32(UINT32_C(0x00918804)) = 0U;
            MEM32(UINT32_C(0x00918800)) = 9U;
            result = UINT32_MAX;
            _flag_a = result;
            _flag_b = result;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            uint32_t descriptor_flags = MEM8(record + 4U);
            const uint32_t handle = MEM32(record);
            uint32_t read_destination = destination;
            uint32_t read_length = requested;
            uint32_t prefix_count = 0U;

            g_esi = descriptor;
            g_ebx = UINT32_C(0x00919C60) +
                    (descriptor >> 5U) * 4U;
            g_edi = destination;
            g_ecx = destination;
            g_edx = descriptor_flags;

            if (requested == 0U || (descriptor_flags & 2U) != 0U) {
                result = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else {
                if ((descriptor_flags & UINT32_C(0x48)) != 0U &&
                    MEM8(record + 5U) != UINT8_C(0x0A)) {
                    if (destination == 0U ||
                        (uint64_t)destination + 1U > UINT32_MAX) {
                        result = UINT32_MAX;
                        goto spinwin_read_done;
                    }
                    MEM8(destination) = MEM8(record + 5U);
                    MEM8(record + 5U) = UINT8_C(0x0A);
                    read_destination = destination + 1U;
                    read_length = requested - 1U;
                    prefix_count = 1U;
                    MEM32(local_count_address) = 1U;
                    g_ecx = read_destination;
                }

                MEM32(bytes_read_address) = 0U;
                {
                    const uint32_t read_args[5] = {
                        handle, read_destination, read_length,
                        bytes_read_address, 0U
                    };
                    const uint32_t read_ok = hle_call_guest(
                        MEM32(UINT32_C(0x0041D09C)), 5, read_args);
                    RECOMP_FLAGS_IN();

                    if (read_ok == 0U) {
                        const uint32_t error_code = hle_call_guest(
                            MEM32(UINT32_C(0x0041D0A8)), 0, NULL);
                        RECOMP_FLAGS_IN();
                        g_ecx = error_code;

                        if (error_code == 5U) {
                            MEM32(UINT32_C(0x00918800)) = 9U;
                            MEM32(UINT32_C(0x00918804)) = 5U;
                            result = UINT32_MAX;
                        } else if (error_code == UINT32_C(0x6D)) {
                            result = 0U;
                        } else {
                            (void)hle_call_guest(
                                UINT32_C(0x0041A4D5), 1, &error_code);
                            RECOMP_FLAGS_IN();
                            result = UINT32_MAX;
                        }
                    } else {
                        uint32_t bytes_read = MEM32(bytes_read_address);
                        if (bytes_read > read_length)
                            bytes_read = read_length;
                        MEM32(local_count_address) =
                            prefix_count + bytes_read;

                        if ((descriptor_flags & UINT32_C(0x80)) == 0U) {
                            result = prefix_count + bytes_read;
                            _flag_a = descriptor_flags;
                            _flag_b = UINT32_C(0x80);
                            _cf = 0U;
                            _flag_k = FK_TEST;
                        } else {
                            if (bytes_read != 0U &&
                                stack_range(read_destination, 1U) &&
                                MEM8(read_destination) == UINT8_C(0x0A)) {
                                descriptor_flags |= UINT32_C(0x04);
                            } else {
                                descriptor_flags &= ~UINT32_C(0x04);
                            }
                            MEM8(record + 4U) = (uint8_t)descriptor_flags;

                            uint64_t input_cursor = destination;
                            const uint64_t input_end =
                                (uint64_t)destination +
                                prefix_count + bytes_read;
                            uint64_t output_cursor = destination;
                            g_ecx = (uint32_t)input_end;
                            g_edx = bytes_read;

                            while (input_cursor < input_end &&
                                   input_cursor <= UINT32_MAX &&
                                   output_cursor <= UINT32_MAX) {
                                const uint32_t input =
                                    (uint32_t)input_cursor;
                                const uint32_t output =
                                    (uint32_t)output_cursor;
                                if (!stack_range(input, 1U) ||
                                    !stack_range(output, 1U))
                                    break;

                                const uint8_t character = MEM8(input);
                                if (character == UINT8_C(0x1A)) {
                                    if ((descriptor_flags &
                                         UINT32_C(0x40)) == 0U) {
                                        descriptor_flags |= UINT32_C(0x02);
                                        MEM8(record + 4U) =
                                            (uint8_t)descriptor_flags;
                                    }
                                    break;
                                }

                                if (character != UINT8_C(0x0D)) {
                                    MEM8(output) = character;
                                    ++output_cursor;
                                    ++input_cursor;
                                    continue;
                                }

                                ++input_cursor;
                                if (input_cursor < input_end) {
                                    const uint8_t following =
                                        MEM8((uint32_t)input_cursor);
                                    if (following == UINT8_C(0x0A)) {
                                        ++input_cursor;
                                        MEM8((uint32_t)output_cursor) =
                                            UINT8_C(0x0A);
                                    } else {
                                        MEM8((uint32_t)output_cursor) =
                                            UINT8_C(0x0D);
                                    }
                                    ++output_cursor;
                                    continue;
                                }

                                /* A CR at the end of this transfer needs one
                                 * byte of look-ahead from the same handle. */
                                MEM32(bytes_read_address) = 0U;
                                MEM8(peek_address) = 0U;
                                const uint32_t peek_args[5] = {
                                    handle, peek_address, 1U,
                                    bytes_read_address, 0U
                                };
                                const uint32_t peek_ok = hle_call_guest(
                                    MEM32(UINT32_C(0x0041D09C)), 5,
                                    peek_args);
                                RECOMP_FLAGS_IN();

                                if (peek_ok == 0U) {
                                    const uint32_t peek_error = hle_call_guest(
                                        MEM32(UINT32_C(0x0041D0A8)), 0, NULL);
                                    RECOMP_FLAGS_IN();
                                    if (peek_error != 0U) {
                                        MEM8((uint32_t)output_cursor) =
                                            UINT8_C(0x0D);
                                        ++output_cursor;
                                        break;
                                    }
                                }

                                if (MEM32(bytes_read_address) == 0U) {
                                    MEM8((uint32_t)output_cursor) =
                                        UINT8_C(0x0D);
                                    ++output_cursor;
                                    break;
                                }

                                const uint8_t following =
                                    MEM8(peek_address);
                                descriptor_flags = MEM8(record + 4U);
                                if ((descriptor_flags &
                                     UINT32_C(0x48)) != 0U) {
                                    if (following == UINT8_C(0x0A)) {
                                        MEM8((uint32_t)output_cursor) =
                                            UINT8_C(0x0A);
                                        ++output_cursor;
                                    } else {
                                        MEM8((uint32_t)output_cursor) =
                                            UINT8_C(0x0D);
                                        ++output_cursor;
                                        MEM8(record + 5U) = following;
                                    }
                                } else if (output_cursor == destination &&
                                           following == UINT8_C(0x0A)) {
                                    MEM8((uint32_t)output_cursor) =
                                        UINT8_C(0x0A);
                                    ++output_cursor;
                                } else {
                                    const uint32_t seek_args[3] = {
                                        descriptor, UINT32_MAX, 1U
                                    };
                                    (void)hle_call_guest(
                                        UINT32_C(0x00418052), 3, seek_args);
                                    RECOMP_FLAGS_IN();
                                    if (following != UINT8_C(0x0A)) {
                                        MEM8((uint32_t)output_cursor) =
                                            UINT8_C(0x0D);
                                        ++output_cursor;
                                    }
                                }
                                break;
                            }

                            result = (uint32_t)(output_cursor - destination);
                            _flag_a = (uint32_t)output_cursor;
                            _flag_b = destination;
                            _cf = (uint32_t)(output_cursor < destination);
                            _flag_k = FK_CMP;
                            g_ecx = (uint32_t)input_end;
                            g_edx = descriptor_flags;
                        }
                    }
                }
            }
        }
    }

spinwin_read_done:
    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = caller_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041796D: stream-reader failure return.
 * OR EAX,-1; POP ESI; RET.
 */
void sub_0041796D(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x0041796D));
    mach_enter();

    g_eax = UINT32_MAX;
    if (stack_range(entry_esp, 8U)) {
        g_esi = MEM32(entry_esp);
        g_esp = entry_esp + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_00417B60: error return followed by the shared B63 epilogue. */
void sub_00417B60(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00417B60));
    mach_enter();

    g_eax = UINT32_MAX;
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_00417B63: shared cdecl epilogue preserving the incoming EAX and flags. */
void sub_00417B63(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00417B63));
    mach_enter();

    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041804A: descriptor-writer error return and shared frame cleanup. */
void sub_0041804A(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x0041804A));
    mach_enter();

    g_eax = UINT32_MAX;
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00418052: CRT descriptor file-position seek.
 *
 * Resolve the active CRT descriptor, call SetFilePointer(handle, distance,
 * NULL, origin), and distinguish the valid -1 file position from failure by
 * consulting GetLastError. A successful seek clears the descriptor EOF bit.
 */
void sub_00418052(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00418052));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t descriptor = MEM32(entry_esp + 4U);
        const uint32_t distance = MEM32(entry_esp + 8U);
        const uint32_t origin = MEM32(entry_esp + 12U);
        const uint32_t descriptor_count =
            MEM32(UINT32_C(0x00919D60));
        const uint32_t record =
            descriptor < descriptor_count
                ? spinwin_allocator_page_record(descriptor) : 0U;

        g_esi = descriptor;
        g_edi = UINT32_C(0x00919C60) +
                (descriptor >> 5U) * 4U;

        if (record == 0U || (MEM8(record + 4U) & 1U) == 0U) {
            MEM32(UINT32_C(0x00918804)) = 0U;
            MEM32(UINT32_C(0x00918800)) = 9U;
        } else {
            const uint32_t handle = MEM32(record);
            const uint32_t seek_args[4] = {
                handle, distance, 0U, origin
            };
            const uint32_t seek_target =
                MEM32(UINT32_C(0x0041D094));
            const uint32_t seek_result =
                hle_call_guest(seek_target, 4, seek_args);
            RECOMP_FLAGS_IN();
            g_ebx = seek_result;

            uint32_t error_code = 0U;
            if (seek_result == UINT32_MAX) {
                const uint32_t error_target =
                    MEM32(UINT32_C(0x0041D0A8));
                error_code =
                    hle_call_guest(error_target, 0, NULL);
                RECOMP_FLAGS_IN();
                g_ecx = error_code;

                if (error_code != 0U) {
                    (void)hle_call_guest(
                        UINT32_C(0x0041A4D5), 1, &error_code);
                    RECOMP_FLAGS_IN();
                    g_ecx = error_code;
                }
            }

            if (error_code == 0U) {
                const uint8_t updated_flags =
                    (uint8_t)(MEM8(record + 4U) & UINT8_C(0xFD));
                MEM8(record + 4U) = updated_flags;
                result = seek_result;
                _flag_a = (uint32_t)updated_flags << 24U;
                _flag_b = UINT32_C(0xFD) << 24U;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
            }
        }
    }

    if (result == UINT32_MAX &&
        (_flag_k != FK_NARROW(FK_TEST, 24))) {
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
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
 * sub_00416FF8: report one CRT floating-point error.
 *
 * With the runtime's error-reporting toggle disabled, forward the original
 * six arguments (nine stack DWORDs, including three doubles) to the game's
 * math-error callback. With the toggle enabled, install math-error code
 * 0x21, update the x87 control word, and return the input double in ST(0).
 */
void sub_00416FF8(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = entry_esp - 4U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416FF8));
    mach_enter();

    uint32_t result = 0U;
    if (entry_esp >= 4U && stack_range(frame_ebp, 0x1CU) &&
        stack_range(frame_ebp + 0x0CU, 8U)) {
        const uint32_t caller_ebp = MEM32(frame_ebp);
        const uint32_t argument_a = MEM32(frame_ebp + 8U);
        const uint32_t argument_b_low = MEM32(frame_ebp + 0x0CU);
        const uint32_t argument_b_high = MEM32(frame_ebp + 0x10U);
        const uint32_t error_type = MEM32(frame_ebp + 0x14U);

        if (MEM32(UINT32_C(0x004255F0)) == 0U) {
            const uint32_t callback_args[9] = {
                1U,
                argument_a,
                argument_b_low,
                argument_b_high,
                0U,
                0U,
                argument_b_low,
                argument_b_high,
                error_type
            };
            result = hle_call_guest(UINT32_C(0x004175AD), 9, callback_args);
            RECOMP_FLAGS_IN();
        } else {
            const uint32_t control_args[2] = {
                UINT32_C(0xFFFF),
                error_type
            };
            MEM32(UINT32_C(0x00918800)) = UINT32_C(0x21);
            result = hle_call_guest(UINT32_C(0x00417820), 2, control_args);
            RECOMP_FLAGS_IN();

            double value;
            memcpy(&value, hle_ptr(frame_ebp + 0x0CU), sizeof value);
            push_x87_result(value);
            g_ecx = UINT32_C(0xFFFF); /* The original pops both helper arguments. */
        }

        g_ebp = caller_ebp;
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_004170E3: translate the x87 status into a Win32 floating-point
 * exception record and a CONTEXT-like floating-point save area. The six
 * cdecl arguments are (context, status_word, exception_flags, context_flags,
 * input_double, result_double). RaiseException receives a pointer to the
 * original argument vector, exactly as in the PE instruction stream.
 */
void sub_004170E3(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004170E3));
    mach_enter();
    RECOMP_FLAGS_IN();

    if (entry_esp <= UINT32_MAX - 28U &&
        stack_range(entry_esp, 28U)) {
        const uint32_t context = MEM32(entry_esp + 4U);
        const uint32_t status_pointer = MEM32(entry_esp + 8U);
        const uint32_t exception_flags = MEM32(entry_esp + 12U);
        const uint32_t context_flags = MEM32(entry_esp + 16U);
        const uint32_t input_double = MEM32(entry_esp + 20U);
        const uint32_t result_double = MEM32(entry_esp + 24U);
        if (stack_range(context, 0x54U) &&
            stack_range(status_pointer, 4U) &&
            stack_range(input_double, 8U) &&
            stack_range(result_double, 8U) &&
            stack_range(SPINWIN_RAISE_EXCEPTION_IAT, 4U)) {
            uint32_t status = MEM32(status_pointer);
            uint32_t context_control = MEM32(context);
            uint32_t exception_code = exception_flags;
            uint32_t exception_context = 0U;
            uint32_t mapped_status = 0U;
            uint32_t translated_status = 0U;
            uint32_t x87_status = 0U;
            uint32_t x87_clear_status = 0U;

            /* Prologue constants: EBX=1 and the temporary EDI mask=2. */
            g_ebx = 1U;
            g_esi = status_pointer;
            g_edi = 2U;
            g_ebp = entry_esp - 4U;

            MEM32(context + 4U) = 0U;
            MEM32(context + 8U) = 0U;
            MEM32(context + 0x0CU) = 0U;

            /*
             * Translate the five exception-enable bits. Later matches
             * intentionally replace the earlier exception code.
             */
            if ((exception_flags & 0x10U) != 0U) {
                exception_context |= 0x01U;
                exception_code = UINT32_C(0xC000008F);
            }
            if ((exception_flags & 0x02U) != 0U) {
                exception_context |= 0x02U;
                exception_code = UINT32_C(0xC0000093);
            }
            if ((exception_flags & 0x01U) != 0U) {
                exception_context |= 0x04U;
                exception_code = UINT32_C(0xC0000091);
            }
            if ((exception_flags & 0x04U) != 0U) {
                exception_context |= 0x08U;
                exception_code = UINT32_C(0xC000008E);
            }
            if ((exception_flags & 0x08U) != 0U) {
                exception_context |= 0x10U;
                exception_code = UINT32_C(0xC0000090);
            }
            MEM32(context + 4U) = exception_context;
            MEM32(entry_esp + 12U) = exception_code;

            /* FSTSW AX: preserve the x87 status bits in the context. */
            x87_status = hle_call_guest(UINT32_C(0x00417803), 0, NULL);
            RECOMP_FLAGS_IN();
            if ((x87_status & 0x01U) != 0U)
                MEM32(context + 0x0CU) |= 0x10U;
            if ((x87_status & 0x04U) != 0U)
                MEM32(context + 0x0CU) |= 0x08U;
            if ((x87_status & 0x08U) != 0U)
                MEM32(context + 0x0CU) |= 0x04U;
            if ((x87_status & 0x10U) != 0U)
                MEM32(context + 0x0CU) |= 0x02U;
            if ((x87_status & 0x20U) != 0U)
                MEM32(context + 0x0CU) |= 0x01U;

            /*
             * Map the inverted x87 status bits into the floating-point
             * context status byte at +8. The five destinations are 4..0.
             */
            mapped_status |= ((~status) & 0x01U) << 4U;
            mapped_status |= ((~status) & 0x04U) << 1U;
            mapped_status |= ((~status) >> 1U) & 0x04U;
            mapped_status |= ((~status) >> 3U) & 0x02U;
            mapped_status |= ((~status) >> 5U) & 0x01U;
            MEM32(context + 8U) = mapped_status;

            /* FNCLEX after FNSTSW: clear the pending x87 exception flags. */
            x87_clear_status =
                hle_call_guest(UINT32_C(0x00417811), 0, NULL);
            RECOMP_FLAGS_IN();
            (void)x87_clear_status;

            /*
             * Translate the two x87 control fields into the context flags.
             * These are deliberately separate tables: the original code
             * handles 0x0c00 and 0x0300 with different masks.
             */
            switch (status & 0x0C00U) {
            case 0x0000U:
                context_control &= ~UINT32_C(0x00000003);
                break;
            case 0x0400U:
                context_control =
                    (context_control & ~UINT32_C(0x00000002)) | 1U;
                break;
            case 0x0800U:
                context_control =
                    (context_control & ~UINT32_C(0x00000001)) | 2U;
                break;
            default:
                context_control |= 3U;
                break;
            }

            switch (status & 0x0300U) {
            case 0x0000U:
                context_control =
                    (context_control & ~UINT32_C(0x0000001C)) | 8U;
                break;
            case 0x0200U:
                context_control =
                    (context_control & ~UINT32_C(0x00000018)) | 4U;
                break;
            case 0x0300U:
                context_control &= ~UINT32_C(0x00000023);
                break;
            default:
                break;
            }

            context_control =
                (context_control & UINT32_C(0xFFFE001F)) |
                ((context_flags & 0x0FFFU) << 5U);
            MEM32(context) = context_control;

            /* Copy the two extended floating-point register values. */
            MEM32(context + 0x20U) =
                (MEM32(context + 0x20U) | 1U) & ~UINT32_C(0x1C);
            MEM32(context + 0x20U) |= 2U;
            memcpy(hle_ptr(context + 0x10U),
                   hle_ptr(input_double), 8U);

            MEM32(context + 0x50U) =
                (MEM32(context + 0x50U) | 1U) & ~UINT32_C(0x1C);
            MEM32(context + 0x50U) |= 2U;
            memcpy(hle_ptr(context + 0x40U),
                   hle_ptr(result_double), 8U);

            /*
             * RaiseException(code, 0, 1, &context). The fourth argument is
             * the original six-word parameter vector, not a host pointer.
             */
            {
                const uint32_t raise_args[4] = {
                    exception_code, 0U, 1U, entry_esp + 4U
                };
                const uint32_t raise_exception =
                    MEM32(SPINWIN_RAISE_EXCEPTION_IAT);
                if (raise_exception != 0U) {
                    (void)hle_call_guest(raise_exception, 4, raise_args);
                    RECOMP_FLAGS_IN();
                }
            }

            /*
             * A returning handler clears the exception bits copied into
             * context +8, then updates the source status control fields
             * from the translated context control word.
             */
            if ((mapped_status & 0x10U) != 0U)
                status &= ~UINT32_C(0x00000001);
            if ((mapped_status & 0x08U) != 0U)
                status &= ~UINT32_C(0x00000004);
            if ((mapped_status & 0x04U) != 0U)
                status &= ~UINT32_C(0x00000008);
            if ((mapped_status & 0x02U) != 0U)
                status &= ~UINT32_C(0x00000010);
            if ((mapped_status & 0x01U) != 0U)
                status &= ~UINT32_C(0x00000020);

            switch (context_control & 3U) {
            case 0U:
                status &= UINT32_C(0xFFFFF3FF);
                break;
            case 1U:
                status = (status & UINT32_C(0xFFFFF3FF)) | 0x0400U;
                break;
            case 2U:
                status = (status & UINT32_C(0xFFFFF3FF)) | 0x0800U;
                break;
            default:
                status |= 0x0C00U;
                break;
            }

            translated_status = (context_control >> 2U) & 7U;
            switch (translated_status) {
            case 0U:
                status = (status & UINT32_C(0xFFFFF3FF)) | 0x0300U;
                g_ecx = status;
                _flag_a = (status & 0x0000FF00U) << 16U;
                _flag_b = _flag_a;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                break;
            case 1U:
                status = (status & UINT32_C(0xFFFFF3FF)) | 0x0200U;
                g_ecx = status;
                _flag_a = (status & 0x0000FF00U) << 16U;
                _flag_b = _flag_a;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                break;
            case 2U: {
                const uint32_t before_and = status;
                status &= UINT32_C(0xFFFFF3FF);
                g_ecx = 0U;
                _flag_a = before_and;
                _flag_b = UINT32_C(0xFFFFF3FF);
                _cf = 0U;
                _flag_k = FK_TEST;
                break;
            }
            default:
                g_ecx = translated_status - 2U;
                _flag_a = translated_status - 1U;
                _flag_b = 1U;
                _cf = 0U;
                _flag_k = FK_DEC;
                break;
            }
            g_edx = UINT32_C(0xFFFFF3FF);
            MEM32(status_pointer) = status;

            /* The final x87 store copies the context result back to arg6. */
            memcpy(hle_ptr(result_double),
                   hle_ptr(context + 0x40U), 8U);
            result = context;
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041704B: CRT floating-point operation/error wrapper.
 *
 * The translator receives the caller's operation inputs and an in-place
 * result slot. If it cannot classify the operation directly, the wrapper
 * builds the exception context consumed by sub_004170E3. A mapped exception
 * is reported through the registered matherr callback only when reporting is
 * disabled; otherwise the CRT publishes the error category and updates the
 * x87 control word before returning the translated double in ST(0).
 */
void sub_0041704B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebp = g_ebp;
    const uint32_t frame_ebp = entry_esp - 4U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041704B));
    mach_enter();

    if (entry_esp >= 0x5CU &&
        stack_range(frame_ebp - 0x58U, 0x58U) &&
        stack_range(frame_ebp, 0x28U)) {
        const uint32_t operation_flags = MEM32(frame_ebp + 0x08U);
        const uint32_t operation_code = MEM32(frame_ebp + 0x0CU);
        const uint32_t error_mask = MEM32(frame_ebp + 0x20U);
        const uint32_t local_context = frame_ebp - 0x58U;
        const uint32_t translate_args[3] = {
            operation_flags, frame_ebp + 0x18U, error_mask
        };

        MEM32(frame_ebp) = caller_ebp;
        g_ebp = frame_ebp;
        g_esp = local_context;

        result = hle_call_guest(UINT32_C(0x00417396), 3, translate_args);
        RECOMP_FLAGS_IN();

        if (result == 0U) {
            const uint32_t exception_args[6] = {
                local_context,
                frame_ebp + 0x20U,
                operation_flags,
                operation_code,
                frame_ebp + 0x10U,
                frame_ebp + 0x18U
            };
            if (stack_range(frame_ebp - 0x20U, 4U))
                MEM32(frame_ebp - 0x20U) &= ~UINT32_C(1);
            result = hle_call_guest(UINT32_C(0x004170E3), 6, exception_args);
            RECOMP_FLAGS_IN();
        }

        result = hle_call_guest(UINT32_C(0x00417680), 1, &operation_flags);
        RECOMP_FLAGS_IN();
        g_ecx = operation_flags; /* The original pops the mapper argument. */

        if (MEM32(UINT32_C(0x004255F0)) == 0U && result != 0U) {
            uint32_t argument_b_low = MEM32(frame_ebp + 0x10U);
            uint32_t argument_b_high = MEM32(frame_ebp + 0x14U);
            uint32_t argument_c_low = MEM32(frame_ebp + 0x18U);
            uint32_t argument_c_high = MEM32(frame_ebp + 0x1CU);
            const uint32_t callback_args[9] = {
                result,
                operation_code,
                argument_b_low,
                argument_b_high,
                0U,
                0U,
                argument_c_low,
                argument_c_high,
                error_mask
            };
            result = hle_call_guest(UINT32_C(0x004175AD), 9, callback_args);
            RECOMP_FLAGS_IN();
        } else {
            result = hle_call_guest(UINT32_C(0x00417635), 1, &result);
            RECOMP_FLAGS_IN();

            /*
             * Keep the original push order used by the CRT control-word
             * helper bridge: push 0xFFFF, then the caller's error mask.
             */
            const uint32_t control_args[2] = {
                UINT32_C(0xFFFF), error_mask
            };
            result = hle_call_guest(UINT32_C(0x00417820), 2, control_args);
            RECOMP_FLAGS_IN();

            double value;
            memcpy(&value, hle_ptr(frame_ebp + 0x18U), sizeof value);
            push_x87_result(value);
            g_ecx = UINT32_C(0xFFFF); /* The shared tail pops both helper words. */
        }

        g_ebp = caller_ebp;
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    _flag_a = result;
    _flag_b = result;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00417396: translate enabled x87 conditions into adjusted CRT results.
 *
 * The normalizer returns a frexp-style significand in ST(0) and its binary
 * exponent through the local output pointer. For the underflow path the
 * original code rewrites the significand's exponent to one, then shifts the
 * complete 64-bit encoding right; discarded low bits set a sticky/inexact
 * indicator. This is intentionally kept as integer bit manipulation rather
 * than host ldexp(), so the guest's truncation and status behavior match.
 */
void sub_00417396(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebp = g_ebp;
    uint32_t frame_ebp = 0U;
    uint32_t operation_flags = 0U;
    uint32_t exception_mask = 0U;
    uint32_t result_pointer = 0U;
    uint32_t remaining_flags = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00417396));
    mach_enter();

    if (entry_esp >= 0x18U) {
        frame_ebp = entry_esp - 4U;
        if (stack_range(frame_ebp - 0x18U, 0x30U)) {
            operation_flags = MEM32(frame_ebp + 8U);
            result_pointer = MEM32(frame_ebp + 0x0CU);
            exception_mask = MEM32(frame_ebp + 0x10U);

            /* PUSH EBP; SUB ESP,0x0C; PUSH EBX; PUSH EDI. */
            MEM32(frame_ebp) = caller_ebp;
            MEM32(frame_ebp - 0x10U) = g_ebx;
            MEM32(frame_ebp - 0x14U) = g_edi;
            g_ebp = frame_ebp;
            g_esp = frame_ebp - 0x14U;
            g_ebx = 1U;
            g_edi = operation_flags & UINT32_C(0x1F);

            /*
             * Integer-invalid and divide-by-zero are short-circuit paths:
             * the native routine jumps directly to the shared frame tail.
             */
            if ((operation_flags & 0x08U) != 0U &&
                (exception_mask & 0x01U) != 0U) {
                (void)spinwin_runtime_call1(UINT32_C(0x00417843), 0x01U);
                g_edi &= ~UINT32_C(0x08);
            } else if ((operation_flags & 0x04U) != 0U &&
                       (exception_mask & 0x04U) != 0U) {
                (void)spinwin_runtime_call1(UINT32_C(0x00417843), 0x04U);
                g_edi &= ~UINT32_C(0x04);
            } else if ((operation_flags & 0x01U) != 0U &&
                       (exception_mask & 0x08U) != 0U) {
                /* Overflow result depends on the x87 rounding-control bits. */
                (void)spinwin_runtime_call1(UINT32_C(0x00417843), 0x08U);
                g_ecx = exception_mask & UINT32_C(0x0C00);

                if (stack_range(result_pointer, 8U)) {
                    double input;
                    double replacement;
                    memcpy(&input, hle_ptr(result_pointer), sizeof input);
                    const int positive = input > 0.0;

                    switch (exception_mask & UINT32_C(0x0C00)) {
                    case UINT32_C(0x0C00):
                        replacement = positive ? DBL_MAX : -DBL_MAX;
                        break;
                    case UINT32_C(0x0800):
                        replacement = positive ? INFINITY : -DBL_MAX;
                        break;
                    case UINT32_C(0x0400):
                        replacement = positive ? DBL_MAX : -INFINITY;
                        break;
                    default:
                        replacement = positive ? INFINITY : -INFINITY;
                        break;
                    }
                    memcpy(hle_ptr(result_pointer), &replacement,
                           sizeof replacement);
                }
                g_ecx = result_pointer;
                g_edi &= ~UINT32_C(0x01);
            } else if ((operation_flags & 0x02U) != 0U &&
                       (exception_mask & 0x10U) != 0U) {
                const uint32_t saved_esi = g_esi;
                uint32_t inexact_or_tiny =
                    (operation_flags & 0x10U) != 0U ? 1U : 0U;
                double input = 0.0;
                double normalized = 0.0;

                /* PUSH ESI; the saved word is also the normalizer's frame data. */
                MEM32(frame_ebp - 0x18U) = saved_esi;
                g_esp = frame_ebp - 0x18U;

                if (stack_range(result_pointer, 8U)) {
                    memcpy(&input, hle_ptr(result_pointer), sizeof input);
                    memcpy(hle_ptr(frame_ebp - 0x0CU), &input,
                           sizeof input);
                }

                if (input == 0.0) {
                    /* JE path: leave the original signed zero in place. */
                    inexact_or_tiny = 1U;
                } else if (stack_range(result_pointer, 8U)) {
                    uint32_t normalize_args[3];
                    uint64_t input_bits;
                    double saved_st[8];
                    int64_t saved_st_i64[8];
                    const int saved_fp_top = g_fp_top;
                    int32_t scale_exponent;
                    int negative;

                    memcpy(&input_bits, &input, sizeof input_bits);
                    normalize_args[0] = (uint32_t)input_bits;
                    normalize_args[1] = (uint32_t)(input_bits >> 32U);
                    normalize_args[2] = frame_ebp - 4U;
                    memcpy(saved_st, g_st, sizeof saved_st);
                    memcpy(saved_st_i64, g_st_i64, sizeof saved_st_i64);

                    (void)hle_call_guest(UINT32_C(0x00417742), 3,
                                         normalize_args);
                    RECOMP_FLAGS_IN();

                    /* The native FSTP consumes the normalizer's ST(0). */
                    memcpy(&normalized, g_st, sizeof normalized);
                    memcpy(g_st, saved_st, sizeof saved_st);
                    memcpy(g_st_i64, saved_st_i64, sizeof saved_st_i64);
                    g_fp_top = saved_fp_top;

                    {
                        const int32_t exponent =
                            (int32_t)MEM32(frame_ebp - 4U);
                        g_eax = (uint32_t)exponent;
                        scale_exponent = exponent - INT32_C(0x600);
                        g_ecx = (uint32_t)scale_exponent;
                    }

                    if (scale_exponent < -1074) {
                        /* The native FLDZ path writes positive zero. */
                        normalized = 0.0;
                        inexact_or_tiny = 1U;
                    } else {
                        uint64_t bits;
                        uint32_t shifts = 0U;

                        /* FCOM/JAE treats unordered as non-negative. */
                        negative = normalized < 0.0;
                        g_edx = negative ? 1U : 0U;
                        memcpy(&bits, &normalized, sizeof bits);

                        /*
                         * Equivalent to preserving the low significand
                         * nibble and replacing the sign/exponent bytes with
                         * the smallest-normal exponent (biased value one).
                         */
                        bits = (bits & UINT64_C(0x000FFFFFFFFFFFFF)) |
                               (UINT64_C(1) << 52U);

                        if (scale_exponent < -1021)
                            shifts = (uint32_t)(-1021 - scale_exponent);

                        while (shifts != 0U) {
                            if ((bits & UINT64_C(1)) != 0U &&
                                inexact_or_tiny == 0U) {
                                inexact_or_tiny = 1U;
                            }
                            bits >>= 1U;
                            --shifts;
                        }

                        if (negative)
                            bits |= UINT64_C(1) << 63U;
                        memcpy(&normalized, &bits, sizeof normalized);
                    }

                    memcpy(hle_ptr(frame_ebp - 0x0CU), &normalized,
                           sizeof normalized);
                    memcpy(hle_ptr(result_pointer), &normalized,
                           sizeof normalized);
                }

                if (inexact_or_tiny != 0U)
                    (void)spinwin_runtime_call1(UINT32_C(0x00417843), 0x10U);

                /* POP ESI; restore the parent's pre-branch register value. */
                g_esi = MEM32(frame_ebp - 0x18U);
                g_esp = frame_ebp - 0x14U;
                g_edi &= ~UINT32_C(0x02);
            }

            /* sub_0041758B's final precision-status branch. */
            if ((operation_flags & 0x10U) != 0U &&
                (exception_mask & 0x20U) != 0U) {
                (void)spinwin_runtime_call1(UINT32_C(0x00417843), 0x20U);
                g_edi &= ~UINT32_C(0x10);
            }

            remaining_flags = g_edi;
            result = remaining_flags == 0U ? 1U : 0U;
            _flag_a = remaining_flags;
            _flag_b = remaining_flags;
            _cf = 0U;
            _flag_k = FK_TEST;

            /* Shared tail: return with EBX/EDI and the caller frame restored. */
            g_edi = MEM32(frame_ebp - 0x14U);
            g_ebx = MEM32(frame_ebp - 0x10U);
            g_ebp = caller_ebp;
            g_esp = frame_ebp + 8U;
            g_eax = result;
        }
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041758B: shared-frame epilogue for the CRT x87 translator. */
void sub_0041758B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041758B));
    mach_enter();

    if (frame_ebp >= 0x14U &&
        entry_esp == frame_ebp - 0x14U &&
        stack_range(frame_ebp - 0x14U, 0x14U) &&
        stack_range(frame_ebp, 0x18U)) {
        const uint32_t caller_ebp = MEM32(frame_ebp);
        const uint32_t saved_edi = MEM32(frame_ebp - 0x14U);
        const uint32_t saved_ebx = MEM32(frame_ebp - 0x10U);
        const uint8_t operation_flags = MEM8(frame_ebp + 8U);
        const uint8_t exception_mask = MEM8(frame_ebp + 0x10U);

        if ((operation_flags & 0x10U) != 0U &&
            (exception_mask & 0x20U) != 0U) {
            (void)spinwin_runtime_call1(UINT32_C(0x00417843), 0x20U);
            g_edi &= ~UINT32_C(0x10);
        }

        g_eax = g_edi == 0U ? 1U : 0U;
        _flag_a = g_edi;
        _flag_b = g_edi;
        _cf = 0U;
        _flag_k = FK_TEST;

        g_edi = saved_edi;
        g_ebx = saved_ebx;
        g_ebp = caller_ebp;
        g_esp = frame_ebp + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004175AD: CRT matherr bridge.  The callback table selects whether the
 * CRT builds a local matherr record; the internal dispatcher at 0x0041AB8B
 * currently returns zero, after which the category-to-errno helper runs.
 */
void sub_004175AD(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t frame_ebp = 0U;
    uint32_t caller_ebp = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004175AD));
    mach_enter();

    if (entry_esp >= 0x24U) {
        frame_ebp = entry_esp - 4U;
        if (stack_range(frame_ebp - 0x20U, 0x20U) &&
            stack_range(frame_ebp, 0x2CU)) {
            const uint32_t category = MEM32(frame_ebp + 8U);
            const uint32_t lookup_key = MEM32(frame_ebp + 0x0CU);
            const uint32_t control_mask = MEM32(frame_ebp + 0x28U);
            uint32_t handler;

            caller_ebp = MEM32(frame_ebp);
            g_ebp = frame_ebp;
            /* Match the original SUB ESP,0x20 local frame before nested calls. */
            g_esp = frame_ebp - 0x20U;
            handler = spinwin_runtime_call1(UINT32_C(0x0041765B), lookup_key);

            (void)spinwin_runtime_call2(UINT32_C(0x00417820),
                                        UINT32_C(0xFFFF), control_mask);

            if (handler != 0U) {
                const uint32_t record = frame_ebp - 0x20U;
                const uint32_t saved_esi = g_esi;

                MEM32(record) = category;
                /* CRT matherr record has a four-byte pad after its category. */
                MEM32(record + 8U) = MEM32(frame_ebp + 0x10U);
                MEM32(record + 0x0CU) = MEM32(frame_ebp + 0x14U);
                MEM32(record + 0x10U) = MEM32(frame_ebp + 0x18U);
                MEM32(record + 0x14U) = MEM32(frame_ebp + 0x1CU);
                MEM32(record + 0x18U) = MEM32(frame_ebp + 0x20U);
                MEM32(record + 0x1CU) = MEM32(frame_ebp + 0x24U);

                result = spinwin_runtime_call1(UINT32_C(0x0041AB8B),
                                               record);
                if (result == 0U)
                    result = spinwin_runtime_call1(
                        UINT32_C(0x00417635), category);

                {
                    double value;
                    memcpy(&value, hle_ptr(record + 0x18U), sizeof value);
                    push_x87_result(value);
                }
                g_esi = saved_esi;
            } else {
                result = spinwin_runtime_call1(UINT32_C(0x00417635),
                                               category);
                {
                    double value;
                    memcpy(&value, hle_ptr(frame_ebp + 0x20U),
                           sizeof value);
                    push_x87_result(value);
                }
            }

            g_ebp = caller_ebp;
            g_esp = entry_esp + 4U;
        }
    }

    g_eax = result;
    mach_leave();
    _flag_a = result;
    _flag_b = result;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00417742: normalize a double into a frexp-style significand and
 * exponent.  For finite values frexp performs the same exact power-of-two
 * scaling as the original x87 normalization loop.  The original all-ones
 * exponent path preserves infinity/NaN payloads and reports 0x7FF-0x3FE.
 */
void sub_00417742(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t frame_ebp = 0U;
    uint32_t caller_ebp = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00417742));
    mach_enter();

    if (entry_esp >= 4U) {
        frame_ebp = entry_esp - 4U;
        if (stack_range(frame_ebp - 0x0CU, 0x20U)) {
            const uint32_t exponent_output = MEM32(frame_ebp + 0x10U);
            caller_ebp = MEM32(frame_ebp);
            if (stack_range(exponent_output, 4U)) {
                double input;
                double fraction;
                uint64_t bits;
                int exponent = 0;

                memcpy(&input, hle_ptr(frame_ebp + 8U), sizeof input);
                memcpy(&bits, &input, sizeof bits);

                if (input == 0.0) {
                    fraction = 0.0;
                } else if (isfinite(input)) {
                    fraction = frexp(input, &exponent);
                } else {
                    const uint32_t encoded_exponent =
                        (uint32_t)((bits >> 52U) & UINT64_C(0x7FF));
                    if (encoded_exponent != 0U) {
                        const uint64_t normalized_bits =
                            (bits & UINT64_C(0x800FFFFFFFFFFFFF)) |
                            (UINT64_C(0x3FE) << 52U);
                        memcpy(&fraction, &normalized_bits,
                               sizeof fraction);
                        exponent = (int)encoded_exponent - 0x3FE;
                    } else {
                        fraction = frexp(input, &exponent);
                    }
                }

                MEM32(frame_ebp - 0x0CU) = g_esi;
                memcpy(hle_ptr(frame_ebp - 8U), &fraction,
                       sizeof fraction);
                g_esi = (uint32_t)exponent;
                g_ebp = frame_ebp;
                g_esp = frame_ebp - 0x0CU;
                sub_004177F8();
            } else {
                g_ebp = caller_ebp;
            }
        }
    }

    mach_leave();
    _flag_a = g_eax;
    _flag_b = g_eax;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/* sub_00417B70: CRT overlap-safe memory move, returning the destination. */
void sub_00417B70(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t destination = 0U, source = 0U, length = 0U;

    RECOMP_ENTER(UINT32_C(0x00417B70));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        destination = MEM32(entry_esp + 4U);
        source = MEM32(entry_esp + 8U);
        length = MEM32(entry_esp + 12U);

        if (length == 0U ||
            (stack_range(destination, length) &&
             stack_range(source, length))) {
            if (length != 0U) {
                memmove(hle_ptr(destination), hle_ptr(source), (size_t)length);
            }
            g_eax = destination;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00417EA5: buffered CRT descriptor writer.
 *
 * Binary descriptors pass the caller's buffer directly to WriteFile. Text
 * descriptors translate LF to CR/LF in a 0x400-byte scratch buffer, flushing
 * each completed chunk through the descriptor's WriteFile callback. A short
 * write or a callback error follows the CRT's partial-count/errno rules.
 */
void sub_00417EA5(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t frame_ebp = entry_esp - 4U;
    const uint32_t scratch = frame_ebp - 0x414U;
    const uint32_t bytes_written_address = frame_ebp - 0x0CU;
    uint32_t result = UINT32_MAX;
    uint32_t descriptor_flags = 0U;
    uint32_t total_written = 0U;
    uint32_t inserted_cr_count = 0U;
    uint32_t error_code = 0U;
    int result_is_success = 0;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00417EA5));
    mach_enter();

    if (entry_esp >= 0x424U &&
        stack_range(entry_esp - 0x424U, 0x434U) &&
        stack_range(scratch, 0x401U) &&
        stack_range(bytes_written_address, 4U)) {
        const uint32_t descriptor = MEM32(entry_esp + 4U);
        const uint32_t source = MEM32(entry_esp + 8U);
        const uint32_t requested = MEM32(entry_esp + 0x0CU);
        const uint32_t descriptor_count =
            MEM32(UINT32_C(0x00919D60));
        const uint32_t record =
            descriptor < descriptor_count
                ? spinwin_allocator_page_record(descriptor) : 0U;

        MEM32(frame_ebp) = caller_ebp;
        MEM32(frame_ebp - 0x418U) = saved_ebx;
        MEM32(frame_ebp - 0x41CU) = saved_esi;
        MEM32(frame_ebp - 0x420U) = saved_edi;
        g_ebp = frame_ebp;
        g_esp = entry_esp - 0x424U;
        g_ecx = descriptor;
        g_esi = descriptor;
        g_ebx = UINT32_C(0x00919C60) + (descriptor >> 5U) * 4U;
        g_edi = 0U;

        if (record == 0U || (MEM8(record + 4U) & 1U) == 0U) {
            MEM32(UINT32_C(0x00918804)) = 0U;
            MEM32(UINT32_C(0x00918800)) = 9U;
        } else if (requested == 0U) {
            result = 0U;
            result_is_success = 1;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else if (!stack_range(source, requested)) {
            MEM32(UINT32_C(0x00918804)) = 0U;
            MEM32(UINT32_C(0x00918800)) = 9U;
        } else {
            const uint32_t handle = MEM32(record);
            descriptor_flags = MEM8(record + 4U);
            MEM32(frame_ebp - 8U) = 0U;
            MEM32(frame_ebp - 0x10U) = 0U;

            if ((descriptor_flags & UINT32_C(0x20)) != 0U) {
                const uint32_t flush_args[3] = {
                    descriptor, 0U, 2U
                };
                (void)hle_call_guest(
                    UINT32_C(0x00418052), 3, flush_args);
                RECOMP_FLAGS_IN();
                descriptor_flags = MEM8(record + 4U);
            }

            if ((descriptor_flags & UINT32_C(0x80)) != 0U) {
                uint32_t source_cursor = source;
                MEM32(frame_ebp - 4U) = source_cursor;
                MEM32(entry_esp + 4U) = 0U;

                while (source_cursor - source < requested) {
                    uint32_t chunk_length = 0U;

                    while (source_cursor - source < requested &&
                           chunk_length < 0x400U) {
                        const uint8_t character = MEM8(source_cursor);
                        ++source_cursor;
                        MEM32(frame_ebp - 4U) = source_cursor;

                        if (character == UINT8_C(0x0A)) {
                            MEM8(scratch + chunk_length) = UINT8_C(0x0D);
                            ++chunk_length;
                            ++inserted_cr_count;
                            MEM32(frame_ebp - 0x10U) =
                                inserted_cr_count;
                        }
                        MEM8(scratch + chunk_length) = character;
                        ++chunk_length;
                    }

                    if (chunk_length == 0U)
                        break;

                    MEM32(bytes_written_address) = 0U;
                    const uint32_t write_args[5] = {
                        handle, scratch, chunk_length,
                        bytes_written_address, 0U
                    };
                    const uint32_t write_target =
                        MEM32(UINT32_C(0x0041D098));
                    const uint32_t write_ok =
                        write_target != 0U
                            ? hle_call_guest(write_target, 5, write_args)
                            : 0U;
                    RECOMP_FLAGS_IN();

                    if (write_ok == 0U) {
                        const uint32_t error_target =
                            MEM32(UINT32_C(0x0041D0A8));
                        error_code = error_target != 0U
                            ? hle_call_guest(error_target, 0, NULL) : 0U;
                        RECOMP_FLAGS_IN();
                        MEM32(entry_esp + 4U) = error_code;
                        g_ecx = error_code;
                        break;
                    }

                    const uint32_t bytes_written =
                        MEM32(bytes_written_address);
                    total_written += bytes_written;
                    MEM32(frame_ebp - 8U) = total_written;

                    /* The original uses a signed JL for a short write. */
                    if ((int32_t)bytes_written < (int32_t)chunk_length)
                        break;
                }
            } else {
                MEM32(bytes_written_address) = 0U;
                const uint32_t write_args[5] = {
                    handle, source, requested, bytes_written_address, 0U
                };
                const uint32_t write_target =
                    MEM32(UINT32_C(0x0041D098));
                const uint32_t write_ok =
                    write_target != 0U
                        ? hle_call_guest(write_target, 5, write_args) : 0U;
                RECOMP_FLAGS_IN();

                if (write_ok != 0U) {
                    total_written = MEM32(bytes_written_address);
                    MEM32(frame_ebp - 8U) = total_written;
                    MEM32(entry_esp + 4U) = 0U;
                } else {
                    const uint32_t error_target =
                        MEM32(UINT32_C(0x0041D0A8));
                    error_code = error_target != 0U
                        ? hle_call_guest(error_target, 0, NULL) : 0U;
                    RECOMP_FLAGS_IN();
                    MEM32(entry_esp + 4U) = error_code;
                    g_ecx = error_code;
                }
            }

            if (total_written != 0U) {
                result = total_written - inserted_cr_count;
                result_is_success = 1;
                _flag_a = total_written;
                _flag_b = inserted_cr_count;
                _cf = (uint32_t)(total_written < inserted_cr_count);
                _flag_k = FK_CMP;
            } else if (error_code == 0U) {
                if ((descriptor_flags & UINT32_C(0x40)) != 0U &&
                    MEM8(source) == UINT8_C(0x1A)) {
                    result = 0U;
                    result_is_success = 1;
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                } else {
                    MEM32(UINT32_C(0x00918800)) = UINT32_C(0x1C);
                    MEM32(UINT32_C(0x00918804)) = 0U;
                }
            } else if (error_code == 5U) {
                MEM32(UINT32_C(0x00918800)) = 9U;
                MEM32(UINT32_C(0x00918804)) = 5U;
            } else {
                (void)hle_call_guest(
                    UINT32_C(0x0041A4D5), 1, &error_code);
                RECOMP_FLAGS_IN();
                g_ecx = error_code;
            }
        }
    }

    if (!result_is_success) {
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = caller_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_004182D9: find the 1 MiB guest region containing an address. */
void sub_004182D9(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t count_va = UINT32_C(0x00919D74);
    const uint32_t table_va = UINT32_C(0x00919D78);
    const uint32_t record_size = UINT32_C(20);
    const uint32_t region_size = UINT32_C(0x00100000);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U, end = 0U;

    RECOMP_ENTER(UINT32_C(0x004182D9));
    mach_enter();

    if (stack_range(entry_esp, 8U) &&
        stack_range(count_va, 8U)) {
        const uint32_t address = MEM32(entry_esp + 4U);
        const uint32_t count = MEM32(count_va);
        const uint32_t base = MEM32(table_va);
        const uint64_t bytes = (uint64_t)count * record_size;

        if (bytes <= UINT32_MAX && bytes != 0U &&
            stack_range(base, (uint32_t)bytes)) {
            end = base + (uint32_t)bytes;
            for (uint32_t i = 0U; i < count; ++i) {
                const uint32_t record = base + i * record_size;
                const uint32_t origin = MEM32(record + 0x0CU);
                const uint32_t delta = address - origin;

                g_edx = delta;
                _flag_a = delta;
                _flag_b = region_size;
                _cf = (uint32_t)(delta < region_size);
                _flag_k = FK_CMP;
                if (delta < region_size) {
                    result = record;
                    break;
                }
            }
        } else if (count == 0U) {
            end = MEM32(table_va);
        }
        g_ecx = end;
    }

    if (result == 0U) {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/* sub_00418DD2: return true through the shared CRT frame epilogue. */
void sub_00418DD2(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00418DD2));
    mach_enter();

    g_eax = 1U;
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_00418DD5: shared CRT frame epilogue; preserve the incoming EAX. */
void sub_00418DD5(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00418DD5));
    mach_enter();

    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_00418DE0: fill a guest byte range and return its original address. */
void sub_00418DE0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t destination = 0U, value = 0U, length = 0U;

    RECOMP_ENTER(UINT32_C(0x00418DE0));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        destination = MEM32(entry_esp + 4U);
        value = MEM32(entry_esp + 8U);
        length = MEM32(entry_esp + 12U);
        if (length == 0U || stack_range(destination, length)) {
            if (length != 0U) {
                memset(hle_ptr(destination), (int)(value & 0xFFU),
                       (size_t)length);
            }
            g_eax = destination;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}




/* sub_00418E38: initialize one of the two CRT standard-stream buffers. */
void sub_00418E38(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00418E38));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t stream = MEM32(entry_esp + 4U);

        if (stack_range(stream, 0x1CU)) {
            const uint32_t page_index = MEM32(stream + 0x10U);
            const uint32_t page_flags =
                hle_call_guest(UINT32_C(0x0041A29E), 1, &page_index);
            RECOMP_FLAGS_IN();
            /* The original POP ECX restores the address of the page index. */
            g_ecx = stream + 0x10U;

            if (page_flags == 0U) {
                uint32_t stream_index = UINT32_MAX;

                if (stream == SPINWIN_STANDARD_STREAM_0) {
                    stream_index = 0U;
                } else if (stream == SPINWIN_STANDARD_STREAM_1) {
                    stream_index = 1U;
                }

                if (stream_index != UINT32_MAX &&
                    stack_range(SPINWIN_STREAM_INIT_COUNT, 4U)) {
                    const uint32_t previous_count =
                        MEM32(SPINWIN_STREAM_INIT_COUNT);
                    MEM32(SPINWIN_STREAM_INIT_COUNT) = previous_count + 1U;
                    _flag_a = previous_count;
                    _flag_b = 1U;
                    _cf = 0U;
                    _flag_k = FK_INC;

                    if ((MEM16(stream + 0x0CU) & 0x010CU) == 0U) {
                        const uint32_t buffer_slot =
                            SPINWIN_STREAM_BUFFER_POINTERS +
                            stream_index * 4U;

                        if (stack_range(buffer_slot, 4U)) {
                            uint32_t buffer = MEM32(buffer_slot);
                            uint32_t buffer_size = 0x1000U;

                            if (buffer == 0U) {
                                const uint32_t requested_size = 0x1000U;
                                buffer = hle_call_guest(
                                    UINT32_C(0x00414FF2), 1, &requested_size);
                                RECOMP_FLAGS_IN();
                                /* The original POP ECX consumes the size. */
                                g_ecx = requested_size;
                                MEM32(buffer_slot) = buffer;

                                if (buffer == 0U) {
                                    buffer = stream + 0x14U;
                                    buffer_size = 2U;
                                }
                            }

                            MEM32(stream) = buffer;
                            MEM32(stream + 4U) = buffer_size;
                            MEM32(stream + 8U) = buffer;
                            MEM32(stream + 0x18U) = buffer_size;

                            const uint16_t stream_flags =
                                (uint16_t)(MEM16(stream + 0x0CU) | 0x1102U);
                            MEM16(stream + 0x0CU) = stream_flags;
                            _flag_a = (uint32_t)stream_flags << 16U;
                            _flag_b = _flag_a;
                            _cf = 0U;
                            _flag_k = FK_NARROW(FK_TEST, 16);
                            result = 1U;
                        }
                    } else {
                        _flag_a = 0U;
                        _flag_b = 0U;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    }
                } else {
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                }
            } else {
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        } else {
            _flag_a = 0U;
            _flag_b = 0U;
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



/* sub_00418EC5: close a stream and optionally clear its FILE object. */
void sub_00418EC5(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t mode = 0U;
    uint32_t stream = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00418EC5));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        mode = MEM32(entry_esp + 4U);
        stream = MEM32(entry_esp + 8U);

        _flag_a = mode;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;

        if (stack_range(stream, 0x1CU)) {
            const uint8_t stream_flags = MEM8(stream + 0x0DU);
            const uint32_t close_requested =
                (uint32_t)(stream_flags & 0x10U);

            if (mode == 0U) {
                g_eax = stream;
            } else {
                g_esi = stream;
            }

            _flag_a = close_requested << 24U;
            _flag_b = UINT32_C(0x10) << 24U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);

            if (close_requested != 0U) {
                const uint32_t close_args[1] = {stream};
                g_eax = hle_call_guest(
                    SPINWIN_STREAM_CLOSE_HELPER, 1, close_args);
                RECOMP_FLAGS_IN();

                /* The lifted caller pops the explicit helper argument. */
                g_ecx = stream;

                if (mode != 0U) {
                    MEM8(stream + 0x0DU) =
                        (uint8_t)(stream_flags & 0xEEU);
                    MEM32(stream + 0x18U) = 0U;
                    MEM32(stream) = 0U;
                    MEM32(stream + 8U) = 0U;

                    /* The last original AND is AND [stream + 8], 0. */
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                }
            }
        } else if (mode == 0U) {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_00419040: POP EBX; POP EBP; RET shared parent-frame tail. */
void sub_00419040(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419040));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        g_ebx = MEM32(entry_esp);
        g_ebp = MEM32(entry_esp + 4U);
        g_esp = entry_esp + 12U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041950D: return zero, then run the shared CRT cleanup tail. */
void sub_0041950D(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041950D));
    mach_enter();

    g_eax = 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    spinwin_crt_restore_cleanup_frame(entry_esp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041950F: common CRT cleanup tail; preserve the incoming EAX and flags. */
void sub_0041950F(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041950F));
    mach_enter();

    spinwin_crt_restore_cleanup_frame(entry_esp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}



/* sub_00419BD6: test whether a 32-bit cell mask and its following cells are free. */
void sub_00419BD6(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U, mask = 0U, shift = 0U;
    int32_t coordinate = 0, index = 0;

    RECOMP_ENTER(UINT32_C(0x00419BD6));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t table = MEM32(entry_esp + 4U);
        coordinate = (int32_t)MEM32(entry_esp + 8U);
        index = coordinate / 32;
        shift = (uint32_t)(31 - coordinate % 32) & 31U;
        mask = ~((UINT32_MAX) << shift);
        g_ecx = shift;
        g_edx = mask;

        if (index >= 0 &&
            (uint64_t)table + (uint64_t)(uint32_t)index * 4U <= UINT32_MAX &&
            stack_range(table + (uint32_t)index * 4U, 4U)) {
            const uint32_t first = MEM32(table + (uint32_t)index * 4U);
            _flag_a = first;
            _flag_b = mask;
            _cf = 0U;
            _flag_k = FK_TEST;

            if ((first & mask) == 0U) {
                int32_t next = index + 1;
                while (next < 3) {
                    const uint64_t address = (uint64_t)table +
                                             (uint64_t)(uint32_t)next * 4U;
                    if (address > UINT32_MAX ||
                        !stack_range((uint32_t)address, 4U)) {
                        break;
                    }
                    {
                        const uint32_t word = MEM32((uint32_t)address);
                        if (word != 0U) {
                            break;
                        }
                    }
                    ++next;
                }
                if (next >= 3) {
                    result = 1U;
                    _flag_a = (uint32_t)next;
                    _flag_b = 3U;
                    _cf = (uint32_t)((uint32_t)next < 3U);
                    _flag_k = FK_CMP;
                }
            }
        }
    }

    if (result == 0U && stack_range(entry_esp, 12U)) {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00419C1F: add the coordinate's MSB-first bit to a DWORD bitmap.
 * A wrapped addition carries toward the preceding word; each carry adds one
 * to that word, matching the native three-argument sub_0041B4D6 calls.
 */
void sub_00419C1F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t table = 0U, eax = 0U, esi = 0U, edi = 0U;
    int32_t coordinate = 0, word_index = 0, remainder = 0;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x00419C1F));
    mach_enter();

    if (stack_range(entry_esp, 12U) && entry_esp >= 24U &&
        stack_range(entry_esp - 24U, 24U)) {
        table = MEM32(entry_esp + 4U);
        coordinate = (int32_t)MEM32(entry_esp + 8U);
        word_index = coordinate / 32;
        remainder = coordinate % 32;

        MEM32(entry_esp - 4U) = saved_ebx;
        MEM32(entry_esp - 8U) = saved_esi;
        MEM32(entry_esp - 12U) = saved_edi;
        g_esp = entry_esp - 12U;

        g_ebx = table;
        esi = (uint32_t)word_index;
        g_esi = esi;
        edi = table + (esi << 2U);
        g_edi = edi;

        if (stack_range(edi, 4U)) {
            const uint32_t shift_count = 31U - (uint32_t)remainder;
            const uint32_t shift = shift_count & 31U;
            const uint32_t mask = UINT32_C(1) << shift;
            g_ecx = shift_count;
            eax = mask;
            g_eax = eax;

            MEM32(entry_esp - 16U) = edi;
            MEM32(entry_esp - 20U) = mask;
            MEM32(entry_esp - 24U) = MEM32(edi);
            g_esp = entry_esp - 24U;
            {
                const uint32_t args[3] = {
                    MEM32(entry_esp - 24U),
                    MEM32(entry_esp - 20U),
                    edi
                };
                g_eax = hle_call_guest(
                    UINT32_C(0x0041B4D6), 3, args);
                RECOMP_FLAGS_IN();
            }

            _flag_a = g_esp;
            _flag_b = 0x0CU;
            _cf = (uint32_t)((uint32_t)(_flag_a + 0x0CU) < _flag_a);
            g_esp += 0x0CU;
            _flag_k = FK_ADD;

            _flag_a = esi;
            _flag_b = 1U;
            esi -= 1U;
            g_esi = esi;
            _flag_k = FK_DEC;

            if ((int32_t)esi >= 0) {
                edi = table + (esi << 2U);
                g_edi = edi;

                for (;;) {
                    _flag_a = g_eax;
                    _flag_b = g_eax;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    if (g_eax == 0U || !stack_range(edi, 4U))
                        break;

                    MEM32(entry_esp - 16U) = edi;
                    MEM32(entry_esp - 20U) = 1U;
                    MEM32(entry_esp - 24U) = MEM32(edi);
                    g_esp = entry_esp - 24U;
                    {
                        const uint32_t args[3] = {
                            MEM32(entry_esp - 24U),
                            1U,
                            edi
                        };
                        g_eax = hle_call_guest(
                            UINT32_C(0x0041B4D6), 3, args);
                        RECOMP_FLAGS_IN();
                    }

                    _flag_a = g_esp;
                    _flag_b = 0x0CU;
                    _cf = (uint32_t)((uint32_t)(_flag_a + 0x0CU) <
                                     _flag_a);
                    g_esp += 0x0CU;
                    _flag_k = FK_ADD;

                    _flag_a = esi;
                    _flag_b = 1U;
                    esi -= 1U;
                    g_esi = esi;
                    _flag_k = FK_DEC;

                    _flag_a = edi;
                    _flag_b = 4U;
                    _cf = (uint32_t)(edi < 4U);
                    edi -= 4U;
                    g_edi = edi;
                    _flag_k = FK_CMP;

                    _flag_a = esi;
                    _flag_b = esi;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    if ((int32_t)esi < 0)
                        break;
                }
            }
            valid = 1;
        }
    }

    if (!valid) {
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00419C75: clear a bitmap suffix beginning at a signed coordinate.
 * If the coordinate bit is clear, first probe the following span and mark
 * the preceding coordinate when that span is not free. Then clear the
 * selected word's high-order suffix and every following word in the
 * three-DWORD bitmap window.
 */
void sub_00419C75(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ecx = g_ecx;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t table = 0U, word_address = 0U, mask = 0U;
    uint32_t local_result = 0U, word_index = 0U, shift_count = 0U;
    uint32_t span_index = 0U, clear_count = 0U;
    int32_t coordinate = 0, quotient = 0, remainder = 0;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x00419C75));
    mach_enter();

    if (stack_range(entry_esp, 12U) && entry_esp >= 24U &&
        stack_range(entry_esp - 24U, 24U)) {
        const uint32_t frame_ebp = entry_esp - 4U;
        table = MEM32(entry_esp + 4U);
        coordinate = (int32_t)MEM32(entry_esp + 8U);
        quotient = coordinate / 32;
        remainder = coordinate % 32;
        word_index = (uint32_t)quotient;
        shift_count = (uint32_t)(31 - remainder);
        word_address = table + word_index * 4U;
        mask = UINT32_C(1) << (shift_count & 31U);

        /* push EBP; push ECX twice; push EBX, ESI, and EDI */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 4U) = saved_ecx;
        MEM32(frame_ebp - 8U) = saved_ecx;
        MEM32(entry_esp - 16U) = saved_ebx;
        MEM32(entry_esp - 20U) = saved_esi;
        MEM32(entry_esp - 24U) = saved_edi;
        g_ebp = frame_ebp;
        g_esp = entry_esp - 24U;

        /* EDI starts one coordinate before EBX; ESI is the bit shift count. */
        g_ebx = (uint32_t)coordinate;
        g_edi = (uint32_t)coordinate - 1U;
        g_esi = shift_count;
        g_ecx = shift_count;
        g_eax = word_address;
        g_edx = mask;

        /* The original routine overwrites its second argument with this pointer. */
        MEM32(entry_esp + 8U) = word_address;
        MEM32(frame_ebp - 4U) = 0U;
        MEM32(frame_ebp - 8U) = word_index;

        if (stack_range(word_address, 4U)) {
            valid = 1;
            _flag_a = MEM32(word_address);
            _flag_b = mask;
            _cf = 0U;
            _flag_k = FK_TEST;

            if ((MEM32(word_address) & mask) == 0U) {
                /* INC EBX, then call sub_00419BD6(table, coordinate + 1). */
                const uint32_t probe_coordinate =
                    (uint32_t)coordinate + 1U;
                _flag_a = g_ebx;
                _flag_b = 1U;
                g_ebx = probe_coordinate;
                _flag_k = FK_INC;

                g_esp -= 4U;
                MEM32(g_esp) = probe_coordinate;
                g_esp -= 4U;
                MEM32(g_esp) = table;
                {
                    const uint32_t args[2] = {table, probe_coordinate};
                    g_eax = hle_call_guest(
                        UINT32_C(0x00419BD6), 2, args);
                    RECOMP_FLAGS_IN();
                }

                /* POP ECX twice removes the cdecl arguments in push order. */
                g_ecx = MEM32(g_esp);
                g_esp += 4U;
                g_ecx = MEM32(g_esp);
                g_esp += 4U;

                if (g_eax == 0U) {
                    const uint32_t previous_coordinate = g_edi;
                    g_esp -= 4U;
                    MEM32(g_esp) = previous_coordinate;
                    g_esp -= 4U;
                    MEM32(g_esp) = table;
                    {
                        const uint32_t args[2] = {
                            table, previous_coordinate
                        };
                        g_eax = hle_call_guest(
                            UINT32_C(0x00419C1F), 2, args);
                        RECOMP_FLAGS_IN();
                    }

                    g_ecx = MEM32(g_esp);
                    g_esp += 4U;
                    g_ecx = MEM32(g_esp);
                    g_esp += 4U;
                    local_result = g_eax;
                    MEM32(frame_ebp - 4U) = local_result;
                }
            }

            /* CD6: recover the bitmap word address from the overwritten arg. */
            g_eax = MEM32(frame_ebp + 12U);

            /* OR EDX, -1; SHL EDX, CL makes a mask for the selected suffix. */
            _flag_a = UINT32_MAX;
            _flag_b = UINT32_MAX;
            g_edx = UINT32_MAX << (shift_count & 31U);
            g_ecx = shift_count;
            _cf = 0U;
            _flag_k = FK_TEST;

            /* PUSH 3 / POP ECX; AND the selected word with the suffix mask. */
            g_ecx = 3U;
            {
                const uint32_t previous = MEM32(g_eax);
                MEM32(g_eax) = previous & g_edx;
                _flag_a = previous;
                _flag_b = g_edx;
                _cf = 0U;
                _flag_k = FK_TEST;
            }

            /* Clear all complete words after this one, up to the 3-word limit. */
            word_index = MEM32(frame_ebp - 8U);
            _flag_a = word_index;
            _flag_b = 1U;
            span_index = word_index + 1U;
            _flag_k = FK_INC;

            _flag_a = span_index;
            _flag_b = 3U;
            _cf = (uint32_t)(span_index < 3U);
            _flag_k = FK_CMP;

            if ((int32_t)span_index < 3) {
                const uint64_t byte_count =
                    (uint64_t)(3U - span_index) * 4U;
                const uint32_t clear_start = table + span_index * 4U;

                /* MOV EDX, table; SUB ECX, EAX; LEA EDI, [table + EAX*4]. */
                g_edx = table;
                clear_count = 3U - span_index;
                g_ecx = clear_count;
                g_edi = clear_start;

                if (byte_count <= UINT32_MAX &&
                    stack_range(clear_start, (uint32_t)byte_count)) {
                    for (uint32_t i = 0U; i < clear_count; ++i)
                        MEM32(clear_start + i * 4U) = 0U;

                    /* XOR EAX,EAX before REP STOSD; REP leaves ECX at zero. */
                    g_eax = 0U;
                    g_ecx = 0U;
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    g_edi = clear_start + (uint32_t)byte_count;
                } else {
                    valid = 0;
                }
            } else {
                g_ecx = 3U;
            }
            if ((int32_t)span_index >= 3)
                valid = 1;
        }
    }

    if (!valid) {
        /* Invalid guest ranges are rejected without touching unrelated memory. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        g_eax = MEM32(g_ebp - 4U);
    }

    /* POP EDI/ESI/EBX; LEAVE; RET. */
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}





/*
 * sub_004190DE: materialize the process environment as a NULL-terminated
 * pointer array. Windows drive-current-directory entries beginning with '='
 * are skipped; every other entry receives its own copied string.
 */
void sub_004190DE(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t environment = 0U;
    uint32_t scan = 0U;
    uint32_t array = 0U;
    uint32_t array_cursor = 0U;
    uint32_t visible_count = 0U;
    uint32_t array_bytes = 4U;
    uint32_t release_result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004190DE));
    mach_enter();

    g_ebx = 0U;
    if (stack_range(SPINWIN_COMMAND_LINE_INITIALIZED, 4U)) {
        const uint32_t initialized = MEM32(SPINWIN_COMMAND_LINE_INITIALIZED);
        _flag_a = initialized;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;
        if (initialized == 0U) {
            g_eax = hle_call_guest(SPINWIN_COMMAND_LINE_INIT_HELPER, 0, NULL);
            RECOMP_FLAGS_IN();
        }
    }

    if (stack_range(SPINWIN_ENVIRONMENT_BLOCK, 4U))
        environment = MEM32(SPINWIN_ENVIRONMENT_BLOCK);
    scan = environment;
    g_esi = scan;
    g_edi = 0U;

    /* First pass: count entries that are not hidden '=X:' records. */
    for (uint32_t entry_index = 0U; entry_index < UINT32_C(65536);
         ++entry_index) {
        uint32_t first;
        uint32_t length;
        uint32_t args[1];

        if (!stack_range(scan, 1U))
            break;
        first = MEM8(scan);
        _flag_a = first << 24U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_NARROW(FK_CMP, 24);
        if (first == 0U)
            break;

        if (first != (uint32_t)'=') {
            ++visible_count;
            _flag_a = visible_count - 1U;
            _flag_b = 1U;
            _cf = 0U;
            _flag_k = FK_INC;
        }

        args[0] = scan;
        length = hle_call_guest(SPINWIN_ENVIRONMENT_STRING_LENGTH, 1, args);
        RECOMP_FLAGS_IN();
        g_eax = length;
        g_ecx = scan;
        if (length == UINT32_MAX ||
            !stack_range(scan, length + 1U) ||
            (uint64_t)scan + length + 1U > UINT32_MAX) {
            break;
        }
        scan += length + 1U;
        g_esi = scan;
    }

    if (visible_count <= (UINT32_MAX - 4U) / 4U)
        array_bytes = visible_count * 4U + 4U;
    else
        array_bytes = 0U;

    {
        const uint32_t args[1] = {array_bytes};
        array = hle_call_guest(SPINWIN_ENVIRONMENT_ALLOC, 1, args);
        RECOMP_FLAGS_IN();
        g_eax = array;
        g_esi = array;
        g_ecx = array_bytes;
    }
    array_cursor = array;

    if (stack_range(SPINWIN_ENVIRONMENT_POINTERS, 4U))
        MEM32(SPINWIN_ENVIRONMENT_POINTERS) = array;

    _flag_a = array;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_CMP;
    if (!stack_range(array, 4U)) {
        const uint32_t error_code = 9U;
        g_eax = hle_call_guest(SPINWIN_ENVIRONMENT_ERROR, 1, &error_code);
        RECOMP_FLAGS_IN();
        g_ecx = error_code;
    }

    /*
     * Second pass: allocate/copy each visible entry. If the pointer vector
     * could not be allocated, avoid dereferencing a null/invalid vector.
     */
    if (stack_range(array, 4U)) {
        scan = environment;
        g_edi = scan;
        if (stack_range(scan, 1U) && MEM8(scan) != 0U) {
            for (uint32_t entry_index = 0U;
                 entry_index < UINT32_C(65536); ++entry_index) {
                uint32_t length;
                uint32_t entry_bytes;
                uint32_t first;
                uint32_t args[2];

                if (!stack_range(scan, 1U))
                    break;
                first = MEM8(scan);
                if (first == 0U)
                    break;

                args[0] = scan;
                length = hle_call_guest(
                    SPINWIN_ENVIRONMENT_STRING_LENGTH, 1, args);
                RECOMP_FLAGS_IN();
                g_eax = length;
                g_ecx = scan;
                if (length == UINT32_MAX)
                    break;
                entry_bytes = length + 1U;
                if (!stack_range(scan, entry_bytes) ||
                    (uint64_t)scan + entry_bytes > UINT32_MAX)
                    break;

                g_ebp = entry_bytes;
                _flag_a = length;
                _flag_b = 1U;
                _cf = 0U;
                _flag_k = FK_INC;

                if (first != (uint32_t)'=') {
                    uint32_t string_copy;
                    args[0] = entry_bytes;
                    string_copy = hle_call_guest(
                        SPINWIN_ENVIRONMENT_ALLOC, 1, args);
                    RECOMP_FLAGS_IN();
                    g_eax = string_copy;
                    g_ecx = entry_bytes;

                    if (stack_range(array_cursor, 4U))
                        MEM32(array_cursor) = string_copy;

                    _flag_a = string_copy;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_CMP;
                    if (string_copy == 0U) {
                        const uint32_t error_code = 9U;
                        g_eax = hle_call_guest(
                            SPINWIN_ENVIRONMENT_ERROR, 1, &error_code);
                        RECOMP_FLAGS_IN();
                        g_ecx = error_code;
                    }

                    if (stack_range(array_cursor, 4U)) {
                        args[0] = string_copy;
                        args[1] = scan;
                        g_eax = hle_call_guest(
                            SPINWIN_ENVIRONMENT_COPY, 2, args);
                        RECOMP_FLAGS_IN();
                        g_ecx = scan;
                    }

                    if (array_cursor <= UINT32_MAX - 4U) {
                        array_cursor += 4U;
                        g_esi = array_cursor;
                    }
                }

                scan += entry_bytes;
                g_edi = scan;
                _flag_a = scan - entry_bytes;
                _flag_b = entry_bytes;
                _cf = (uint32_t)(scan < (scan - entry_bytes));
                _flag_k = FK_ADD;
            }
        }
        g_ebp = saved_ebp;
    }

    /* Release the original double-NUL-terminated environment block. */
    {
        const uint32_t args[1] = {environment};
        release_result = hle_call_guest(
            SPINWIN_RESOURCE_SWEEP_RELEASE, 1, args);
        RECOMP_FLAGS_IN();
        g_eax = release_result;
        g_ecx = environment;
    }

    if (stack_range(SPINWIN_ENVIRONMENT_BLOCK, 4U))
        MEM32(SPINWIN_ENVIRONMENT_BLOCK) = 0U;
    if (stack_range(array_cursor, 4U))
        MEM32(array_cursor) = 0U;
    if (stack_range(SPINWIN_ENVIRONMENT_READY, 4U))
        MEM32(SPINWIN_ENVIRONMENT_READY) = 1U;

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/* Count and populate command-line arguments using the original CRT rules. */
static void process_tokenizer_emit(uint32_t *destination,
                                   uint32_t byte_count_va,
                                   uint8_t value)
{
    if (destination != NULL && *destination != 0U) {
        if (stack_range(*destination, 1U)) {
            MEM8(*destination) = value;
            if (*destination == UINT32_MAX)
                *destination = 0U;
            else
                ++*destination;
        } else {
            *destination = 0U;
        }
    }
    if (stack_range(byte_count_va, 4U))
        MEM32(byte_count_va) += 1U;
}

static int process_tokenizer_dbcs_lead(uint8_t value)
{
    const uint32_t class_va = SPINWIN_LOCALE_CLASS_FLAGS + value;
    return stack_range(class_va, 1U) &&
           (MEM8(class_va) & UINT8_C(4)) != 0U;
}

/*
 * sub_00419230: split the CRT command line into argv strings. The first
 * executable-name token is copied to argv[0], but its byte count is cleared
 * before the remaining arguments are measured, matching the native routine.
 */
void sub_00419230(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t command_line = 0U;
    uint32_t source = 0U;
    uint32_t argv_cursor = 0U;
    uint32_t text_cursor = 0U;
    uint32_t argc_va = 0U;
    uint32_t bytes_va = 0U;
    uint32_t last_character = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419230));
    mach_enter();

    if (!stack_range(entry_esp, 24U)) {
        g_eax = 0U;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
        g_esp = entry_esp + 4U;
        mach_leave();
        RECOMP_FLAGS_OUT();
        return;
    }

    command_line = MEM32(entry_esp + 4U);
    argv_cursor = MEM32(entry_esp + 8U);
    text_cursor = MEM32(entry_esp + 12U);
    argc_va = MEM32(entry_esp + 16U);
    bytes_va = MEM32(entry_esp + 20U);
    if (!stack_range(argc_va, 4U) || !stack_range(bytes_va, 4U)) {
        g_eax = argc_va;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
        g_ebx = saved_ebx; g_esi = saved_esi;
        g_edi = saved_edi; g_ebp = saved_ebp;
        g_ecx = bytes_va;
        g_esp = entry_esp + 4U;
        mach_leave();
        RECOMP_FLAGS_OUT();
        return;
    }

    MEM32(bytes_va) = 0U;
    MEM32(argc_va) = 1U;

    /* argv[0] always points at the supplied packed-string destination. */
    if (argv_cursor != 0U) {
        if (stack_range(argv_cursor, 4U)) {
            MEM32(argv_cursor) = text_cursor;
            argv_cursor += 4U;
        } else {
            argv_cursor = 0U;
        }
    }

    source = command_line;
    if (stack_range(source, 1U)) {
        uint8_t character = MEM8(source);

        if (character == UINT8_C(0x22)) {
            /* The executable name is quoted: skip its opening quote. */
            if (source != UINT32_MAX)
                ++source;
            for (uint32_t scanned = 0U;
                 scanned < UINT32_C(0x100000) &&
                 stack_range(source, 1U); ++scanned) {
                character = MEM8(source);
                last_character = character;
                if (character == 0U || character == UINT8_C(0x22))
                    break;

                if (process_tokenizer_dbcs_lead(character)) {
                    process_tokenizer_emit(&text_cursor, bytes_va,
                                           character);
                    if (source == UINT32_MAX)
                        break;
                    ++source;
                    if (!stack_range(source, 1U))
                        break;
                    process_tokenizer_emit(&text_cursor, bytes_va,
                                           MEM8(source));
                    if (source == UINT32_MAX)
                        break;
                    ++source;
                } else {
                    process_tokenizer_emit(&text_cursor, bytes_va,
                                           character);
                    if (source == UINT32_MAX)
                        break;
                    ++source;
                }
            }
            if (stack_range(source, 1U) &&
                MEM8(source) == UINT8_C(0x22) &&
                source != UINT32_MAX)
                ++source;
        } else {
            /* The unquoted executable name ends at space, tab, or NUL. */
            for (uint32_t scanned = 0U;
                 scanned < UINT32_C(0x100000) &&
                 stack_range(source, 1U); ++scanned) {
                character = MEM8(source);
                last_character = character;
                if (character == 0U) {
                    process_tokenizer_emit(&text_cursor, bytes_va, 0U);
                    break;
                }
                if (character == (uint8_t)' ' ||
                    character == (uint8_t)'\t') {
                    if (source != UINT32_MAX)
                        ++source;
                    process_tokenizer_emit(&text_cursor, bytes_va, 0U);
                    break;
                }

                process_tokenizer_emit(&text_cursor, bytes_va, character);
                if (source == UINT32_MAX)
                    break;
                ++source;
                if (process_tokenizer_dbcs_lead(character)) {
                    if (!stack_range(source, 1U))
                        break;
                    process_tokenizer_emit(&text_cursor, bytes_va,
                                           MEM8(source));
                    if (source == UINT32_MAX)
                        break;
                    ++source;
                }
            }
        }
    }

    /* The machine code deliberately excludes argv[0] from this byte count. */
    MEM32(bytes_va) = 0U;

    /* Remaining arguments: only spaces and tabs delimit outside quotes. */
    for (uint32_t argument_scan = 0U;
         argument_scan < UINT32_C(0x100000); ++argument_scan) {
        uint8_t character;
        int token_finished = 0;
        int input_finished = 0;
        int input_valid = 1;
        int in_quotes = 0;

        while (stack_range(source, 1U)) {
            character = MEM8(source);
            if (character != (uint8_t)' ' &&
                character != (uint8_t)'\t')
                break;
            if (source == UINT32_MAX) {
                input_valid = 0;
                break;
            }
            ++source;
        }
        if (!input_valid || !stack_range(source, 1U))
            break;
        if (MEM8(source) == 0U)
            break;

        if (argv_cursor != 0U) {
            if (stack_range(argv_cursor, 4U)) {
                MEM32(argv_cursor) = text_cursor;
                if (argv_cursor > UINT32_MAX - 4U)
                    argv_cursor = 0U;
                else
                    argv_cursor += 4U;
            } else {
                argv_cursor = 0U;
            }
        }
        MEM32(argc_va) += 1U;

        for (uint32_t character_scan = 0U;
             character_scan < UINT32_C(0x100000); ++character_scan) {
            uint32_t backslashes = 0U;
            int copy_character = 1;

            while (stack_range(source, 1U) &&
                   MEM8(source) == (uint8_t)'\\') {
                if (backslashes != UINT32_MAX)
                    ++backslashes;
                if (source == UINT32_MAX) {
                    input_valid = 0;
                    break;
                }
                ++source;
            }
            if (!input_valid || !stack_range(source, 1U))
                break;

            character = MEM8(source);
            last_character = character;
            if (character == UINT8_C(0x22)) {
                if ((backslashes & 1U) != 0U) {
                    /* Odd backslash runs leave the quote literal. */
                    backslashes >>= 1U;
                } else {
                    backslashes >>= 1U;
                    if (in_quotes) {
                        const uint32_t next = source == UINT32_MAX
                            ? 0U : source + 1U;
                        if (next != 0U && stack_range(next, 1U) &&
                            MEM8(next) == UINT8_C(0x22)) {
                            /* Inside quotes, a doubled quote emits one. */
                            ++source;
                        } else {
                            copy_character = 0;
                        }
                    } else {
                        copy_character = 0;
                    }
                    in_quotes = !in_quotes;
                }
            }

            while (backslashes != 0U) {
                process_tokenizer_emit(&text_cursor, bytes_va,
                                       (uint8_t)'\\');
                --backslashes;
            }
            if (!stack_range(source, 1U)) {
                input_valid = 0;
                break;
            }

            character = MEM8(source);
            last_character = character;
            if (!in_quotes &&
                (character == (uint8_t)' ' ||
                 character == (uint8_t)'\t')) {
                process_tokenizer_emit(&text_cursor, bytes_va, 0U);
                token_finished = 1;
                break;
            }
            if (character == 0U) {
                process_tokenizer_emit(&text_cursor, bytes_va, 0U);
                token_finished = 1;
                input_finished = 1;
                break;
            }

            if (copy_character) {
                process_tokenizer_emit(&text_cursor, bytes_va, character);
                if (process_tokenizer_dbcs_lead(character)) {
                    if (source == UINT32_MAX) {
                        input_valid = 0;
                        break;
                    }
                    ++source;
                    if (!stack_range(source, 1U)) {
                        input_valid = 0;
                        break;
                    }
                    character = MEM8(source);
                    last_character = character;
                    process_tokenizer_emit(&text_cursor, bytes_va,
                                           character);
                    if (source == UINT32_MAX) {
                        input_valid = 0;
                        break;
                    }
                    ++source;
                } else {
                    if (source == UINT32_MAX) {
                        input_valid = 0;
                        break;
                    }
                    ++source;
                }
            } else {
                if (source == UINT32_MAX) {
                    input_valid = 0;
                    break;
                }
                ++source;
            }
        }

        if (!input_valid || !token_finished)
            break;
        if (input_finished)
            break;
    }

    /* argv ends with a NULL slot; the final INC counts that slot as well. */
    if (argv_cursor != 0U && stack_range(argv_cursor, 4U))
        MEM32(argv_cursor) = 0U;

    {
        const uint32_t old_count = MEM32(argc_va);
        MEM32(argc_va) = old_count + 1U;
        _flag_a = old_count;
        _flag_b = 1U;
        _cf = 0U;
        _flag_k = FK_INC;
    }

    g_eax = argc_va;
    g_ecx = bytes_va;
    g_edx = last_character;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


#define SPINWIN_ENVIRONMENT_MODE UINT32_C(0x00918974)
#define SPINWIN_GET_ENVIRONMENT_STRINGS_W_IAT UINT32_C(0x0041D068)
#define SPINWIN_GET_ENVIRONMENT_STRINGS_A_IAT UINT32_C(0x0041D06C)
#define SPINWIN_FREE_ENVIRONMENT_STRINGS_W_IAT UINT32_C(0x0041D074)
#define SPINWIN_FREE_ENVIRONMENT_STRINGS_A_IAT UINT32_C(0x0041D078)
#define SPINWIN_WIDE_CHAR_TO_MULTI_BYTE_IAT UINT32_C(0x0041D0D0)
#define SPINWIN_ENVIRONMENT_BLOCK_FREE UINT32_C(0x00415203)
#define SPINWIN_ENVIRONMENT_MEMORY_MOVE UINT32_C(0x00417B70)

static int spinwin_environment_wide_length(uint32_t source,
                                           uint32_t *character_count)
{
    if (character_count == NULL || !stack_range(source, 2U))
        return 0;

    /* The empty block takes the original one-WCHAR fast path. */
    if (MEM16(source) == 0U) {
        *character_count = 1U;
        return 1;
    }

    for (uint32_t index = 0U; index < UINT32_C(0x100000); ++index) {
        const uint64_t current = (uint64_t)source + (uint64_t)index * 2U;
        const uint64_t next = current + 2U;
        if (current > UINT32_MAX || next > UINT32_MAX ||
            !stack_range((uint32_t)current, 2U) ||
            !stack_range((uint32_t)next, 2U))
            return 0;

        if (MEM16((uint32_t)current) == 0U &&
            MEM16((uint32_t)next) == 0U) {
            *character_count = index + 2U;
            return 1;
        }
    }

    return 0;
}

static int spinwin_environment_ansi_length(uint32_t source,
                                           uint32_t *byte_count)
{
    if (byte_count == NULL || !stack_range(source, 1U))
        return 0;

    /* The ANSI empty-block branch copies one NUL byte. */
    if (MEM8(source) == 0U) {
        *byte_count = 1U;
        return 1;
    }

    for (uint32_t index = 0U; index < UINT32_C(0x100000); ++index) {
        const uint64_t current = (uint64_t)source + index;
        const uint64_t next = current + 1U;
        if (current > UINT32_MAX || next > UINT32_MAX ||
            !stack_range((uint32_t)current, 1U) ||
            !stack_range((uint32_t)next, 1U))
            return 0;

        if (MEM8((uint32_t)current) == 0U &&
            MEM8((uint32_t)next) == 0U) {
            *byte_count = index + 2U;
            return 1;
        }
    }

    return 0;
}

/*
 * sub_004193E4: acquire the process environment block and return a private
 * CRT-owned copy. Wide acquisition is preferred on first use; a failed first
 * attempt falls back to the ANSI API and records the selected representation.
 */
void sub_004193E4(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ecx = g_ecx;
    uint32_t result = 0U;
    uint32_t source = 0U;
    uint32_t mode = 0U;
    uint32_t wide_characters = 0U;
    uint32_t byte_count = 0U;
    uint32_t environment_target = 0U;
    uint32_t free_target = 0U;
    uint32_t converter_target = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004193E4));
    mach_enter();

    if (!stack_range(entry_esp, 4U)) {
        g_eax = 0U;
        g_ebx = saved_ebx; g_ebp = saved_ebp;
        g_esi = saved_esi; g_edi = saved_edi; g_ecx = saved_ecx;
        g_esp = entry_esp + 4U;
        mach_leave();
        RECOMP_FLAGS_OUT();
        return;
    }

    g_ebx = 0U;
    g_esi = 0U;
    g_edi = 0U;
    mode = stack_range(SPINWIN_ENVIRONMENT_MODE, 4U)
        ? MEM32(SPINWIN_ENVIRONMENT_MODE) : 0U;
    g_eax = mode;

    if (mode == 0U || mode == 1U) {
        environment_target =
            stack_range(SPINWIN_GET_ENVIRONMENT_STRINGS_W_IAT, 4U)
                ? MEM32(SPINWIN_GET_ENVIRONMENT_STRINGS_W_IAT) : 0U;
        if (environment_target != 0U) {
            source = hle_call_guest(environment_target, 0, NULL);
            RECOMP_FLAGS_IN();
        }
        g_esi = source;

        if (source == 0U && mode == 0U) {
            environment_target =
                stack_range(SPINWIN_GET_ENVIRONMENT_STRINGS_A_IAT, 4U)
                    ? MEM32(SPINWIN_GET_ENVIRONMENT_STRINGS_A_IAT) : 0U;
            if (environment_target != 0U) {
                source = hle_call_guest(environment_target, 0, NULL);
                RECOMP_FLAGS_IN();
            }
            g_edi = source;
            if (source != 0U) {
                mode = 2U;
                if (stack_range(SPINWIN_ENVIRONMENT_MODE, 4U))
                    MEM32(SPINWIN_ENVIRONMENT_MODE) = mode;
            }
        } else if (source != 0U) {
            mode = 1U;
            if (stack_range(SPINWIN_ENVIRONMENT_MODE, 4U))
                MEM32(SPINWIN_ENVIRONMENT_MODE) = mode;
        }
    } else if (mode == 2U) {
        environment_target =
            stack_range(SPINWIN_GET_ENVIRONMENT_STRINGS_A_IAT, 4U)
                ? MEM32(SPINWIN_GET_ENVIRONMENT_STRINGS_A_IAT) : 0U;
        if (environment_target != 0U) {
            source = hle_call_guest(environment_target, 0, NULL);
            RECOMP_FLAGS_IN();
        }
        g_edi = source;
    }

    if (source == 0U || (mode != 1U && mode != 2U))
        goto environment_done;

    if (mode == 1U) {
        uint32_t converter_args[8];
        uint32_t conversion_bytes = 0U;
        uint32_t allocation_args[1];

        if (!spinwin_environment_wide_length(source, &wide_characters))
            goto environment_release_wide;

        /* The native frame leaves the WCHAR count in ECX at function exit. */
        g_ecx = wide_characters;
        if (wide_characters > UINT32_MAX / 2U)
            goto environment_release_wide;

        converter_target =
            stack_range(SPINWIN_WIDE_CHAR_TO_MULTI_BYTE_IAT, 4U)
                ? MEM32(SPINWIN_WIDE_CHAR_TO_MULTI_BYTE_IAT) : 0U;
        converter_args[0] = 0U;                 /* CP_ACP */
        converter_args[1] = 0U;                 /* dwFlags */
        converter_args[2] = source;
        converter_args[3] = wide_characters;
        converter_args[4] = 0U;                 /* sizing pass */
        converter_args[5] = 0U;
        converter_args[6] = 0U;                 /* default char */
        converter_args[7] = 0U;                 /* used-default flag */
        if (converter_target != 0U) {
            conversion_bytes =
                hle_call_guest(converter_target, 8, converter_args);
            RECOMP_FLAGS_IN();
        }
        g_ebp = conversion_bytes;
        if (conversion_bytes == 0U)
            goto environment_release_wide;

        allocation_args[0] = conversion_bytes;
        result = hle_call_guest(
            SPINWIN_ENVIRONMENT_ALLOC, 1, allocation_args);
        RECOMP_FLAGS_IN();
        g_esi = result;
        if (result != 0U) {
            converter_args[4] = result;
            converter_args[5] = conversion_bytes;
            if (converter_target != 0U) {
                const uint32_t converted =
                    hle_call_guest(converter_target, 8, converter_args);
                RECOMP_FLAGS_IN();
                if (converted == 0U) {
                    const uint32_t release_args[1] = {result};
                    (void)hle_call_guest(
                        SPINWIN_ENVIRONMENT_BLOCK_FREE, 1, release_args);
                    RECOMP_FLAGS_IN();
                    result = 0U;
                }
            } else {
                const uint32_t release_args[1] = {result};
                (void)hle_call_guest(
                    SPINWIN_ENVIRONMENT_BLOCK_FREE, 1, release_args);
                RECOMP_FLAGS_IN();
                result = 0U;
            }
        }

environment_release_wide:
        free_target =
            stack_range(SPINWIN_FREE_ENVIRONMENT_STRINGS_W_IAT, 4U)
                ? MEM32(SPINWIN_FREE_ENVIRONMENT_STRINGS_W_IAT) : 0U;
        if (free_target != 0U && source != 0U) {
            const uint32_t release_environment[1] = {source};
            (void)hle_call_guest(free_target, 1, release_environment);
            RECOMP_FLAGS_IN();
        }
    } else {
        uint32_t allocation_args[1];
        if (!spinwin_environment_ansi_length(source, &byte_count))
            goto environment_release_ansi;

        allocation_args[0] = byte_count;
        result = hle_call_guest(
            SPINWIN_ENVIRONMENT_ALLOC, 1, allocation_args);
        RECOMP_FLAGS_IN();
        g_esi = result;

        if (result != 0U) {
            const uint32_t move_args[3] = {
                result, source, byte_count
            };
            (void)hle_call_guest(
                SPINWIN_ENVIRONMENT_MEMORY_MOVE, 3, move_args);
            RECOMP_FLAGS_IN();
        }

environment_release_ansi:
        free_target =
            stack_range(SPINWIN_FREE_ENVIRONMENT_STRINGS_A_IAT, 4U)
                ? MEM32(SPINWIN_FREE_ENVIRONMENT_STRINGS_A_IAT) : 0U;
        if (free_target != 0U && source != 0U) {
            const uint32_t release_environment[1] = {source};
            (void)hle_call_guest(free_target, 1, release_environment);
            RECOMP_FLAGS_IN();
        }
    }

environment_done:
    _flag_a = result;
    _flag_b = result;
    _cf = 0U;
    _flag_k = FK_TEST;
    g_eax = result;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    if (mode != 1U || wide_characters == 0U)
        g_ecx = saved_ecx;
    g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/* CRT low-level descriptor table and standard-handle initialization. */
#define SPINWIN_CRT_FD_TABLE_POINTERS UINT32_C(0x00919C60)
#define SPINWIN_CRT_FD_TABLE_CAPACITY UINT32_C(0x00919D60)
#define SPINWIN_CRT_FD_GET_FILE_TYPE_IAT UINT32_C(0x0041D05C)
#define SPINWIN_CRT_FD_GET_STD_HANDLE_IAT UINT32_C(0x0041D060)
#define SPINWIN_CRT_FD_SET_HANDLE_COUNT_IAT UINT32_C(0x0041D064)
#define SPINWIN_CRT_FD_GET_STARTUP_INFO_A_IAT UINT32_C(0x0041D0F8)

static int spinwin_crt_fd_initialize_page(uint32_t page)
{
    if (!stack_range(page, 0x100U))
        return 0;

    for (uint32_t index = 0U; index < 32U; ++index) {
        const uint32_t descriptor = page + index * 8U;
        MEM32(descriptor) = UINT32_MAX;
        MEM8(descriptor + 4U) = 0U;
        MEM8(descriptor + 5U) = 0x0AU;
    }

    return 1;
}

static uint32_t spinwin_crt_fd_entry_address(uint32_t index)
{
    const uint32_t page_index = index >> 5U;
    const uint32_t slot = index & 31U;
    const uint64_t pointer_address =
        (uint64_t)SPINWIN_CRT_FD_TABLE_POINTERS +
        (uint64_t)page_index * 4U;

    if (index >= 0x800U || pointer_address > UINT32_MAX ||
        !stack_range((uint32_t)pointer_address, 4U))
        return 0U;

    const uint32_t page = MEM32((uint32_t)pointer_address);
    const uint64_t descriptor =
        (uint64_t)page + (uint64_t)slot * 8U;

    if (page == 0U || descriptor > UINT32_MAX ||
        !stack_range((uint32_t)descriptor, 8U))
        return 0U;

    return (uint32_t)descriptor;
}

/*
 * sub_00419516: create the CRT descriptor table, import inheritable handles
 * from STARTUPINFOA.Reserved2, initialize descriptors 0..2, and publish the
 * available descriptor count through SetHandleCount.
 */
void sub_00419516(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = 0U;
    uint32_t first_page = 0U;
    uint32_t startup_info = 0U;
    uint32_t startup_target = 0U;
    uint32_t file_type_target = 0U;
    uint32_t std_handle_target = 0U;
    uint32_t set_handle_count_target = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419516));
    mach_enter();

    if (entry_esp < 0x44U || entry_esp > UINT32_MAX - 4U ||
        !stack_range(entry_esp - 0x44U, 0x44U)) {
        goto descriptor_table_done;
    }

    /* The first allocation contains 32 descriptors, each eight bytes long. */
    {
        const uint32_t allocation_args[1] = {0x100U};
        first_page = hle_call_guest(
            SPINWIN_ENVIRONMENT_ALLOC, 1, allocation_args);
        RECOMP_FLAGS_IN();
    }

    MEM32(SPINWIN_CRT_FD_TABLE_POINTERS) = first_page;
    MEM32(SPINWIN_CRT_FD_TABLE_CAPACITY) = 32U;

    if (!spinwin_crt_fd_initialize_page(first_page)) {
        const uint32_t error_args[1] = {0x1BU};
        (void)hle_call_guest(SPINWIN_ENVIRONMENT_ERROR, 1, error_args);
        RECOMP_FLAGS_IN();
        goto descriptor_table_done;
    }

    /* The original STARTUPINFOA local begins at entry ESP minus 0x44. */
    startup_info = entry_esp - 0x44U;
    for (uint32_t offset = 0U; offset < 0x44U; offset += 4U)
        MEM32(startup_info + offset) = 0U;

    startup_target =
        stack_range(SPINWIN_CRT_FD_GET_STARTUP_INFO_A_IAT, 4U)
            ? MEM32(SPINWIN_CRT_FD_GET_STARTUP_INFO_A_IAT) : 0U;
    if (startup_target != 0U) {
        const uint32_t startup_args[1] = {startup_info};
        (void)hle_call_guest(startup_target, 1, startup_args);
        RECOMP_FLAGS_IN();
    }

    /* STARTUPINFOA.cbReserved2 is at +0x32, lpReserved2 at +0x34. */
    {
        const uint32_t reserved_size =
            (uint32_t)MEM8(startup_info + 0x32U) |
            ((uint32_t)MEM8(startup_info + 0x33U) << 8U);
        const uint32_t reserved_block = MEM32(startup_info + 0x34U);

        if (reserved_size != 0U && reserved_block != 0U &&
            stack_range(reserved_block, 4U)) {
            const uint32_t inherited_total = MEM32(reserved_block);
            uint32_t inherited_count = inherited_total;
            const uint64_t flags_address64 =
                (uint64_t)reserved_block + 4U;
            const uint64_t handles_address64 =
                flags_address64 + inherited_total;

            if (inherited_count > 0x800U)
                inherited_count = 0x800U;

            if (flags_address64 <= UINT32_MAX &&
                handles_address64 <= UINT32_MAX &&
                (inherited_count == 0U ||
                 (stack_range((uint32_t)flags_address64, inherited_count) &&
                  stack_range((uint32_t)handles_address64,
                              inherited_count * 4U)))) {
                uint32_t capacity =
                    MEM32(SPINWIN_CRT_FD_TABLE_CAPACITY);

                /* Each additional allocation contributes another 32 slots. */
                while (capacity < inherited_count && capacity < 0x800U) {
                    const uint32_t page_index = capacity >> 5U;
                    const uint64_t pointer_address64 =
                        (uint64_t)SPINWIN_CRT_FD_TABLE_POINTERS +
                        (uint64_t)page_index * 4U;
                    const uint32_t allocation_args[1] = {0x100U};
                    uint32_t page = 0U;

                    if (pointer_address64 > UINT32_MAX ||
                        !stack_range((uint32_t)pointer_address64, 4U))
                        break;

                    page = hle_call_guest(
                        SPINWIN_ENVIRONMENT_ALLOC, 1, allocation_args);
                    RECOMP_FLAGS_IN();

                    if (!spinwin_crt_fd_initialize_page(page)) {
                        inherited_count = capacity;
                        break;
                    }

                    MEM32((uint32_t)pointer_address64) = page;
                    capacity += 32U;
                    MEM32(SPINWIN_CRT_FD_TABLE_CAPACITY) = capacity;
                }

                capacity = MEM32(SPINWIN_CRT_FD_TABLE_CAPACITY);
                if (inherited_count > capacity)
                    inherited_count = capacity;

                file_type_target =
                    stack_range(SPINWIN_CRT_FD_GET_FILE_TYPE_IAT, 4U)
                        ? MEM32(SPINWIN_CRT_FD_GET_FILE_TYPE_IAT) : 0U;

                for (uint32_t index = 0U;
                     index < inherited_count; ++index) {
                    const uint32_t handle =
                        MEM32((uint32_t)handles_address64 + index * 4U);
                    const uint32_t inherited_flags =
                        MEM8((uint32_t)flags_address64 + index);
                    int valid = handle != UINT32_MAX &&
                                (inherited_flags & 1U) != 0U;

                    /* Flag 0x08 marks an inherited handle as prevalidated. */
                    if (valid && (inherited_flags & 8U) == 0U) {
                        uint32_t file_type = 0U;
                        if (file_type_target != 0U) {
                            const uint32_t file_type_args[1] = {handle};
                            file_type = hle_call_guest(
                                file_type_target, 1, file_type_args);
                            RECOMP_FLAGS_IN();
                        }
                        if (file_type == 0U)
                            valid = 0;
                    }

                    if (valid) {
                        const uint32_t descriptor =
                            spinwin_crt_fd_entry_address(index);
                        if (descriptor != 0U) {
                            MEM32(descriptor) = handle;
                            MEM8(descriptor + 4U) =
                                (uint8_t)inherited_flags;
                        }
                    }
                }
            }
        }
    }

    /* Fill missing standard descriptors from GetStdHandle(-10, -11, -12). */
    std_handle_target =
        stack_range(SPINWIN_CRT_FD_GET_STD_HANDLE_IAT, 4U)
            ? MEM32(SPINWIN_CRT_FD_GET_STD_HANDLE_IAT) : 0U;
    file_type_target =
        stack_range(SPINWIN_CRT_FD_GET_FILE_TYPE_IAT, 4U)
            ? MEM32(SPINWIN_CRT_FD_GET_FILE_TYPE_IAT) : 0U;

    for (uint32_t index = 0U; index < 3U; ++index) {
        const uint32_t descriptor = spinwin_crt_fd_entry_address(index);
        if (descriptor == 0U)
            continue;

        if (MEM32(descriptor) != UINT32_MAX) {
            MEM8(descriptor + 4U) |= 0x80U;
        } else {
            uint32_t standard_handle = UINT32_MAX;
            uint32_t file_type = 0U;
            const uint32_t standard_argument = UINT32_C(0xFFFFFFF6) - index;

            MEM8(descriptor + 4U) = 0x81U;
            if (std_handle_target != 0U) {
                const uint32_t standard_args[1] = {standard_argument};
                standard_handle = hle_call_guest(
                    std_handle_target, 1, standard_args);
                RECOMP_FLAGS_IN();
            }

            if (standard_handle != UINT32_MAX && file_type_target != 0U) {
                const uint32_t file_type_args[1] = {standard_handle};
                file_type = hle_call_guest(
                    file_type_target, 1, file_type_args);
                RECOMP_FLAGS_IN();
            }

            if (standard_handle != UINT32_MAX && file_type != 0U) {
                MEM32(descriptor) = standard_handle;
                file_type &= 0xFFU;
                if (file_type == 2U)
                    MEM8(descriptor + 4U) |= 0x40U;
                else if (file_type == 3U)
                    MEM8(descriptor + 4U) |= 0x08U;
            } else {
                MEM8(descriptor + 4U) |= 0x40U;
            }
        }
    }

    set_handle_count_target =
        stack_range(SPINWIN_CRT_FD_SET_HANDLE_COUNT_IAT, 4U)
            ? MEM32(SPINWIN_CRT_FD_SET_HANDLE_COUNT_IAT) : 0U;
    if (set_handle_count_target != 0U) {
        const uint32_t count_args[1] = {
            MEM32(SPINWIN_CRT_FD_TABLE_CAPACITY)
        };
        result = hle_call_guest(set_handle_count_target, 1, count_args);
        RECOMP_FLAGS_IN();
    }

descriptor_table_done:
    g_eax = result;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_esp = entry_esp + 4U;

    /* The native epilogue ends with ADD ESP,0x44. */
    _flag_a = entry_esp - 0x44U;
    _flag_b = 0x44U;
    _cf = 0U;
    _flag_k = FK_ADD;

    mach_leave();
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00419197: build the CRT argv vector with a count pass followed by a
 * population pass. The single allocation contains argc pointers and the
 * packed NUL-terminated argument strings.
 */
void sub_00419197(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t frame_ebp = 0U;
    uint32_t command_line = 0U;
    uint32_t module_name = SPINWIN_PROCESS_MODULE_NAME_BUFFER;
    uint32_t argument_count = 1U;
    uint32_t string_bytes = 0U;
    uint32_t argument_array = 0U;
    uint32_t allocation_bytes = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419197));
    mach_enter();

    /* PUSH EBP; MOV EBP,ESP; reserve two local DWORDs and save EBX/ESI/EDI. */
    if (entry_esp < 24U ||
        !stack_range(entry_esp - 24U, 28U)) {
        g_eax = 0U;
        mach_leave();
        g_esp = entry_esp + 4U;
        RECOMP_FLAGS_OUT();
        return;
    }
    frame_ebp = entry_esp - 4U;
    g_ebp = frame_ebp;
    g_esp = frame_ebp - 20U;
    MEM32(frame_ebp - 4U) = argument_count;
    MEM32(frame_ebp - 8U) = string_bytes;
    g_ebx = 0U;

    if (stack_range(SPINWIN_COMMAND_LINE_INITIALIZED, 4U)) {
        const uint32_t initialized = MEM32(SPINWIN_COMMAND_LINE_INITIALIZED);
        _flag_a = initialized;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;
        if (initialized == 0U) {
            g_eax = hle_call_guest(SPINWIN_COMMAND_LINE_INIT_HELPER, 0, NULL);
            RECOMP_FLAGS_IN();
        }
    }

    /* GetModuleFileNameA(NULL, 0x918870, 0x104). */
    {
        const uint32_t filename_args[3] = {
            0U, module_name, UINT32_C(0x104)
        };
        const uint32_t import_target = stack_range(
            SPINWIN_PROCESS_MODULE_NAME_IAT, 4U)
            ? MEM32(SPINWIN_PROCESS_MODULE_NAME_IAT) : 0U;
        g_esi = module_name;
        g_eax = hle_call_guest(import_target, 3, filename_args);
        RECOMP_FLAGS_IN();
    }
    if (stack_range(SPINWIN_PROCESS_MODULE_NAME_POINTER, 4U))
        MEM32(SPINWIN_PROCESS_MODULE_NAME_POINTER) = module_name;

    command_line = stack_range(SPINWIN_COMMAND_LINE_POINTER, 4U)
        ? MEM32(SPINWIN_COMMAND_LINE_POINTER) : 0U;
    _flag_a = command_line;
    _flag_b = command_line;
    _cf = 0U;
    _flag_k = FK_TEST;
    if (!stack_range(command_line, 1U) || MEM8(command_line) == 0U)
        command_line = module_name;
    g_edi = command_line;

    /* First tokenizer pass: argv and text destinations are both NULL. */
    {
        const uint32_t measure_args[5] = {
            command_line,
            0U,
            0U,
            frame_ebp - 4U,
            frame_ebp - 8U
        };
        g_eax = hle_call_guest(
            SPINWIN_PROCESS_TOKENIZER, 5, measure_args);
        RECOMP_FLAGS_IN();
    }
    argument_count = stack_range(frame_ebp - 4U, 4U)
        ? MEM32(frame_ebp - 4U) : 1U;
    string_bytes = stack_range(frame_ebp - 8U, 4U)
        ? MEM32(frame_ebp - 8U) : 0U;
    _flag_a = string_bytes;
    _flag_b = argument_count * 4U;
    _cf = (uint32_t)((uint64_t)string_bytes +
                     (uint64_t)argument_count * 4U > UINT32_MAX);
    _flag_k = FK_ADD;
    allocation_bytes = string_bytes + argument_count * 4U;

    {
        const uint32_t allocation_args[1] = {allocation_bytes};
        argument_array = hle_call_guest(
            SPINWIN_ENVIRONMENT_ALLOC, 1, allocation_args);
        RECOMP_FLAGS_IN();
    }
    g_esi = argument_array;
    _flag_a = argument_array;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_CMP;
    if (argument_array == 0U) {
        const uint32_t error_code = 8U;
        g_eax = hle_call_guest(
            SPINWIN_ENVIRONMENT_ERROR, 1, &error_code);
        RECOMP_FLAGS_IN();
        g_ecx = error_code;
    }

    /* Second pass: write argv pointers and copy argument strings. */
    {
        const uint32_t string_destination =
            argument_array + argument_count * 4U;
        const uint32_t populate_args[5] = {
            command_line,
            argument_array,
            string_destination,
            frame_ebp - 4U,
            frame_ebp - 8U
        };
        g_eax = hle_call_guest(
            SPINWIN_PROCESS_TOKENIZER, 5, populate_args);
        RECOMP_FLAGS_IN();
    }

    argument_count = stack_range(frame_ebp - 4U, 4U)
        ? MEM32(frame_ebp - 4U) : 1U;
    _flag_a = argument_count;
    _flag_b = 1U;
    argument_count -= 1U;
    _flag_k = FK_DEC;

    if (stack_range(SPINWIN_PROCESS_ARGV_POINTER, 4U))
        MEM32(SPINWIN_PROCESS_ARGV_POINTER) = argument_array;
    if (stack_range(SPINWIN_PROCESS_ARGC, 4U))
        MEM32(SPINWIN_PROCESS_ARGC) = argument_count;

    g_eax = argument_count;
    g_edi = saved_edi;
    g_esi = saved_esi;
    g_ebx = saved_ebx;
    g_ebp = caller_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00419086: return the command-line tail after the executable name.
 * Quoted names honour DBCS lead bytes; unquoted names end at whitespace.
 */
void sub_00419086(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t cursor = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419086));
    mach_enter();

    if (stack_range(SPINWIN_COMMAND_LINE_INITIALIZED, 4U) &&
        MEM32(SPINWIN_COMMAND_LINE_INITIALIZED) == 0U) {
        (void)hle_call_guest(SPINWIN_COMMAND_LINE_INIT_HELPER, 0, NULL);
        RECOMP_FLAGS_IN();
    }

    if (stack_range(SPINWIN_COMMAND_LINE_POINTER, 4U)) {
        cursor = MEM32(SPINWIN_COMMAND_LINE_POINTER);
        if (stack_range(cursor, 1U)) {
            const uint32_t first = MEM8(cursor);
            g_esi = cursor;
            _flag_a = first << 24U;
            _flag_b = UINT32_C(0x22) << 24U;
            _cf = (uint32_t)(first < UINT32_C(0x22));
            _flag_k = FK_NARROW(FK_CMP, 24);

            if (first == UINT32_C(0x22)) {
                /* The initial quote is not part of the returned tail. */
                for (uint32_t scanned = 0U; scanned < UINT32_C(0x100000);
                     ++scanned) {
                    uint32_t character;
                    uint32_t lead_byte;

                    if (cursor == UINT32_MAX ||
                        !stack_range(cursor + 1U, 1U)) {
                        break;
                    }

                    character = MEM8(cursor + 1U);
                    ++cursor;
                    g_esi = cursor;
                    _flag_a = character << 24U;
                    _flag_b = UINT32_C(0x22) << 24U;
                    _cf = (uint32_t)(character < UINT32_C(0x22));
                    _flag_k = FK_NARROW(FK_CMP, 24);

                    if (character == UINT32_C(0x22))
                        break;

                    _flag_a = character << 24U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_NARROW(FK_TEST, 24);
                    if (character == 0U)
                        break;

                    lead_byte = hle_call_guest(
                        SPINWIN_COMMAND_LINE_DBCS_HELPER, 1, &character);
                    RECOMP_FLAGS_IN();
                    /* POP ECX restores the byte pushed for the helper call. */
                    g_ecx = character;
                    _flag_a = lead_byte;
                    _flag_b = lead_byte;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    if (lead_byte != 0U) {
                        if (cursor == UINT32_MAX)
                            break;
                        ++cursor;
                        g_esi = cursor;
                    }
                }

                if (stack_range(cursor, 1U) &&
                    MEM8(cursor) == UINT32_C(0x22)) {
                    ++cursor;
                    g_esi = cursor;
                    _flag_a = (cursor - 1U) << 0U;
                    _flag_b = UINT32_C(0x22);
                    _cf = 0U;
                    _flag_k = FK_INC;
                }
            } else if (first > UINT32_C(0x20)) {
                /* Skip the remainder of an unquoted executable token. */
                ++cursor;
                g_esi = cursor;
                for (uint32_t scanned = 0U;
                     scanned < UINT32_C(0x100000); ++scanned) {
                    if (!stack_range(cursor, 1U))
                        break;
                    const uint32_t character = MEM8(cursor);
                    _flag_a = character << 24U;
                    _flag_b = UINT32_C(0x20) << 24U;
                    _cf = (uint32_t)(character < UINT32_C(0x20));
                    _flag_k = FK_NARROW(FK_CMP, 24);
                    if (character <= UINT32_C(0x20))
                        break;
                    if (cursor == UINT32_MAX)
                        break;
                    ++cursor;
                    g_esi = cursor;
                }
            }

            /* The common tail skips all whitespace bytes (<= ASCII space). */
            for (uint32_t scanned = 0U;
                 scanned < UINT32_C(0x100000); ++scanned) {
                if (!stack_range(cursor, 1U))
                    break;
                const uint32_t character = MEM8(cursor);
                _flag_a = character << 24U;
                _flag_b = character << 24U;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                if (character == 0U)
                    break;

                _flag_a = character << 24U;
                _flag_b = UINT32_C(0x20) << 24U;
                _cf = (uint32_t)(character < UINT32_C(0x20));
                _flag_k = FK_NARROW(FK_CMP, 24);
                if (character > UINT32_C(0x20))
                    break;

                if (cursor == UINT32_MAX)
                    break;
                ++cursor;
                g_esi = cursor;
            }

            if (stack_range(cursor, 1U))
                result = cursor;
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_00419043: locate a 12-byte CRT record by its first DWORD key. */
void sub_00419043(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t table_begin = UINT32_C(0x00424E90);
    const uint32_t count_va = UINT32_C(0x00424F10);
    const uint32_t record_size = UINT32_C(12);
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U, end = table_begin;

    RECOMP_ENTER(UINT32_C(0x00419043));
    mach_enter();

    if (stack_range(entry_esp, 8U) &&
        stack_range(count_va, 4U)) {
        const uint32_t wanted = MEM32(entry_esp + 4U);
        const uint32_t count = MEM32(count_va);
        const uint64_t bytes = (uint64_t)count * record_size;

        g_edx = wanted;
        if (bytes <= UINT32_MAX && bytes != 0U &&
            stack_range(table_begin, (uint32_t)bytes)) {
            end = table_begin + (uint32_t)bytes;
            g_ecx = end;
            for (uint32_t i = 0U; i < count; ++i) {
                const uint32_t record = table_begin + i * record_size;
                const uint32_t key = MEM32(record);
                _flag_a = key;
                _flag_b = wanted;
                _cf = (uint32_t)(key < wanted);
                _flag_k = FK_CMP;
                if (key == wanted) {
                    result = record;
                    break;
                }
            }
        } else {
            g_ecx = end;
        }
    }

    if (result == 0U) {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/* sub_00418F02: dispatch a pending runtime notification by record key. */
void sub_00418F02(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00418F02));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t key = MEM32(entry_esp + 4U);
        const uint32_t notification = MEM32(entry_esp + 8U);
        const uint32_t lookup_result =
            hle_call_guest(UINT32_C(0x00419043), 1, &key);
        RECOMP_FLAGS_IN();
        /* The lifted call site pops its key argument into ECX. */
        g_ecx = key;

        if (lookup_result == 0U ||
            !stack_range(lookup_result, 12U)) {
            const uint32_t fallback =
                MEM32(SPINWIN_RUNTIME_NOTIFICATION_FALLBACK_IAT);
            if (fallback != 0U) {
                result = hle_call_guest(fallback, 1, &notification);
                RECOMP_FLAGS_IN();
            }
        } else {
            const uint32_t callback = MEM32(lookup_result + 8U);
            const uint32_t record_type = MEM32(lookup_result + 4U);
            g_ebx = callback;

            if (callback == 0U) {
                const uint32_t fallback =
                    MEM32(SPINWIN_RUNTIME_NOTIFICATION_FALLBACK_IAT);
                if (fallback != 0U) {
                    result = hle_call_guest(fallback, 1, &notification);
                    RECOMP_FLAGS_IN();
                }
            } else if (callback == 5U) {
                MEM32(lookup_result + 8U) = 0U;
                result = 1U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else if (callback == 1U) {
                result = UINT32_MAX;
                _flag_a = UINT32_MAX;
                _flag_b = UINT32_MAX;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else {
                const uint32_t previous_notification =
                    MEM32(SPINWIN_RUNTIME_NOTIFICATION);
                MEM32(SPINWIN_RUNTIME_NOTIFICATION) = notification;

                if (record_type != 8U) {
                    const uint32_t callback_args[1] = {record_type};
                    MEM32(lookup_result + 8U) = 0U;
                    g_ecx = record_type;
                    (void)hle_call_guest(callback, 1, callback_args);
                    RECOMP_FLAGS_IN();
                    /* The original POP ECX restores the pushed record type. */
                    g_ecx = record_type;
                } else {
                    const uint32_t queue_start =
                        MEM32(SPINWIN_RUNTIME_QUEUE_START);
                    const uint32_t queue_count =
                        MEM32(SPINWIN_RUNTIME_QUEUE_COUNT);
                    const uint32_t queue_end = queue_start + queue_count;
                    const uint32_t status = MEM32(lookup_result);
                    const uint32_t previous_error_class =
                        MEM32(SPINWIN_RUNTIME_ERROR_CLASS);
                    uint32_t error_class = previous_error_class;
                    uint32_t callback_args[2];

                    /*
                     * The original compare skips the drain when the
                     * 32-bit end calculation wraps or the count is zero.
                     */
                    if (queue_start < queue_end) {
                        for (uint32_t i = 0U; i < queue_count; ++i) {
                            const uint64_t slot =
                                (uint64_t)SPINWIN_RUNTIME_QUEUE_BASE +
                                ((uint64_t)queue_start + i) * 12U;
                            if (slot > UINT32_MAX ||
                                !stack_range((uint32_t)slot, 4U)) {
                                break;
                            }
                            MEM32((uint32_t)slot) = 0U;
                        }
                    }

                    switch (status) {
                    case UINT32_C(0xC000008E): error_class = 0x83U; break;
                    case UINT32_C(0xC0000090): error_class = 0x81U; break;
                    case UINT32_C(0xC0000091): error_class = 0x84U; break;
                    case UINT32_C(0xC0000093): error_class = 0x85U; break;
                    case UINT32_C(0xC000008D): error_class = 0x82U; break;
                    case UINT32_C(0xC000008F): error_class = 0x86U; break;
                    case UINT32_C(0xC0000092): error_class = 0x8AU; break;
                    default: break;
                    }

                    MEM32(SPINWIN_RUNTIME_ERROR_CLASS) = error_class;
                    callback_args[0] = 8U;
                    callback_args[1] = error_class;
                    g_ecx = queue_start;
                    (void)hle_call_guest(callback, 2, callback_args);
                    RECOMP_FLAGS_IN();
                    MEM32(SPINWIN_RUNTIME_ERROR_CLASS) =
                        previous_error_class;
                }

                MEM32(SPINWIN_RUNTIME_NOTIFICATION) =
                    previous_notification;
                result = UINT32_MAX;
                _flag_a = UINT32_MAX;
                _flag_b = UINT32_MAX;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_004153B5: x87 multiply-back tolerance probe.
 *
 * The CRT computes numerator - (numerator / denominator) * denominator
 * and returns one only when that residual is strictly greater than the
 * executable's tolerance constant. The native pushes/pops its x87 value
 * around FCOMP, leaving the caller's x87 stack unchanged.
 */
void sub_004153B5(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004153B5));
    mach_enter();

    if (stack_range(entry_esp, 4U) &&
        stack_range(UINT32_C(0x0041D448), 8U) &&
        stack_range(UINT32_C(0x0041D478), 8U) &&
        stack_range(UINT32_C(0x0041D480), 8U)) {
        const double denominator = MEMD(UINT32_C(0x0041D480));
        const double numerator = MEMD(UINT32_C(0x0041D478));
        const double tolerance = MEMD(UINT32_C(0x0041D448));
        volatile double quotient = numerator / denominator;
        volatile double restored = quotient * denominator;
        volatile double residual = numerator - restored;

        if (residual > tolerance) {
            /* PUSH 1 / POP EAX does not change the SAHF comparison flags. */
            g_eax = 1U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_EFLAGS;
        } else {
            /* The native <= / unordered path executes XOR EAX,EAX. */
            g_eax = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        /* Reject an unavailable guest frame or constant region safely. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_004153F3: query the processor's floating-point precision-errata flag.
 *
 * The PE loads KERNEL32 and resolves IsProcessorFeaturePresent dynamically,
 * then calls it with PF_FLOATING_POINT_PRECISION_ERRATA (zero). The portable
 * host already exposes registered kernel32 shims by name, so hle_resolve()
 * performs the equivalent export lookup. If the export is unavailable, keep
 * the original x87 arithmetic probe as the compatibility fallback.
 */
void sub_004153F3(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x004153F3));
    mach_enter();

    if (stack_range(entry_esp, 4U)) {
        const uint32_t is_processor_feature_present =
            hle_resolve("IsProcessorFeaturePresent");

        if (is_processor_feature_present != 0U) {
            const uint32_t feature = 0U; /* PF_FLOATING_POINT_PRECISION_ERRATA */
            RECOMP_FLAGS_OUT();
            result = hle_call_guest(
                is_processor_feature_present, 1, &feature);
            RECOMP_FLAGS_IN();

            /*
             * The native TEST after GetProcAddress is the last flag-writing
             * instruction before the API call and the return. The kernel32
             * shim's RET leaves that comparison state intact.
             */
            _flag_a = is_processor_feature_present;
            _flag_b = is_processor_feature_present;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            /* Native fallback: JMP sub_004153B5, which returns directly. */
            RECOMP_FLAGS_OUT();
            result = hle_call_guest(
                UINT32_C(0x004153B5), 0, NULL);
            RECOMP_FLAGS_IN();
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00419930: update selected x87 exception-mask bits through the CRT's
 * status/control converters, returning the merged Win32-style mask.
 *
 * FNSTCW overwrites the low word of the saved ECX stack slot before the first
 * converter call. Consequently the converter input also retains ECX's high
 * word; the two POP ECX instructions and final POP ESI preserve that original
 * register-transfer behavior.
 */
void sub_00419930(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t saved_esi = g_esi;
    const uint16_t old_control = g_fpu_cw;
    uint32_t fpu_status = 0U;
    uint32_t requested = 0U;
    uint32_t mask = 0U;
    uint32_t merged = 0U;
    uint32_t updated_control = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419930));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        requested = MEM32(entry_esp + 4U);
        mask = MEM32(entry_esp + 8U);

        /* The 16-bit FNSTCW store leaves ECX's upper word in the local. */
        fpu_status = (saved_ecx & UINT32_C(0xFFFF0000)) |
                     (uint32_t)old_control;
        updated_control = hle_call_guest(
            UINT32_C(0x0041997B), 1, &fpu_status);
        RECOMP_FLAGS_IN();

        merged = (updated_control & ~mask) | (requested & mask);
        g_eax = requested;
        g_esi = merged;

        updated_control = hle_call_guest(
            UINT32_C(0x00419A0D), 1, &merged);
        RECOMP_FLAGS_IN();

        MEM32(entry_esp + 8U) = updated_control;
        g_fpu_cw = (uint16_t)MEM16(entry_esp + 8U);
        g_eax = merged;

        /* Match the original POP sequence around the FNSTCW stack slot. */
        g_ecx = saved_esi;
        g_esi = fpu_status;
    } else {
        g_eax = 0U;
    }

    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00419965: clear the selected x87 pending-status bit from the caller's
 * mask and delegate the resulting control-word update to sub_00419930.
 * The two caller-side POP ECX instructions leave the cleared mask in ECX.
 */
void sub_00419965(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419965));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t requested = MEM32(entry_esp + 4U);
        const uint32_t mask =
            MEM32(entry_esp + 8U) & UINT32_C(0xFFF7FFFF);
        const uint32_t args[2] = {requested, mask};

        g_eax = hle_call_guest(UINT32_C(0x00419930), 2, args);
        RECOMP_FLAGS_IN();

        /* The original wrapper pops the second pushed argument last. */
        g_ecx = mask;
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_0041997B: translate the CRT floating-point status flags to Win32 bits. */
void sub_0041997B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t input = 0U, result = 0U;

    RECOMP_ENTER(UINT32_C(0x0041997B));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        input = MEM32(entry_esp + 4U);
        g_ebx = input;

        if ((input & 0x01U) != 0U) result |= 0x10U;
        if ((input & 0x04U) != 0U) result |= 0x08U;
        if ((input & 0x08U) != 0U) result |= 0x04U;
        if ((input & 0x10U) != 0U) result |= 0x02U;
        if ((input & 0x20U) != 0U) result |= 0x01U;
        if ((input & 0x02U) != 0U) result |= 0x00080000U;

        switch (input & 0x0C00U) {
        case 0x0400U: result |= 0x00000100U; break;
        case 0x0800U: result |= 0x00000200U; break;
        case 0x0C00U: result |= 0x00000300U; break;
        default: break;
        }

        switch (input & 0x0300U) {
        case 0x0000U: result |= 0x00020000U; break;
        case 0x0200U: result |= 0x00010000U; break;
        default: break;
        }

        g_ecx = input & 0x0300U;
        g_edx = input & 0x0C00U;
    }

    if ((input & 0x00001000U) != 0U) {
        result |= 0x00040000U;
        _flag_a = result;
        _flag_b = result;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        _flag_a = (input & 0x0000FF00U) << 8;
        _flag_b = 0x00100000U;
        _cf = 0U;
        _flag_k = FK_NARROW(FK_TEST, 16);
    }
    g_eax = result;

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_edi = saved_edi;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_00419A0D: translate Win32 floating-point status bits back to CRT flags. */
void sub_00419A0D(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t input = 0U, result = 0U;

    RECOMP_ENTER(UINT32_C(0x00419A0D));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        input = MEM32(entry_esp + 4U);
        g_ebx = input;

        if ((input & 0x10U) != 0U) result |= 0x01U;
        if ((input & 0x08U) != 0U) result |= 0x04U;
        if ((input & 0x04U) != 0U) result |= 0x08U;
        if ((input & 0x02U) != 0U) result |= 0x10U;
        if ((input & 0x01U) != 0U) result |= 0x20U;
        if ((input & 0x00080000U) != 0U) result |= 0x02U;

        switch (input & 0x0300U) {
        case 0x0100U: result |= 0x00000400U; break;
        case 0x0200U: result |= 0x00000800U; break;
        case 0x0300U: result |= 0x00000C00U; break;
        default: break;
        }

        if ((input & 0x00030000U) == 0U)
            result |= 0x00000300U;
        else if ((input & 0x00030000U) == 0x00010000U)
            result |= 0x00000200U;

        g_ecx = input & 0x00030000U;
        g_edx = 0x00000300U;
    }

    if ((input & 0x00040000U) != 0U) {
        result |= 0x00001000U;
        _flag_a = (result & 0x0000FF00U) << 8;
        _flag_b = _flag_a;
        _cf = 0U;
        _flag_k = FK_NARROW(FK_TEST, 16);
    } else {
        _flag_a = input;
        _flag_b = 0x00040000U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_00419D01: copy exactly three DWORDs in forward order. */
void sub_00419D01(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t destination = 0U, source = 0U;

    RECOMP_ENTER(UINT32_C(0x00419D01));
    mach_enter();

    g_eax = 0U;
    if (stack_range(entry_esp, 12U)) {
        destination = MEM32(entry_esp + 4U);
        source = MEM32(entry_esp + 8U);
        if (stack_range(destination, 12U) && stack_range(source, 12U)) {
            g_ecx = destination - source;
            for (uint32_t offset = 0U; offset < 12U; offset += 4U) {
                const uint32_t value = MEM32(source + offset);
                g_esi = value;
                MEM32(destination + offset) = value;
            }
            g_eax = source + 12U;
            g_edx = 0U;
            _flag_a = 1U;
            _flag_b = 1U;
            _cf = 0U;
            _flag_k = FK_DEC;
        }
    }

    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_00419D1C: clear exactly three DWORDs and return zero. */
void sub_00419D1C(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00419D1C));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t destination = MEM32(entry_esp + 4U);
        if (stack_range(destination, 12U))
            memset(hle_ptr(destination), 0, 12U);
    }

    g_eax = 0U;
    g_edi = saved_edi;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_00419D28: return one only when all three DWORDs are zero. */
void sub_00419D28(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U, count = 0U;

    RECOMP_ENTER(UINT32_C(0x00419D28));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t source = MEM32(entry_esp + 4U);
        if (stack_range(source, 12U)) {
            while (count < 3U && MEM32(source + count * 4U) == 0U)
                ++count;
            if (count == 3U) {
                result = 1U;
                _flag_a = 3U;
                _flag_b = 3U;
                _cf = 0U;
                _flag_k = FK_CMP;
            } else {
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        }
    }

    g_eax = result;
    g_ecx = count;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00419D43: shift a three-DWORD bitmap window by a signed bit offset.
 * The bit shift is performed first; the quotient then moves the three-word
 * window, copying from low to high addresses in the original descending
 * destination order, or clearing it when the whole-word shift exceeds two.
 */
void sub_00419D43(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = 0U;
    uint32_t edx_result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419D43));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t bitmap = MEM32(entry_esp + 4U);
        const int32_t bit_offset = (int32_t)MEM32(entry_esp + 8U);
        const int32_t word_offset = bit_offset / 32;
        const int32_t bit_remainder = bit_offset % 32;
        const uint32_t shift = (uint32_t)bit_remainder & 31U;
        const uint32_t carry_shift = (32U - shift) & 31U;
        const int64_t source_low_index = -(int64_t)word_offset;
        const int64_t source_high_index = 2 - (int64_t)word_offset;
        const int64_t source_start =
            (int64_t)bitmap + source_low_index * 4;
        const int64_t source_bytes =
            (source_high_index - source_low_index + 1) * 4;
        const int source_span_valid =
            word_offset > 2 ||
            (source_start > 0 && source_start <= UINT32_MAX &&
             source_bytes > 0 && source_bytes <= UINT32_MAX &&
             source_start + source_bytes <= INT64_C(0x100000000) &&
             stack_range((uint32_t)source_start, (uint32_t)source_bytes));

        if (stack_range(bitmap, 12U) && source_span_valid) {
            const uint32_t low_mask = ~(UINT32_MAX << shift);
            uint32_t carry_in = 0U;

            edx_result = (uint32_t)bit_remainder;

            for (uint32_t index = 0U; index < 3U; ++index) {
                const uint32_t address = bitmap + index * 4U;
                const uint32_t old_word = MEM32(address);
                const uint32_t low_bits = old_word & low_mask;
                const uint32_t shifted =
                    (old_word >> shift) | carry_in;
                const uint32_t next_carry =
                    low_bits << carry_shift;

                MEM32(address) = shifted;
                MEM32(entry_esp + 8U) = next_carry;
                carry_in = next_carry;
            }

            for (int32_t destination = 2; destination >= 0; --destination) {
                const uint32_t destination_address =
                    bitmap + (uint32_t)destination * 4U;

                if (word_offset > 2) {
                    MEM32(destination_address) = 0U;
                    result = bitmap;
                } else {
                    const int64_t source_address =
                        (int64_t)bitmap +
                        ((int64_t)destination - word_offset) * 4;
                    const uint32_t value = MEM32((uint32_t)source_address);
                    MEM32(destination_address) = value;
                    result = value;
                    edx_result = bitmap;
                }
            }

            /* The final instruction is SUB ECX,4 from an initial ECX of 0. */
            g_ecx = UINT32_C(0xFFFFFFFC);
            _flag_a = 0U;
            _flag_b = 4U;
            _cf = 1U;
            _flag_k = FK_CMP;
        }
    }

    g_eax = result;
    g_edx = edx_result;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_esp = entry_esp + 4U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* Existing bitmap search continuation follows the shared helper. */

typedef void (*spinwin_bitmap_guest_routine)(void);

/*
 * Invoke an existing guest routine from a readable HLE while preserving the
 * caller's simulated stack. The target is cdecl and removes only its return
 * address; the caller then discards its arguments.
 */
static uint32_t spinwin_bitmap_call1(spinwin_bitmap_guest_routine routine,
                                     uint32_t argument,
                                     uint32_t return_address)
{
    const uint32_t caller_esp = g_esp;
    uint32_t call_esp;

    if (routine == 0 || caller_esp < 8U)
        return 0U;

    call_esp = caller_esp - 8U;
    if (!stack_range(call_esp, 8U))
        return 0U;

    MEM32(call_esp) = return_address;
    MEM32(call_esp + 4U) = argument;
    g_esp = call_esp;
    routine();

    {
        const uint32_t result = g_eax;
        g_esp = caller_esp;
        return result;
    }
}

static uint32_t spinwin_bitmap_call_lifted2(uint32_t first_argument,
                                            uint32_t second_argument)
{
    const uint32_t arguments[2] = {
        first_argument, second_argument
    };
    return hle_call_guest(UINT32_C(0x00419C75), 2, arguments);
}

static uint32_t spinwin_bitmap_call2(spinwin_bitmap_guest_routine routine,
                                     uint32_t first_argument,
                                     uint32_t second_argument,
                                     uint32_t return_address)
{
    const uint32_t caller_esp = g_esp;
    uint32_t call_esp;

    if (routine == 0 || caller_esp < 12U)
        return 0U;

    call_esp = caller_esp - 12U;
    if (!stack_range(call_esp, 12U))
        return 0U;

    MEM32(call_esp) = return_address;
    MEM32(call_esp + 4U) = first_argument;
    MEM32(call_esp + 8U) = second_argument;
    g_esp = call_esp;
    routine();

    {
        const uint32_t result = g_eax;
        g_esp = caller_esp;
        return result;
    }
}

/*
 * sub_00419DD0: convert a packed descriptor and its three-DWORD bitmap state
 * into the caller's 32- or 64-bit region mask.
 */
void sub_00419DD0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = 0U;
    uint32_t output_mask = 0U;
    uint32_t output_ecx = 0U;
    uint32_t output_edx = 0U;
    uint32_t output_width = 0U;
    uint32_t output_pointer = 0U;
    uint32_t descriptor = 0U;
    uint32_t region = 0U;
    uint32_t bitmap = 0U;
    uint32_t saved_second_word = 0U;
    uint32_t flags = 0U;
    uint32_t count_offset = 0U;
    uint32_t base_coordinate = 0U;
    uint32_t upper_coordinate = 0U;
    uint32_t base_shift = 0U;
    uint32_t first_search_result = 0U;
    uint32_t high_flag = 0U;
    uint32_t frame_ebp = 0U;
    uint32_t frame_esp = 0U;
    uint32_t local_copy = 0U;
    uint32_t sign_mask = 0U;
    int32_t coordinate = 0;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x00419DD0));
    mach_enter();

    if (stack_range(entry_esp, 16U) && entry_esp >= 0x28U &&
        stack_range(entry_esp - 0x28U, 0x28U)) {
        descriptor = MEM32(entry_esp + 4U);
        output_pointer = MEM32(entry_esp + 8U);
        region = MEM32(entry_esp + 12U);

        if (stack_range(descriptor, 12U) && stack_range(region, 0x18U)) {
            flags = (uint32_t)MEM16(descriptor + 0x0AU);
            high_flag = flags & 0x8000U;
            coordinate =
                (int32_t)(flags & 0x7FFFU) - INT32_C(0x3FFF);
            count_offset = MEM32(region + 0x0CU);
            base_coordinate = MEM32(region + 0x08U);
            upper_coordinate = MEM32(region + 0x04U) - base_coordinate;
            output_width = MEM32(region + 0x10U);
            base_shift = MEM32(region + 0x14U);

            frame_ebp = entry_esp - 4U;
            frame_esp = entry_esp - 0x28U;
            bitmap = frame_ebp - 0x0CU;
            local_copy = frame_ebp - 0x18U;

            /*
             * The three-DWORD local bitmap is assembled from unaligned
             * descriptor fields at +6, +2, and WORD[0] shifted left 16.
             */
            MEM32(bitmap) = MEM32(descriptor + 0x06U);
            MEM32(bitmap + 4U) = MEM32(descriptor + 0x02U);
            MEM32(bitmap + 8U) =
                (uint32_t)MEM16(descriptor) << 16U;
            saved_second_word = MEM32(bitmap + 4U);

            g_ebp = frame_ebp;
            g_esp = frame_esp;

            if ((flags & 0x7FFFU) == 0x3FFFU) {
                /*
                 * Zero-format descriptors return 0 when the three words are
                 * already empty; otherwise clear them and return 2.
                 */
                first_search_result =
                    spinwin_bitmap_call1(sub_00419D28, bitmap,
                                         UINT32_C(0x00419E22));
                if (first_search_result != 0U) {
                    result = 0U;
                } else {
                    (void)spinwin_bitmap_call1(sub_00419D1C, bitmap,
                                                UINT32_C(0x00419E34));
                    result = 2U;
                }
            } else {
                /* Save the input words before the bitmap scan changes them. */
                (void)spinwin_bitmap_call2(sub_00419D01, local_copy, bitmap,
                                            UINT32_C(0x00419E4A));
                first_search_result =
                    spinwin_bitmap_call_lifted2(bitmap, base_coordinate);
                if (first_search_result != 0U)
                    ++coordinate;

                if (coordinate < (int32_t)upper_coordinate) {
                    (void)spinwin_bitmap_call1(sub_00419D1C, bitmap,
                                                UINT32_C(0x00419E73));
                    output_mask = 0U;
                    result = 2U;
                } else if (coordinate <= (int32_t)first_search_result) {
                    const uint32_t shift =
                        (uint32_t)((int32_t)first_search_result -
                                   coordinate);
                    (void)spinwin_bitmap_call2(sub_00419D01, local_copy,
                                                bitmap,
                                                UINT32_C(0x00419E8B));
                    (void)spinwin_bitmap_call2(sub_00419D43, bitmap, shift,
                                                UINT32_C(0x00419E95));
                    (void)spinwin_bitmap_call_lifted2(bitmap, base_coordinate);
                    (void)spinwin_bitmap_call2(sub_00419D43, bitmap,
                                                count_offset + 1U,
                                                UINT32_C(0x00419EAF));
                    output_mask = shift;
                    result = 2U;
                } else if (coordinate < (int32_t)MEM32(region)) {
                    /* Coordinate precedes the region: keep the high bit clear. */
                    MEM8(bitmap + 3U) &= 0x7FU;
                    output_mask = base_shift + (uint32_t)coordinate;
                    (void)spinwin_bitmap_call2(sub_00419D43, bitmap,
                                                output_mask,
                                                UINT32_C(0x00419EFA));
                    result = 0U;
                } else {
                    /* Coordinate follows the region: mark its high edge. */
                    (void)spinwin_bitmap_call1(sub_00419D1C, bitmap,
                                                UINT32_C(0x00419EC6));
                    MEM8(bitmap + 3U) |= 0x80U;
                    (void)spinwin_bitmap_call2(sub_00419D43, bitmap,
                                                count_offset,
                                                UINT32_C(0x00419ED6));
                    output_mask = base_shift + MEM32(region);
                    result = 1U;
                }
            }

            sign_mask =
                high_flag != 0U ? UINT32_C(0x80000000) : 0U;
            output_mask =
                (output_mask << ((31U - count_offset) & 31U)) |
                sign_mask | MEM32(bitmap);

            if (output_width == 0x40U) {
                if (stack_range(output_pointer, 8U)) {
                    MEM32(output_pointer) = saved_second_word;
                    MEM32(output_pointer + 4U) = output_mask;
                    output_ecx = output_pointer;
                    output_edx = saved_second_word;
                }
                _flag_a = output_width;
                _flag_b = 0x40U;
                _cf = (uint32_t)(output_width < 0x40U);
                _flag_k = FK_CMP;
            } else {
                if (output_width == 0x20U &&
                    stack_range(output_pointer, 4U)) {
                    MEM32(output_pointer) = output_mask;
                    output_ecx = output_pointer;
                } else {
                    output_ecx = sign_mask;
                }
                _flag_a = output_width;
                _flag_b = 0x20U;
                _cf = (uint32_t)(output_width < 0x20U);
                _flag_k = FK_CMP;
            }
        }
    }

    g_eax = result;
    g_ecx = output_ecx;
    if (output_width == 0x40U)
        g_edx = output_edx;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* Return the byte count, including NUL, for a bounded guest C string. */


/* Return the byte count, including NUL, for a bounded guest C string. */
static int spinwin_guest_c_string_length(uint32_t address, uint32_t *byte_count)
{
    uint64_t cursor = address;
    uint64_t length = 0U;

    if (address == 0U || byte_count == NULL)
        return 0;

    for (;;) {
        if (cursor > UINT32_MAX ||
            !stack_range((uint32_t)cursor, 1U))
            return 0;

        if (MEM8((uint32_t)cursor) == 0U) {
            if (length >= UINT32_MAX)
                return 0;
            *byte_count = (uint32_t)(length + 1U);
            return 1;
        }

        ++cursor;
        ++length;
    }
}

/* sub_00419E37: finish the packed bitmap mask in the inherited frame. */
void sub_00419E37(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame = g_ebp;
    uint32_t status = 0U;
    uint32_t saved_edi = 0U, saved_esi = 0U, saved_ebx = 0U;
    uint32_t region = g_edi;
    uint32_t width = 0U, output = 0U, count_offset = 0U;
    uint32_t shift = 0U, sign_mask = 0U, mask = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419E37));
    mach_enter();

    /*
     * Entry ESP points at the mode/status pushed by the preceding branch.
     * POP EAX exposes the saved EDI/ESI/EBX slots, followed by the shared
     * LEAVE/RET epilogue rooted at EBP.
     */
    if (stack_range(entry_esp, 16U) &&
        frame >= 0x0CU &&
        stack_range(frame - 0x0CU, 0x18U) &&
        stack_range(frame, 0x10U)) {
        status = MEM32(entry_esp);
        saved_edi = MEM32(entry_esp + 4U);
        saved_esi = MEM32(entry_esp + 8U);
        saved_ebx = MEM32(entry_esp + 12U);
        output = MEM32(frame + 0x0CU);

        if (stack_range(region, 0x14U)) {
            count_offset = MEM32(region + 0x0CU);
            width = MEM32(region + 0x10U);
            shift = (UINT32_C(0x1F) - count_offset) & 31U;

            /* SHL ESI,CL; NEG/SBB converts the saved high flag to bit 31. */
            mask = g_esi << shift;
            sign_mask = MEM32(frame + 8U) != 0U
                ? UINT32_C(0x80000000) : 0U;
            mask |= sign_mask;
            mask |= MEM32(frame - 0x0CU);

            if (width == 0x40U) {
                if (stack_range(output, 8U)) {
                    MEM32(output + 4U) = mask;
                    g_edx = MEM32(frame - 8U);
                    MEM32(output) = g_edx;
                    g_ecx = output;
                }
                _flag_a = width;
                _flag_b = 0x40U;
                _cf = (uint32_t)(width < 0x40U);
                _flag_k = FK_CMP;
            } else {
                if (width == 0x20U && stack_range(output, 4U)) {
                    MEM32(output) = mask;
                    g_ecx = output;
                } else {
                    g_ecx = sign_mask;
                }
                _flag_a = width;
                _flag_b = 0x20U;
                _cf = (uint32_t)(width < 0x20U);
                _flag_k = FK_CMP;
            }
        }

        g_eax = status;
        g_edi = saved_edi;
        g_esi = saved_esi;
        g_ebx = saved_ebx;
        g_ebp = MEM32(frame);
        g_esp = frame + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00419EFE: complete the bitmap mask using the inherited converter frame.
 * Unlike 0x00419E37, this entry is reached after the status word has already
 * been popped, so ESP points directly at the saved EDI/ESI/EBX slots.
 */
void sub_00419EFE(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame = g_ebp;
    const uint32_t region = g_edi;
    uint32_t width = 0U, output = 0U, shift = 0U;
    uint32_t sign_mask = 0U, mask = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419EFE));
    mach_enter();

    /*
     * The preceding bitmap converter left the three saved-register slots at
     * ESP, and its locals/arguments at fixed offsets from EBP. This block is
     * a continuation, not a fresh cdecl call with ordinary arguments.
     */
    if (stack_range(entry_esp, 12U) &&
        frame >= 0x0CU &&
        stack_range(frame - 0x0CU, 8U) &&
        stack_range(frame, 0x10U) &&
        stack_range(region, 0x14U)) {
        const uint32_t saved_edi = MEM32(entry_esp);
        const uint32_t saved_esi = MEM32(entry_esp + 4U);
        const uint32_t saved_ebx = MEM32(entry_esp + 8U);

        width = MEM32(region + 0x10U);
        shift = (UINT32_C(0x1F) - MEM32(region + 0x0CU)) & 31U;
        output = MEM32(frame + 0x0CU);

        /* SHL ESI,CL; NEG/SBB turns a nonzero high-edge slot into bit 31. */
        mask = (g_esi << shift);
        sign_mask = MEM32(frame + 8U) != 0U
            ? UINT32_C(0x80000000) : 0U;
        mask |= sign_mask;
        mask |= MEM32(frame - 0x0CU);

        if (width == 0x40U) {
            if (stack_range(output, 8U)) {
                const uint32_t low_word = MEM32(frame - 8U);
                MEM32(output + 4U) = mask;
                MEM32(output) = low_word;
                g_edx = low_word;
                g_ecx = output;
            }
            _flag_a = width;
            _flag_b = 0x40U;
            _cf = (uint32_t)(width < 0x40U);
            _flag_k = FK_CMP;
        } else {
            if (width == 0x20U && stack_range(output, 4U)) {
                MEM32(output) = mask;
                g_ecx = output;
            } else {
                g_ecx = sign_mask;
            }
            _flag_a = width;
            _flag_b = 0x20U;
            _cf = (uint32_t)(width < 0x20U);
            _flag_k = FK_CMP;
        }

        /* The common tail pops the saved registers, then executes LEAVE/RET. */
        g_edi = saved_edi;
        g_esi = saved_esi;
        g_ebx = saved_ebx;
        g_ebp = MEM32(frame);
        g_esp = frame + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00419E35: seed status 2, then enter the shared mask-builder tail.
 *
 * The original entry is PUSH 2 / POP EAX / JMP 0x00419EFE. The destination
 * consumes the parent converter's saved-register slots and frame directly;
 * this shim must not create a new frame or alter ESP before delegating.
 */
void sub_00419E35(void)
{
    g_eax = UINT32_C(2);
    sub_00419EFE();
}

/* sub_00419F37: restore the descriptor converter's saved registers and frame. */
void sub_00419F37(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419F37));
    mach_enter();

    if (stack_range(entry_esp, 12U) && stack_range(g_ebp, 8U)) {
        const uint32_t frame = g_ebp;
        g_edi = MEM32(entry_esp);
        g_esi = MEM32(entry_esp + 4U);
        g_ebx = MEM32(entry_esp + 8U);
        g_ebp = MEM32(frame);
        g_esp = frame + 8U;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_00419FD0: forward-copy a NUL-terminated string; return destination. */
void sub_00419FD0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x00419FD0));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t destination = MEM32(entry_esp + 4U);
        const uint32_t source = MEM32(entry_esp + 8U);
        uint32_t byte_count = 0U;

        if (spinwin_guest_c_string_length(source, &byte_count) &&
            stack_range(source, byte_count) &&
            stack_range(destination, byte_count)) {
            for (uint32_t i = 0U; i < byte_count; ++i) {
                const uint8_t value = MEM8(source + i);
                MEM8(destination + i) = value;
                g_edx = value;
            }
            g_ecx = source + byte_count;
            result = destination;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = result;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00419FE0: append a NUL-terminated string; return destination. */
void sub_00419FE0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x00419FE0));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t destination = MEM32(entry_esp + 4U);
        const uint32_t source = MEM32(entry_esp + 8U);
        uint32_t destination_bytes = 0U;
        uint32_t source_bytes = 0U;

        if (spinwin_guest_c_string_length(destination, &destination_bytes) &&
            spinwin_guest_c_string_length(source, &source_bytes)) {
            const uint64_t append_offset = (uint64_t)destination_bytes - 1U;
            const uint64_t total_bytes = append_offset + source_bytes;
            if (total_bytes <= UINT32_MAX &&
                (uint64_t)destination + total_bytes <= UINT64_C(0x100000000) &&
                stack_range(source, source_bytes) &&
                stack_range(destination, (uint32_t)total_bytes)) {
                const uint32_t append_at =
                    destination + (uint32_t)append_offset;
                for (uint32_t i = 0U; i < source_bytes; ++i) {
                    const uint8_t value = MEM8(source + i);
                    MEM8(append_at + i) = value;
                    g_edx = value;
                }
                g_ecx = source + source_bytes;
                result = destination;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        }
    }

    g_eax = result;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A041: align the source, then copy DWORDs through the NUL byte. */
void sub_0041A041(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t saved_edi = 0U;
    uint32_t destination = 0U;
    uint32_t source = 0U;
    uint32_t output = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int frame_valid = 0;
    int valid = 0;
    int complete = 0;

    RECOMP_ENTER(UINT32_C(0x0041A041));
    mach_enter();

    /*
     * This entry starts after the caller has saved EDI. Its stack is:
     * saved EDI, return address, destination, source.
     */
    frame_valid = stack_range(entry_esp, 16U);
    if (frame_valid) {
        saved_edi = MEM32(entry_esp);
        destination = MEM32(entry_esp + 8U);
        source = MEM32(entry_esp + 12U);
        output = g_edi;
        valid = stack_range(source, 1U) && stack_range(output, 1U);
    } else {
        saved_edi = g_edi;
    }

    _flag_a = source;
    _flag_b = 3U;
    _cf = 0U;
    _flag_k = FK_TEST;

    while (valid && !complete) {
        if ((source & 3U) != 0U) {
            uint8_t byte;

            if (!stack_range(source, 1U) ||
                !stack_range(output, 1U)) {
                valid = 0;
                break;
            }

            byte = MEM8(source);
            g_edx = (g_edx & UINT32_C(0xFFFFFF00)) | byte;
            source++;
            _flag_a = (uint32_t)byte << 24U;
            _flag_b = (uint32_t)byte << 24U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);

            if (byte == 0U) {
                MEM8(output) = 0U;
                complete = 1;
            } else {
                MEM8(output) = byte;
                output++;
                _flag_a = source;
                _flag_b = 3U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
            continue;
        }

        if (!stack_range(source, 4U)) {
            valid = 0;
            break;
        }

        {
            const uint32_t word = MEM32(source);
            const uint32_t sum = UINT32_C(0x7EFEFEFF) + word;
            const uint32_t detector = ((~word) ^ sum) &
                                      UINT32_C(0x81010100);

            g_eax = detector;
            g_edx = word;
            source += 4U;

            if (detector == 0U) {
                if (!stack_range(output, 4U)) {
                    valid = 0;
                    break;
                }
                MEM32(output) = word;
                output += 4U;
                continue;
            }

            if ((word & UINT32_C(0x000000FF)) == 0U) {
                if (!stack_range(output, 1U)) {
                    valid = 0;
                    break;
                }
                MEM8(output) = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                complete = 1;
                continue;
            }

            if ((word & UINT32_C(0x0000FF00)) == 0U) {
                if (!stack_range(output, 2U)) {
                    valid = 0;
                    break;
                }
                MEM16(output) = (uint16_t)word;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                complete = 1;
                continue;
            }

            if ((word & UINT32_C(0x00FF0000)) == 0U) {
                if (!stack_range(output, 3U)) {
                    valid = 0;
                    break;
                }
                MEM16(output) = (uint16_t)word;
                MEM8(output + 2U) = 0U;
                _flag_a = word;
                _flag_b = UINT32_C(0x00FF0000);
                _cf = 0U;
                _flag_k = FK_TEST;
                complete = 1;
                continue;
            }

            if ((word & UINT32_C(0xFF000000)) == 0U) {
                if (!stack_range(output, 4U)) {
                    valid = 0;
                    break;
                }
                MEM32(output) = word;
                _flag_a = word;
                _flag_b = UINT32_C(0xFF000000);
                _cf = 0U;
                _flag_k = FK_TEST;
                complete = 1;
                continue;
            }

            /* The arithmetic detector can report a nonzero false positive. */
            if (!stack_range(output, 4U)) {
                valid = 0;
                break;
            }
            MEM32(output) = word;
            output += 4U;
        }
    }

    g_eax = valid && complete ? destination : 0U;
    g_ecx = source;
    g_edi = saved_edi;
    mach_leave();
    g_esp = frame_valid ? entry_esp + 8U : entry_esp;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A061: copy a pending DWORD, then scan aligned source words. */
void sub_0041A061(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = stack_range(entry_esp, 4U)
        ? MEM32(entry_esp) : g_edi;
    const uint32_t destination = stack_range(entry_esp, 12U)
        ? MEM32(entry_esp + 8U) : 0U;
    uint32_t output = g_edi;
    uint32_t source = g_ecx;
    uint32_t word = g_edx;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int frame_valid = stack_range(entry_esp, 16U);
    int valid = frame_valid && stack_range(output, 4U) &&
                stack_range(source, 4U);
    int complete = 0;

    RECOMP_ENTER(UINT32_C(0x0041A061));
    mach_enter();

    while (valid && !complete) {
        /* Entry and every detector-success path begin by storing EDX. */
        if (!stack_range(output, 4U)) {
            valid = 0;
            break;
        }
        MEM32(output) = word;
        output += 4U;

        if (!stack_range(source, 4U)) {
            valid = 0;
            break;
        }

        word = MEM32(source);
        source += 4U;
        g_edx = word;
        {
            const uint32_t sum = UINT32_C(0x7EFEFEFF) +
                                 (uint32_t)word;
            const uint32_t detector = ((~word) ^ sum) &
                                      UINT32_C(0x81010100);
            g_eax = detector;

            if (detector == 0U) {
                /* The next pass stores this word before reading another. */
                continue;
            }
        }

        if ((word & UINT32_C(0x000000FF)) == 0U) {
            if (!stack_range(output, 1U)) {
                valid = 0;
                break;
            }
            MEM8(output) = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);
            complete = 1;
        } else if ((word & UINT32_C(0x0000FF00)) == 0U) {
            if (!stack_range(output, 2U)) {
                valid = 0;
                break;
            }
            MEM16(output) = (uint16_t)word;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);
            complete = 1;
        } else if ((word & UINT32_C(0x00FF0000)) == 0U) {
            if (!stack_range(output, 3U)) {
                valid = 0;
                break;
            }
            MEM16(output) = (uint16_t)word;
            MEM8(output + 2U) = 0U;
            _flag_a = word;
            _flag_b = UINT32_C(0x00FF0000);
            _cf = 0U;
            _flag_k = FK_TEST;
            complete = 1;
        } else if ((word & UINT32_C(0xFF000000)) == 0U) {
            if (!stack_range(output, 4U)) {
                valid = 0;
                break;
            }
            MEM32(output) = word;
            _flag_a = word;
            _flag_b = UINT32_C(0xFF000000);
            _cf = 0U;
            _flag_k = FK_TEST;
            complete = 1;
        } else {
            /* False positive from the arithmetic detector; copy and continue. */
            continue;
        }
    }

    g_eax = valid && complete ? destination : 0U;
    g_ecx = source;
    g_edx = word;
    g_edi = saved_edi;
    mach_leave();
    g_esp = frame_valid ? entry_esp + 8U : entry_esp;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A066: scan aligned source DWORDs before the first destination write. */
void sub_0041A066(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = stack_range(entry_esp, 4U)
        ? MEM32(entry_esp) : g_edi;
    const uint32_t destination = stack_range(entry_esp, 12U)
        ? MEM32(entry_esp + 8U) : 0U;
    uint32_t output = g_edi;
    uint32_t source = g_ecx;
    uint32_t word = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int frame_valid = stack_range(entry_esp, 16U);
    int valid = frame_valid && stack_range(output, 1U) &&
                stack_range(source, 4U);
    int complete = 0;

    RECOMP_ENTER(UINT32_C(0x0041A066));
    mach_enter();

    while (valid && !complete) {
        uint32_t detector;
        uint32_t sum;

        if (!stack_range(source, 4U)) {
            valid = 0;
            break;
        }

        word = MEM32(source);
        source += 4U;
        g_edx = word;

        sum = UINT32_C(0x7EFEFEFF) + word;
        detector = ((~word) ^ sum) & UINT32_C(0x81010100);
        g_eax = detector;

        if (detector != 0U) {
            /* The bit test is only a candidate test; verify bytes in order. */
            if ((word & UINT32_C(0x000000FF)) == 0U) {
                if (!stack_range(output, 1U)) {
                    valid = 0;
                    break;
                }
                MEM8(output) = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                complete = 1;
                continue;
            }

            if ((word & UINT32_C(0x0000FF00)) == 0U) {
                if (!stack_range(output, 2U)) {
                    valid = 0;
                    break;
                }
                MEM16(output) = (uint16_t)word;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                complete = 1;
                continue;
            }

            if ((word & UINT32_C(0x00FF0000)) == 0U) {
                if (!stack_range(output, 3U)) {
                    valid = 0;
                    break;
                }
                MEM16(output) = (uint16_t)word;
                MEM8(output + 2U) = 0U;
                _flag_a = word;
                _flag_b = UINT32_C(0x00FF0000);
                _cf = 0U;
                _flag_k = FK_TEST;
                complete = 1;
                continue;
            }

            if ((word & UINT32_C(0xFF000000)) == 0U) {
                if (!stack_range(output, 4U)) {
                    valid = 0;
                    break;
                }
                MEM32(output) = word;
                _flag_a = word;
                _flag_b = UINT32_C(0xFF000000);
                _cf = 0U;
                _flag_k = FK_TEST;
                complete = 1;
                continue;
            }

            /* A false-positive detector candidate falls through to a full copy. */
            _flag_a = word;
            _flag_b = UINT32_C(0xFF000000);
            _cf = 0U;
            _flag_k = FK_TEST;
        }

        if (!stack_range(output, 4U)) {
            valid = 0;
            break;
        }
        MEM32(output) = word;
        output += 4U;
    }

    g_eax = valid && complete ? destination : 0U;
    g_ecx = source;
    g_edx = word;
    g_edi = saved_edi;
    mach_leave();
    g_esp = frame_valid ? entry_esp + 8U : entry_esp;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A251: initialize the shared CRT state with mode 2. */
void sub_0041A251(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t mode = 2U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041A251));
    mach_enter();

    g_eax = hle_call_guest(UINT32_C(0x0041535A), 1, &mode);
    RECOMP_FLAGS_IN();
    g_ecx = mode;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A25A: initialize a stream descriptor and its 0x1000-byte buffer. */
void sub_0041A25A(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t allocation_size = UINT32_C(0x1000);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041A25A));
    mach_enter();

    if (stack_range(UINT32_C(0x009189B0), 4U))
        MEM32(UINT32_C(0x009189B0))++;

    if (stack_range(entry_esp, 8U)) {
        const uint32_t descriptor = MEM32(entry_esp + 4U);
        if (stack_range(descriptor, 0x1CU)) {
            const uint32_t buffer =
                hle_call_guest(UINT32_C(0x00414FF2), 1, &allocation_size);
            RECOMP_FLAGS_IN();

            if (buffer != 0U) {
                MEM32(descriptor + 8U) = buffer;
                MEM32(descriptor + 0x0CU) |= 8U;
                MEM32(descriptor + 0x18U) = UINT32_C(0x1000);
            } else {
                MEM32(descriptor + 0x0CU) |= 4U;
                MEM32(descriptor + 8U) = descriptor + 0x14U;
                MEM32(descriptor + 0x18U) = 2U;
            }

            MEM32(descriptor + 4U) = 0U;
            MEM32(descriptor) = MEM32(descriptor + 8U);
            g_ecx = descriptor;
            g_eax = MEM32(descriptor);
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            g_eax = 0U;
        }
    } else {
        g_eax = 0U;
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A369: finish allocator cleanup, then enter the optional page sweep. */
void sub_0041A369(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041A369));
    mach_enter();

    g_eax = hle_call_guest(UINT32_C(0x00416416), 0, NULL);
    RECOMP_FLAGS_IN();

    if (stack_range(UINT32_C(0x00918840), 1U)) {
        const uint32_t cleanup_pending = MEM8(UINT32_C(0x00918840));
        _flag_a = cleanup_pending;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;
        if (cleanup_pending != 0U) {
            g_eax = hle_call_guest(UINT32_C(0x0041BDDB), 0, NULL);
            RECOMP_FLAGS_IN();
        }
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A4D5: map a CRT errno through the executable's fixed 45-entry table. */
void sub_0041A4D5(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t table = UINT32_C(0x00425480);
    const uint32_t table_end = UINT32_C(0x004255E8);
    const uint32_t entry_count = 45U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = table_end;
    uint32_t index = 0U;

    RECOMP_ENTER(UINT32_C(0x0041A4D5));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t code = MEM32(entry_esp + 4U);
        g_ecx = code;
        if (stack_range(UINT32_C(0x00918804), 4U))
            MEM32(UINT32_C(0x00918804)) = code;

        if (stack_range(table, entry_count * 8U)) {
            for (index = 0U; index < entry_count; ++index) {
                const uint32_t entry = table + index * 8U;
                const uint32_t key = MEM32(entry);
                _flag_a = code;
                _flag_b = key;
                _cf = (uint32_t)(code < key);
                _flag_k = FK_CMP;
                if (code == key) {
                    result = MEM32(entry + 4U);
                    if (stack_range(UINT32_C(0x00918800), 4U))
                        MEM32(UINT32_C(0x00918800)) = result;
                    break;
                }
            }
        }

        g_edx = index;
        if (index == entry_count) {
            if (code >= UINT32_C(0x13) && code <= UINT32_C(0x24)) {
                _flag_a = code;
                _flag_b = UINT32_C(0x24);
                _cf = (uint32_t)(code < UINT32_C(0x24));
                _flag_k = FK_CMP;
                if (stack_range(UINT32_C(0x00918800), 4U))
                    MEM32(UINT32_C(0x00918800)) = UINT32_C(0x0D);
            } else {
                _flag_a = code;
                _flag_b = UINT32_C(0xCA);
                _cf = (uint32_t)(code < UINT32_C(0xCA));
                _flag_k = FK_CMP;
                if (code >= UINT32_C(0xBC) && code <= UINT32_C(0xCA)) {
                    if (stack_range(UINT32_C(0x00918800), 4U))
                        MEM32(UINT32_C(0x00918800)) = 8U;
                } else {
                    if (stack_range(UINT32_C(0x00918800), 4U))
                        MEM32(UINT32_C(0x00918800)) = UINT32_C(0x16);
                }
            }
        }
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* Resolve the 8-byte allocator record for a page in the 32-page region table. */
static uint32_t spinwin_allocator_page_record(uint32_t page_index)
{
    const uint64_t table_entry =
        UINT64_C(0x00919C60) + (uint64_t)(page_index >> 5) * 4U;
    if (table_entry > UINT32_MAX ||
        !stack_range((uint32_t)table_entry, 4U))
        return 0U;

    const uint32_t region = MEM32((uint32_t)table_entry);
    const uint64_t record =
        (uint64_t)region + (uint64_t)(page_index & 31U) * 8U;
    if (region == 0U || record > UINT32_MAX ||
        !stack_range((uint32_t)record, 8U))
        return 0U;

    return (uint32_t)record;
}

/* sub_0041A29E: return the selected page record's 0x40 flag, or zero. */
void sub_0041A29E(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x0041A29E));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t page_index = MEM32(entry_esp + 4U);
        const uint32_t page_count = MEM32(UINT32_C(0x00919D60));
        _flag_a = page_index;
        _flag_b = page_count;
        _cf = (uint32_t)(page_index < page_count);
        _flag_k = FK_CMP;
        if (page_index < page_count) {
            const uint32_t record =
                spinwin_allocator_page_record(page_index);
            if (record != 0U) {
                const uint32_t flags = MEM8(record + 4U);
                result = flags & 0x40U;
                g_ecx = record;
                _flag_a = flags << 24;
                _flag_b = 0x40U << 24;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
            }
        }
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A6C2: return an allocated page's backing address or report error 9. */
void sub_0041A6C2(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;
    int found = 0;

    RECOMP_ENTER(UINT32_C(0x0041A6C2));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t page_index = MEM32(entry_esp + 4U);
        const uint32_t page_count = MEM32(UINT32_C(0x00919D60));
        _flag_a = page_index;
        _flag_b = page_count;
        _cf = (uint32_t)(page_index < page_count);
        _flag_k = FK_CMP;

        if (page_index < page_count) {
            const uint32_t record =
                spinwin_allocator_page_record(page_index);
            if (record != 0U) {
                const uint32_t flags = MEM8(record + 4U);
                g_ecx = record;
                _flag_a = flags << 24;
                _flag_b = 1U << 24;
                _cf = 0U;
                _flag_k = FK_NARROW(FK_TEST, 24);
                if ((flags & 1U) != 0U) {
                    result = MEM32(record);
                    found = 1;
                }
            }
        }
    }

    if (!found) {
        if (stack_range(UINT32_C(0x00918804), 4U))
            MEM32(UINT32_C(0x00918804)) = 0U;
        if (stack_range(UINT32_C(0x00918800), 4U))
            MEM32(UINT32_C(0x00918800)) = 9U;
        result = UINT32_MAX;
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/* sub_0041A2C4: initialize the allocator's region-pointer table and sentinels. */
void sub_0041A2C4(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t capacity = 0U, table = 0U, last_value = 0U;

    RECOMP_ENTER(UINT32_C(0x0041A2C4));
    mach_enter();
    if (stack_range(UINT32_C(0x00919C40), 4U))
        capacity = MEM32(UINT32_C(0x00919C40));
    _flag_a = capacity; _flag_b = capacity; _cf = 0U; _flag_k = FK_TEST;
    if (capacity == 0U) capacity = UINT32_C(0x200);
    else if (capacity < UINT32_C(0x14)) capacity = UINT32_C(0x14);
    if (stack_range(UINT32_C(0x00919C40), 4U))
        MEM32(UINT32_C(0x00919C40)) = capacity;

    {
        uint32_t args[2] = {capacity, 4U};
        table = hle_call_guest(UINT32_C(0x00415066), 2, args);
        RECOMP_FLAGS_IN();
        _flag_a = table; _flag_b = table; _cf = 0U; _flag_k = FK_TEST;
    }
    if (table == 0U) {
        capacity = UINT32_C(0x14);
        if (stack_range(UINT32_C(0x00919C40), 4U))
            MEM32(UINT32_C(0x00919C40)) = capacity;
        {
            uint32_t args[2] = {capacity, 4U};
            table = hle_call_guest(UINT32_C(0x00415066), 2, args);
            RECOMP_FLAGS_IN();
            _flag_a = table; _flag_b = table; _cf = 0U; _flag_k = FK_TEST;
        }
        if (table == 0U) {
            const uint32_t code = UINT32_C(0x1A);
            (void)hle_call_guest(UINT32_C(0x0041535A), 1, &code);
            RECOMP_FLAGS_IN();
        }
    }

    if (stack_range(UINT32_C(0x00918C28), 4U))
        MEM32(UINT32_C(0x00918C28)) = table;
    if (table != 0U && stack_range(table, 80U)) {
        for (uint32_t i = 0U; i < 20U; ++i)
            MEM32(table + i * 4U) =
                UINT32_C(0x00425200) + i * UINT32_C(0x20);
    }
    for (uint32_t i = 0U; i < 3U; ++i) {
        const uint32_t record = spinwin_allocator_page_record(i);
        if (record != 0U) {
            last_value = MEM32(record);
            _flag_a = last_value; _flag_b = UINT32_MAX;
            _cf = (uint32_t)(last_value < UINT32_MAX); _flag_k = FK_CMP;
            if (last_value == 0U || last_value == UINT32_MAX) {
                const uint32_t header = UINT32_C(0x00425210) +
                                        i * UINT32_C(0x20);
                if (stack_range(header, 4U)) MEM32(header) |= UINT32_MAX;
            }
        } else last_value = 0U;
    }
    g_eax = last_value;
    g_ecx = UINT32_C(0x00425270);
    g_edx = 3U;
    g_esi = saved_esi;
    _flag_a = UINT32_C(0x00425270);
    _flag_b = UINT32_C(0x00425270);
    _cf = 0U; _flag_k = FK_CMP;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* Dispatch an allocator callback through a relocated IAT slot. */
static uint32_t spinwin_allocator_iat_call(uint32_t slot,
                                           int argument_count,
                                           const uint32_t *arguments)
{
    if (!stack_range(slot, 4U)) return 0U;
    const uint32_t target = MEM32(slot);
    if (target == 0U) return 0U;
    return hle_call_guest(target, argument_count, arguments);
}

/* sub_0041A53C: find a free page record, allocating one region when needed. */
void sub_0041A53C(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx, saved_esi = g_esi, saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX, last_slot = UINT32_C(0x00919C60), last_end = 0U;

    RECOMP_ENTER(UINT32_C(0x0041A53C));
    mach_enter();
    for (uint32_t region_index = 0U; region_index < 64U; ++region_index) {
        const uint32_t slot = UINT32_C(0x00919C60) + region_index * 4U;
        if (!stack_range(slot, 4U)) break;
        const uint32_t region = MEM32(slot);
        last_slot = slot;
        _flag_a = region; _flag_b = region; _cf = 0U; _flag_k = FK_TEST;
        if (region == 0U) {
            const uint32_t bytes = UINT32_C(0x100);
            const uint32_t allocated =
                hle_call_guest(UINT32_C(0x00414FF2), 1, &bytes);
            RECOMP_FLAGS_IN();
            _flag_a = allocated; _flag_b = allocated; _cf = 0U; _flag_k = FK_TEST;
            if (allocated != 0U && stack_range(allocated, 0x100U)) {
                if (stack_range(UINT32_C(0x00919D60), 4U))
                    MEM32(UINT32_C(0x00919D60)) += UINT32_C(0x20);
                MEM32(slot) = allocated;
                for (uint32_t i = 0U; i < 32U; ++i) {
                    const uint32_t record = allocated + i * 8U;
                    MEM8(record + 4U) &= 0U;
                    MEM32(record) |= UINT32_MAX;
                    MEM8(record + 5U) = 0x0AU;
                }
                result = region_index * UINT32_C(0x20);
                last_end = allocated + UINT32_C(0x100);
            }
            break;
        }
        const uint64_t end = (uint64_t)region + UINT32_C(0x100);
        last_end = (uint32_t)end;
        if (end > UINT32_MAX || end <= region ||
            !stack_range(region, UINT32_C(0x100))) {
            last_slot = slot + 4U;
            continue;
        }
        for (uint32_t i = 0U; i < 32U; ++i) {
            const uint32_t record = region + i * 8U;
            const uint32_t flags = MEM8(record + 4U);
            _flag_a = flags << 24U; _flag_b = 1U << 24U;
            _cf = 0U; _flag_k = FK_NARROW(FK_TEST, 24);
            if ((flags & 1U) == 0U) {
                MEM32(record) |= UINT32_MAX;
                result = region_index * UINT32_C(0x20) + i;
                _flag_a = result; _flag_b = UINT32_MAX;
                _cf = (uint32_t)(result < UINT32_MAX); _flag_k = FK_CMP;
                goto allocator_region_done;
            }
        }
        last_slot = slot + 4U;
    }
allocator_region_done:
    g_eax = result;
    g_ecx = last_slot;
    g_edx = last_end;
    g_ebx = saved_ebx; g_esi = saved_esi; g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* The success XOR EAX,EAX clears the native zero/carry flag snapshots. */
/* sub_0041A5D1: write a value to a free page record and notify special pages. */
void sub_0041A5D1(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx, saved_esi = g_esi, saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;

    RECOMP_ENTER(UINT32_C(0x0041A5D1));
    mach_enter();
    if (stack_range(entry_esp, 12U)) {
        const uint32_t page_index = MEM32(entry_esp + 4U);
        const uint32_t value = MEM32(entry_esp + 8U);
        const uint32_t page_count = MEM32(UINT32_C(0x00919D60));
        _flag_a = page_index; _flag_b = page_count;
        _cf = (uint32_t)(page_index < page_count); _flag_k = FK_CMP;
        if (page_index < page_count) {
            const uint32_t record = spinwin_allocator_page_record(page_index);
            if (record != 0U && MEM32(record) == UINT32_MAX) {
                g_ecx = MEM32(UINT32_C(0x00919C60) +
                              (page_index >> 5U) * 4U);
                if (MEM32(UINT32_C(0x00424D14)) == 1U && page_index < 3U) {
                    const uint32_t args[2] = {
                        (uint32_t)(-10 - (int32_t)page_index), value
                    };
                    (void)spinwin_allocator_iat_call(UINT32_C(0x0041D058), 2, args);
                    RECOMP_FLAGS_IN();
                }
                MEM32(record) = value;
                result = 0U;
                _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
            }
        }
    }
    if (result == UINT32_MAX) {
        if (stack_range(UINT32_C(0x00918804), 4U))
            MEM32(UINT32_C(0x00918804)) = 0U;
        if (stack_range(UINT32_C(0x00918800), 4U))
            MEM32(UINT32_C(0x00918800)) = 9U;
        _flag_a = UINT32_MAX; _flag_b = UINT32_MAX; _cf = 0U; _flag_k = FK_TEST;
    }
    g_eax = result;
    g_ebx = saved_ebx; g_esi = saved_esi; g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A648: release a live page record and notify the special-page callback. */
void sub_0041A648(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi, saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;

    RECOMP_ENTER(UINT32_C(0x0041A648));
    mach_enter();
    if (stack_range(entry_esp, 8U)) {
        const uint32_t page_index = MEM32(entry_esp + 4U);
        const uint32_t page_count = MEM32(UINT32_C(0x00919D60));
        g_ecx = page_index;
        _flag_a = page_index; _flag_b = page_count;
        _cf = (uint32_t)(page_index < page_count); _flag_k = FK_CMP;
        if (page_index < page_count) {
            const uint32_t record = spinwin_allocator_page_record(page_index);
            if (record != 0U) {
                const uint32_t flags = MEM8(record + 4U);
                const uint32_t value = MEM32(record);
                _flag_a = flags << 24U; _flag_b = 1U << 24U;
                _cf = 0U; _flag_k = FK_NARROW(FK_TEST, 24);
                if ((flags & 1U) != 0U && value != UINT32_MAX) {
                    if (MEM32(UINT32_C(0x00424D14)) == 1U && page_index < 3U) {
                        const uint32_t args[2] = {
                            (uint32_t)(-10 - (int32_t)page_index), 0U
                        };
                        (void)spinwin_allocator_iat_call(UINT32_C(0x0041D058), 2, args);
                        RECOMP_FLAGS_IN();
                    }
                    MEM32(record) = UINT32_MAX;
                    result = 0U;
                    _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
                }
            }
        }
    }
    if (result == UINT32_MAX) {
        if (stack_range(UINT32_C(0x00918804), 4U))
            MEM32(UINT32_C(0x00918804)) = 0U;
        if (stack_range(UINT32_C(0x00918800), 4U))
            MEM32(UINT32_C(0x00918800)) = 9U;
        _flag_a = UINT32_MAX; _flag_b = UINT32_MAX; _cf = 0U; _flag_k = FK_TEST;
    }
    g_eax = result;
    g_esi = saved_esi; g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A6FF: register a live page, then try the fallback callback. */
void sub_0041A6FF(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;

    RECOMP_ENTER(UINT32_C(0x0041A6FF));
    mach_enter();
    if (stack_range(entry_esp, 8U)) {
        const uint32_t page_index = MEM32(entry_esp + 4U);
        const uint32_t page_count = MEM32(UINT32_C(0x00919D60));
        g_ecx = page_index;
        _flag_a = page_index; _flag_b = page_count;
        _cf = (uint32_t)(page_index < page_count); _flag_k = FK_CMP;
        if (page_index < page_count) {
            const uint32_t record = spinwin_allocator_page_record(page_index);
            if (record != 0U && (MEM8(record + 4U) & 1U) != 0U) {
                const uint32_t backing = MEM32(record);
                const uint32_t activated = spinwin_allocator_iat_call(
                    UINT32_C(0x0041D054), 1, &backing);
                RECOMP_FLAGS_IN();
                _flag_a = activated; _flag_b = activated; _cf = 0U; _flag_k = FK_TEST;
                if (activated != 0U) result = 0U;
                else {
                    const uint32_t fallback = spinwin_allocator_iat_call(
                        UINT32_C(0x0041D0A8), 0, NULL);
                    RECOMP_FLAGS_IN();
                    _flag_a = fallback; _flag_b = fallback; _cf = 0U; _flag_k = FK_TEST;
                    if (fallback == 0U) result = 0U;
                    else if (stack_range(UINT32_C(0x00918804), 4U))
                        MEM32(UINT32_C(0x00918804)) = fallback;
                }
            }
        }
    }
    if (result == UINT32_MAX) {
        if (stack_range(UINT32_C(0x00918800), 4U))
            MEM32(UINT32_C(0x00918800)) = 9U;
        _flag_a = UINT32_MAX; _flag_b = UINT32_MAX; _cf = 0U; _flag_k = FK_TEST;
    } else {
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    }
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_0041A9EC: return conversion failure through the extended-float epilogue. */
void sub_0041A9EC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041A9EC));
    mach_enter();

    _flag_a = UINT32_MAX;
    _flag_b = UINT32_MAX;
    _cf = 0U;
    _flag_k = FK_TEST;
    g_eax = UINT32_MAX;
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041AA0A: restore EDI/ESI/EBX and the owning extended-float frame. */
void sub_0041AA0A(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AA0A));
    mach_enter();

    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/* The inline CRT helper at 0x0041AA10 shifts EDX:EAX left by CL. */
static uint32_t spinwin_allshl_flags32(uint32_t result,
                                       uint32_t carry, uint32_t overflow)
{
    uint32_t flags = RECOMP_EFLAGS_FIXED |
                     (carry & 1U) | ((overflow & 1U) << 11U);
    if (result == 0U) flags |= UINT32_C(0x40);
    if ((result & UINT32_C(0x80000000)) != 0U)
        flags |= UINT32_C(0x80);
    flags |= recomp_parity8((uint8_t)result) << 2U;
    return flags;
}

/* The zero-count path leaves flags from CMP CL, 0x20 (an 8-bit compare). */
static uint32_t spinwin_allshl_cmp_flags8(uint8_t left, uint8_t right)
{
    const uint8_t result = (uint8_t)(left - right);
    const uint32_t carry = left < right;
    const uint32_t auxiliary =
        ((uint32_t)(left ^ right ^ result) >> 4U) & 1U;
    const uint32_t overflow =
        (((uint32_t)(left ^ right) &
          (uint32_t)(left ^ result) & UINT32_C(0x80)) != 0U);
    uint32_t flags = RECOMP_EFLAGS_FIXED |
                     carry | (auxiliary << 4U) | (overflow << 11U);
    if (result == 0U) flags |= UINT32_C(0x40);
    if ((result & UINT8_C(0x80)) != 0U) flags |= UINT32_C(0x80);
    flags |= recomp_parity8(result) << 2U;
    return flags;
}

/*
 * sub_0041AA10: compiler 64-bit left shift helper (allshl-shaped).
 *
 * Counts 0..31 use SHLD/SHL, 32..63 move the low DWORD into EDX and
 * shift its masked count, and counts >=64 clear the result. The raw
 * EFLAGS word is published because the final instruction differs by path:
 * a zero shift preserves the preceding CMP/AND flags, while a nonzero shift
 * sets the shift-result flags. AF and multi-bit-shift OF are undefined on
 * x86; the portable model deterministically reports them as zero.
 */
void sub_0041AA10(void)
{
    const uint32_t entry_esp = g_esp;
    const uint8_t count = LO8(g_ecx);
    uint32_t flags = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_EFLAGS;

    RECOMP_ENTER(UINT32_C(0x0041AA10));
    _flag_k = FK_EFLAGS;
    mach_enter();

    if (count < UINT8_C(0x20)) {
        if (count == 0U) {
            flags = spinwin_allshl_cmp_flags8(count, UINT8_C(0x20));
        } else {
            const uint32_t source = g_eax;
            const uint32_t destination = g_edx;
            const uint32_t result = source << count;
            const uint32_t carry =
                (source >> (32U - (uint32_t)count)) & 1U;
            const uint32_t overflow = count == 1U
                ? ((result >> 31U) ^ carry) & 1U : 0U;

            g_edx = (destination << count) |
                    (source >> (32U - (uint32_t)count));
            g_eax = result;
            flags = spinwin_allshl_flags32(result, carry, overflow);
        }
    } else if (count < UINT8_C(0x40)) {
        const uint32_t source = g_eax;
        const uint32_t shift = (uint32_t)count & 0x1FU;
        g_edx = source;
        g_eax = 0U;
        SET_LO8(g_ecx, shift);

        if (shift == 0U) {
            /* SHL with count zero preserves AND CL, 0x1F flags. */
            flags = spinwin_allshl_flags32(shift, 0U, 0U);
        } else {
            const uint32_t result = source << shift;
            const uint32_t carry = (source >> (32U - shift)) & 1U;
            const uint32_t overflow = shift == 1U
                ? ((result >> 31U) ^ carry) & 1U : 0U;
            g_edx = result;
            flags = spinwin_allshl_flags32(result, carry, overflow);
        }
    } else {
        g_eax = 0U;
        g_edx = 0U;
        flags = spinwin_allshl_flags32(0U, 0U, 0U);
    }

    _flag_a = flags;
    _flag_b = 0U;
    _cf = flags & 1U;
    g_esp = entry_esp + 4U; /* The helper ends with a plain RET. */
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00419789: context-based wrapper for the CRT scope-unwind dispatcher.
 *
 * The input context carries the active EBP at +0x00 and the two arguments
 * consumed by sub_00414B06 at +0x18/+0x1C. It restores the wrapper's incoming
 * EBP after the dispatcher and returns with RET 4.
 */
void sub_00419789(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419789));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t context = MEM32(entry_esp + 4U);
        if (stack_range(context, 0x20U)) {
            const uint32_t arguments[2] = {
                MEM32(context + 0x18U),
                MEM32(context + 0x1CU)
            };
            g_ecx = context;
            g_ebp = MEM32(context);
            result = hle_call_guest(UINT32_C(0x00414B06), 2, arguments);
        }
    }

    g_eax = result;
    g_ebp = saved_ebp;

    /* The callee's two PUSHes are discarded by ADD ESP,8 before RET 4. */
    _flag_a = entry_esp - 8U;
    _flag_b = 8U;
    _cf = (_flag_a + 8U) < _flag_a;
    _flag_k = FK_ADD;
    g_esp = entry_esp + 8U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* Call an imported function through its relocated IAT slot. */
static uint32_t spinwin_call_import_slot(uint32_t slot,
                                         int argument_count,
                                         const uint32_t *arguments)
{
    if (!stack_range(slot, 4U)) {
        return 0U;
    }

    const uint32_t target = MEM32(slot);
    if (target == 0U) {
        return 0U;
    }
    return hle_call_guest(target, argument_count, arguments);
}


/* Set the errno and unwind the active _sopen frame through its shared tail. */
static void spinwin_sopen_invalid_mode_exit(
    uint32_t frame_esp, uint32_t frame_ebp, uint32_t error_context,
    uint32_t *flag_a, uint32_t *flag_b,
    uint32_t *flag_cf, uint32_t *flag_k)
{
    if (stack_range(UINT32_C(0x00918800), 8U)) {
        MEM32(UINT32_C(0x00918800)) = UINT32_C(0x16);
        MEM32(UINT32_C(0x00918804)) = error_context;
    }

    g_eax = UINT32_MAX;
    *flag_a = UINT32_MAX;
    *flag_b = UINT32_MAX;
    *flag_cf = 0U;
    *flag_k = FK_TEST;
    spinwin_crt_restore_saved_frame(frame_esp, frame_ebp);
}

/*
 * sub_0041A756: MSVCRT _sopen worker.
 *
 * Converts the CRT access/share/disposition flags to CreateFileA arguments,
 * reserves a descriptor, records the returned handle and handles text-mode
 * Ctrl-Z EOF markers. The stack frame is deliberately represented in guest
 * memory because the A7B2/A9EC continuations unwind this inherited frame.
 */
void sub_0041A756(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebx = g_ebx;
    const uint32_t caller_esi = g_esi;
    const uint32_t caller_edi = g_edi;
    const uint32_t caller_ebp = g_ebp;
    uint32_t frame_ebp = 0U;
    uint32_t frame_esp = 0U;
    uint32_t result = UINT32_MAX;
    uint32_t access = 0U;
    uint32_t share = 0U;
    uint32_t disposition = 0U;
    uint32_t attributes = 0x80U;
    uint32_t descriptor = UINT32_MAX;
    uint32_t handle = UINT32_MAX;
    uint32_t record = 0U;
    uint32_t special_flags = 0U;
    uint32_t local_flags = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int frame_ready = 0;
    int frame_restored = 0;

    RECOMP_ENTER(UINT32_C(0x0041A756));
    mach_enter();

    if (entry_esp >= 0x2CU && stack_range(entry_esp, 20U)) {
        frame_ebp = entry_esp - 4U;
        frame_esp = frame_ebp - 0x28U;
        if (stack_range(frame_esp, 0x30U) &&
            stack_range(frame_ebp, 8U)) {
            frame_ready = 1;
        }
    }

    if (!frame_ready) {
        g_eax = UINT32_MAX;
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
        g_esp = entry_esp + 4U;
        goto finish;
    }

    /* push EBP; push EBX/ESI/EDI; sub ESP,1Ch */
    MEM32(frame_ebp) = caller_ebp;
    MEM32(frame_ebp - 0x20U) = caller_ebx;
    MEM32(frame_ebp - 0x24U) = caller_esi;
    MEM32(frame_ebp - 0x28U) = caller_edi;
    g_ebp = frame_ebp;
    g_esp = frame_esp;
    g_ebx = 0U;
    g_esi = 3U;
    g_edi = 0U;

    {
        const uint32_t filename = MEM32(entry_esp + 4U);
        const uint32_t oflag = MEM32(entry_esp + 8U);
        const uint32_t share_flag = MEM32(entry_esp + 12U);
        const uint32_t permission = MEM32(entry_esp + 16U);
        const uint32_t open_mode = oflag & 0x700U;
        int invalid = 0;

        /* SECURITY_ATTRIBUTES { sizeof, NULL, inherit-handle }. */
        MEM32(frame_ebp - 0x1CU) = 12U;
        MEM32(frame_ebp - 0x18U) = 0U;
        MEM32(frame_ebp - 0x14U) =
            (oflag & 0x80U) != 0U ? 0U : 1U;
        if ((oflag & 0x80U) != 0U)
            local_flags |= 0x10U;

        /* _O_BINARY/_O_TEXT override the process default text mode. */
        if ((oflag & 0x8000U) == 0U &&
            (oflag & 0x4000U) == 0U &&
            MEM32(UINT32_C(0x009189F4)) != 0x8000U) {
            local_flags |= 0x80U;
        }
        MEM8(frame_ebp - 1U) = (uint8_t)local_flags;

        switch (oflag & 3U) {
        case 0U: access = UINT32_C(0x80000000); break;
        case 1U: access = UINT32_C(0x40000000); break;
        case 2U: access = UINT32_C(0xC0000000); break;
        default: invalid = 1; break;
        }

        switch (share_flag) {
        case 0x10U: share = 0U; break;
        case 0x20U: share = 1U; break;
        case 0x30U: share = 2U; break;
        case 0x40U: share = 3U; break;
        default: invalid = 1; break;
        }

        switch (open_mode) {
        case 0x000U:
        case 0x400U: disposition = 3U; break;
        case 0x100U: disposition = 4U; break;
        case 0x200U:
        case 0x600U: disposition = 5U; break;
        case 0x300U: disposition = 2U; break;
        case 0x500U:
        case 0x700U: disposition = 1U; break;
        default: invalid = 1; break;
        }

        if (invalid) {
            spinwin_sopen_invalid_mode_exit(
                frame_esp, frame_ebp, g_ebx,
                &_flag_a, &_flag_b, &_cf, &_flag_k);
            frame_restored = 1;
            goto finish;
        }

        MEM32(frame_ebp - 0x10U) = share;
        MEM32(frame_ebp - 0x0CU) = access;
        MEM32(frame_ebp - 0x08U) = disposition;

        if ((oflag & 0x100U) != 0U) {
            const uint32_t umask = stack_range(
                UINT32_C(0x00918808), 4U)
                ? MEM32(UINT32_C(0x00918808)) : 0U;
            if (((permission & ~umask) & 0x80U) == 0U)
                attributes = 1U;
        }
        if ((oflag & 0x40U) != 0U) {
            attributes |= UINT32_C(0x04000000);
            MEM8(frame_ebp - 0x0AU) |= 1U;
        }
        if ((oflag & 0x1000U) != 0U)
            attributes |= 0x100U;
        if ((oflag & 0x20U) != 0U)
            attributes |= UINT32_C(0x08000000);
        else if ((oflag & 0x10U) != 0U)
            attributes |= UINT32_C(0x10000000);

        g_ecx = oflag;
        g_esi = attributes;

        descriptor = hle_call_guest(UINT32_C(0x0041A53C), 0, NULL);
        RECOMP_FLAGS_IN();
        g_ebx = descriptor;
        g_edi = UINT32_MAX;
        _flag_a = descriptor;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_CMP;

        if (descriptor == UINT32_MAX) {
            if (stack_range(UINT32_C(0x00918804), 4U))
                MEM32(UINT32_C(0x00918804)) = 0U;
            if (stack_range(UINT32_C(0x00918800), 4U))
                MEM32(UINT32_C(0x00918800)) = 0x18U;
            g_eax = UINT32_MAX;
            frame_restored = 0;
            goto finish;
        }

        {
            const uint32_t security_attributes = frame_ebp - 0x1CU;
            const uint32_t create_args[7] = {
                filename, access, share, security_attributes,
                disposition, attributes, 0U
            };
            handle = spinwin_call_import_slot(
                UINT32_C(0x0041D050), 7, create_args);
            RECOMP_FLAGS_IN();
            g_esi = handle;
        }

        if (handle == UINT32_MAX) {
            const uint32_t os_error = spinwin_call_import_slot(
                UINT32_C(0x0041D0A8), 0, NULL);
            RECOMP_FLAGS_IN();
            (void)hle_call_guest(UINT32_C(0x0041A4D5), 1, &os_error);
            RECOMP_FLAGS_IN();
            g_eax = UINT32_MAX;
            goto finish;
        }

        {
            const uint32_t file_type = spinwin_call_import_slot(
                UINT32_C(0x0041D05C), 1, &handle);
            RECOMP_FLAGS_IN();
            if (file_type == 0U) {
                (void)spinwin_call_import_slot(
                    UINT32_C(0x0041D0A4), 1, &handle);
                RECOMP_FLAGS_IN();
                const uint32_t os_error = spinwin_call_import_slot(
                    UINT32_C(0x0041D0A8), 0, NULL);
                RECOMP_FLAGS_IN();
                (void)hle_call_guest(
                    UINT32_C(0x0041A4D5), 1, &os_error);
                RECOMP_FLAGS_IN();
                g_eax = UINT32_MAX;
                goto finish;
            }
            if (file_type == 2U)
                local_flags |= 0x40U;
            else if (file_type == 3U)
                local_flags |= 0x08U;
        }

        {
            const uint32_t set_args[2] = {descriptor, handle};
            (void)hle_call_guest(UINT32_C(0x0041A5D1), 2, set_args);
            RECOMP_FLAGS_IN();
        }

        /* The original uses the now-dead filename high byte as a scratch byte. */
        local_flags |= 1U;
        if (stack_range(frame_ebp + 0x0BU, 1U)) {
            MEM8(frame_ebp + 0x0BU) = (uint8_t)local_flags;
            MEM8(frame_ebp + 0x0BU) &= 0x48U;
            special_flags = MEM8(frame_ebp + 0x0BU);
        }
        record = spinwin_allocator_page_record(descriptor);
        if (record != 0U)
            MEM8(record + 4U) = (uint8_t)special_flags;

        _flag_a = local_flags << 24U;
        _flag_b = 0x48U << 24U;
        _cf = 0U;
        _flag_k = FK_NARROW(FK_TEST, 24);

        if (special_flags == 0U &&
            (local_flags & 0x80U) != 0U &&
            (oflag & 0x02U) != 0U) {
            const uint32_t seek_end_args[3] = {
                descriptor, UINT32_MAX, 2U
            };
            const uint32_t end_position = hle_call_guest(
                UINT32_C(0x00418052), 3, seek_end_args);
            RECOMP_FLAGS_IN();
            MEM32(frame_ebp - 0x10U) = end_position;

            if (end_position == UINT32_MAX) {
                const uint32_t os_error = stack_range(
                    UINT32_C(0x00918804), 4U)
                    ? MEM32(UINT32_C(0x00918804)) : 0U;
                if (os_error != 0x83U) {
                    (void)hle_call_guest(
                        UINT32_C(0x004162A1), 1, &descriptor);
                    RECOMP_FLAGS_IN();
                    g_eax = UINT32_MAX;
                    _flag_a = UINT32_MAX;
                    _flag_b = UINT32_MAX;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    goto finish;
                }
            } else {
                if (stack_range(frame_ebp + 0x13U, 1U))
                    MEM8(frame_ebp + 0x13U) = 0U;
                {
                    const uint32_t read_args[3] = {
                        descriptor, frame_ebp + 0x13U, 1U
                    };
                    const uint32_t bytes_read = hle_call_guest(
                        UINT32_C(0x00417972), 3, read_args);
                    RECOMP_FLAGS_IN();

                    if (bytes_read == 0U &&
                        stack_range(frame_ebp + 0x13U, 1U) &&
                        MEM8(frame_ebp + 0x13U) == 0x1AU) {
                        const uint32_t truncate_args[2] = {
                            descriptor, end_position
                        };
                        const uint32_t truncated = hle_call_guest(
                            UINT32_C(0x0041BE33), 2, truncate_args);
                        RECOMP_FLAGS_IN();
                        if (truncated == UINT32_MAX) {
                            (void)hle_call_guest(
                                UINT32_C(0x004162A1), 1, &descriptor);
                            RECOMP_FLAGS_IN();
                            g_eax = UINT32_MAX;
                            _flag_a = UINT32_MAX;
                            _flag_b = UINT32_MAX;
                            _cf = 0U;
                            _flag_k = FK_TEST;
                            goto finish;
                        }
                    } else {
                        const uint32_t rewind_args[3] = {
                            descriptor, 0U, 0U
                        };
                        const uint32_t rewound = hle_call_guest(
                            UINT32_C(0x00418052), 3, rewind_args);
                        RECOMP_FLAGS_IN();
                        if (rewound == UINT32_MAX) {
                            (void)hle_call_guest(
                                UINT32_C(0x004162A1), 1, &descriptor);
                            RECOMP_FLAGS_IN();
                            g_eax = UINT32_MAX;
                            _flag_a = UINT32_MAX;
                            _flag_b = UINT32_MAX;
                            _cf = 0U;
                            _flag_k = FK_TEST;
                            goto finish;
                        }
                    }
                }
            }
        }

        if (special_flags == 0U && (oflag & 0x08U) != 0U &&
            record != 0U) {
            MEM8(record + 4U) |= 0x20U;
            _flag_a = (oflag & 0x08U) << 24U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);
        }

        result = descriptor;
        g_eax = result;
    }

    if (!frame_restored) {
        g_eax = result;
        spinwin_crt_restore_saved_frame(frame_esp, frame_ebp);
    }

finish:
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041A7B2: invalid _sopen flags/share-mode continuation.
 * This is an interior target in the A756 frame, not a second prologue.
 */
void sub_0041A7B2(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041A7B2));
    mach_enter();

    spinwin_sopen_invalid_mode_exit(
        entry_esp, frame_ebp, g_ebx,
        &_flag_a, &_flag_b, &_cf, &_flag_k);

    mach_leave();
    RECOMP_FLAGS_OUT();
}




/*
 * sub_00416F4C: SEH-protected CRT fatal-cleanup dispatcher.
 *
 * Preserve the real guest registration record and try-level state while the
 * optional callback and CRT error-reporting tail execute. The portable host
 * still does not dispatch guest exceptions through this FS:[0] record.
 */
/*
 * sub_004196CC: walk the active C++ try-block scope table.
 *
 * The registration record owns the scope-table pointer and current state.
 * Filter callbacks receive the original frame pointer and state index while
 * EBP addresses the establisher frame at registration + 0x10.
 */
void sub_004196CC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t frame_ebp = entry_esp - 4U;
    const uint32_t frame_esp = entry_esp - 0x1CU;
    uint32_t exception_record = 0U;
    uint32_t registration = 0U;
    uint32_t context = 0U;
    uint32_t scope_table = 0U;
    uint32_t state = UINT32_MAX;
    uint32_t current_ebp = frame_ebp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = entry_esp >= 0x1CU &&
                stack_range(frame_esp, 0x2CU) &&
                stack_range(entry_esp, 16U);

    RECOMP_ENTER(UINT32_C(0x004196CC));
    mach_enter();

    if (valid) {
        exception_record = MEM32(entry_esp + 4U);
        registration = MEM32(entry_esp + 8U);
        context = MEM32(entry_esp + 12U);
        valid = stack_range(exception_record, 8U) &&
                registration >= 4U &&
                stack_range(registration - 4U, 0x14U);
    }

    if (valid) {
        scope_table = MEM32(registration + 8U);
        state = MEM32(registration + 0x0CU);

        /* Native prologue: frame, two locals, then EBX/ESI/EDI/EBP saves. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 4U) = context;
        MEM32(frame_ebp - 8U) = exception_record;
        MEM32(frame_esp) = frame_ebp;
        MEM32(frame_esp + 4U) = saved_edi;
        MEM32(frame_esp + 8U) = saved_esi;
        MEM32(frame_esp + 12U) = saved_ebx;
        MEM32(registration - 4U) = frame_ebp - 8U;
        g_ebp = frame_ebp;
        g_esp = frame_esp;
        g_ebx = registration;
        g_esi = state;
        g_edi = scope_table;

        if ((MEM32(exception_record + 4U) & 6U) != 0U) {
            /* Exception unwind: local-unwind to the sentinel state -1. */
            const uint32_t unwind_args[2] = {
                registration, UINT32_MAX
            };
            g_ebp = registration + 0x10U;
            (void)hle_call_guest(UINT32_C(0x00414B06), 2, unwind_args);
            RECOMP_FLAGS_IN();
            g_ebp = frame_ebp;
            current_ebp = frame_ebp;
            result = 1U;

            /* The original finishes with ADD ESP,8 after its two pushes. */
            _flag_a = frame_esp - 12U;
            _flag_b = 8U;
            _cf = (uint32_t)(_flag_a + 8U < _flag_a);
            _flag_k = FK_ADD;
        } else {
            uint32_t iterations = 0U;

            while (valid && iterations++ < 4096U) {
                uint64_t offset;
                uint32_t entry;
                uint32_t filter;
                uint32_t next_state;

                _flag_a = state;
                _flag_b = UINT32_MAX;
                _cf = (uint32_t)(state < UINT32_MAX);
                _flag_k = FK_CMP;
                if (state == UINT32_MAX) {
                    result = 1U;
                    break;
                }

                offset = (uint64_t)state * 12U;
                if (offset > UINT32_MAX ||
                    (uint64_t)scope_table + offset + 12U >
                        UINT64_C(0x100000000) ||
                    !stack_range(scope_table + (uint32_t)offset, 12U)) {
                    valid = 0;
                    break;
                }
                entry = scope_table + (uint32_t)offset;
                next_state = MEM32(entry);
                filter = MEM32(entry + 4U);
                g_ecx = state * 3U;

                if (filter != 0U) {
                    const uint32_t filter_args[2] = {
                        frame_ebp, state
                    };
                    int32_t filter_result;

                    g_ebp = registration + 0x10U;
                    filter_result = (int32_t)hle_call_guest(
                        filter, 2, filter_args);
                    RECOMP_FLAGS_IN();

                    /* Restore the caller's live registers after the callback. */
                    g_ebp = current_ebp;
                    g_esi = state;
                    g_ebx = registration;
                    _flag_a = (uint32_t)filter_result;
                    _flag_b = (uint32_t)filter_result;
                    _cf = 0U;
                    _flag_k = FK_TEST;

                    if (filter_result < 0) {
                        result = 0U;
                        break;
                    }

                    if (filter_result > 0) {
                        const uint32_t unwind = MEM32(entry + 8U);
                        const uint32_t local_unwind_args[2] = {
                            registration, state
                        };
                        const uint32_t one = 1U;

                        (void)hle_call_guest(
                            UINT32_C(0x00414AC4), 1, &registration);
                        RECOMP_FLAGS_IN();

                        g_ebp = registration + 0x10U;
                        (void)hle_call_guest(
                            UINT32_C(0x00414B06), 2, local_unwind_args);
                        RECOMP_FLAGS_IN();

                        g_ebp = registration + 0x10U;
                        current_ebp = registration + 0x10U;
                        g_eax = unwind;
                        (void)hle_call_guest(
                            UINT32_C(0x00414B9A), 1, &one);
                        RECOMP_FLAGS_IN();
                        g_eax = unwind;

                        MEM32(registration + 0x0CU) = next_state;
                        if (unwind != 0U) {
                            (void)hle_call_guest(unwind, 0, NULL);
                            RECOMP_FLAGS_IN();
                        }

                        state = next_state;
                        g_ebp = registration + 0x10U;
                        g_ebx = registration;
                        g_edi = MEM32(registration + 8U);
                        g_esi = state;
                        g_ecx = state * 3U;
                        continue;
                    }
                }

                /* Null or zero-returning filters advance without unwinding. */
                state = next_state;
                g_edi = scope_table;
                g_esi = state;
            }

            if (iterations > 4096U)
                valid = 0;
        }
    }

    if (!valid)
        result = 0U;

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    g_esp = entry_esp + 4U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_004197A4: CRT invalid-parameter and termination dispatcher.
 *
 * Error state 1 always enters the reporting path. State zero enters only
 * when the process mode at 0x00424D14 is also one. Other nonzero states
 * return immediately. The optional callback is loaded after the first
 * diagnostic report and is invoked with no arguments.
 */
void sub_004197A4(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t process_state = MEM32(UINT32_C(0x009187EC));
    uint32_t callback;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004197A4));
    mach_enter();

    g_eax = process_state;
    _flag_a = process_state;
    _flag_b = 1U;
    _cf = (uint32_t)(process_state < 1U);
    _flag_k = FK_CMP;

    if (process_state != 1U) {
        _flag_a = process_state;
        _flag_b = process_state;
        _cf = 0U;
        _flag_k = FK_TEST;

        if (process_state != 0U)
            goto done;

        _flag_a = MEM32(UINT32_C(0x00424D14));
        _flag_b = 1U;
        _cf = (uint32_t)(_flag_a < 1U);
        _flag_k = FK_CMP;
        if (_flag_a != 1U)
            goto done;
    }

    {
        const uint32_t category = 0xFCU;
        g_eax = hle_call_guest(UINT32_C(0x004197DD), 1, &category);
        RECOMP_FLAGS_IN();
    }

    callback = MEM32(UINT32_C(0x00918978));
    g_eax = callback;
    g_ecx = 0xFCU; /* The original POP ECX consumes the first category. */
    _flag_a = callback;
    _flag_b = callback;
    _cf = 0U;
    _flag_k = FK_TEST;

    if (callback != 0U) {
        g_eax = hle_call_guest(callback, 0, NULL);
        RECOMP_FLAGS_IN();
    }

    {
        const uint32_t category = 0xFFU;
        g_eax = hle_call_guest(UINT32_C(0x004197DD), 1, &category);
        RECOMP_FLAGS_IN();
    }
    g_ecx = 0xFFU; /* The second POP ECX consumes the final category. */

done:
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_004197DD: format a CRT diagnostic for a message-table category.
 *
 * The 18-entry scan has a final sentinel comparison at 0x00424FB0. For the
 * fatal/reporting process state (or state zero with the reporting mode
 * enabled), the table string is written to CRT descriptor -12 and the write
 * result is passed to the secondary CRT notifier. Other states suppress
 * category 0xFC and build the localized executable-path diagnostic for the
 * remaining categories.
 */
void sub_004197DD(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t frame_ebp = 0U;
    uint32_t category = 0U;
    uint32_t table_index = 0U;
    uint32_t table_entry = 0U;
    uint32_t message = 0U;
    uint32_t process_state = 0U;
    uint32_t result = 0U;
    uint32_t filename_buffer = 0U;
    uint32_t filename_pointer = 0U;
    uint32_t filename_length = 0U;
    uint32_t text_buffer = 0U;
    uint32_t target = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int frame_valid = 0;

    RECOMP_ENTER(UINT32_C(0x004197DD));
    mach_enter();

    if (entry_esp >= UINT32_C(0x1AC) &&
        stack_range(entry_esp, 8U) &&
        stack_range(entry_esp - UINT32_C(0x1AC), UINT32_C(0x1AC))) {
        frame_ebp = entry_esp - 4U;
        category = MEM32(entry_esp + 4U);
        filename_buffer = frame_ebp - UINT32_C(0x1A4);
        text_buffer = frame_ebp - UINT32_C(0xA0);
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - UINT32_C(0x1A8)) = saved_esi;
        g_ebp = frame_ebp;
        g_esp = frame_ebp - UINT32_C(0x1A8);
        g_edx = category;
        g_ecx = 0U;
        g_eax = UINT32_C(0x00424F20);
        frame_valid = 1;
    }

    if (frame_valid) {
        /*
         * The loop checks records [0, 17], then the post-loop compare checks
         * the sentinel record at offset 0x90.
         */
        for (table_index = 0U; table_index < 18U; ++table_index) {
            const uint32_t candidate =
                UINT32_C(0x00424F20) + table_index * 8U;
            if (!stack_range(candidate, 8U))
                break;
            table_entry = candidate;
            _flag_a = category;
            _flag_b = MEM32(candidate);
            _cf = (uint32_t)(category < _flag_b);
            _flag_k = FK_CMP;
            g_eax = candidate;
            g_ecx = table_index;
            if (category == _flag_b)
                break;
        }

        g_ecx = table_index;
        if (table_index == 18U) {
            table_entry = UINT32_C(0x00424FB0);
        }

        if (stack_range(table_entry, 8U)) {
            const uint32_t table_category = MEM32(table_entry);
            _flag_a = category;
            _flag_b = table_category;
            _cf = (uint32_t)(category < table_category);
            _flag_k = FK_CMP;
            g_eax = table_entry;

            if (category == table_category) {
                g_esi = table_index * 8U;
                message = MEM32(table_entry + 4U);
                process_state = MEM32(UINT32_C(0x009187EC));
                g_eax = process_state;
                _flag_a = process_state;
                _flag_b = 1U;
                _cf = (uint32_t)(process_state < 1U);
                _flag_k = FK_CMP;

                if (process_state == 1U) {
                    goto report_to_crt;
                }

                _flag_a = process_state;
                _flag_b = process_state;
                _cf = 0U;
                _flag_k = FK_TEST;

                if (process_state == 0U) {
                    const uint32_t mode =
                        MEM32(UINT32_C(0x00424D14));
                    _flag_a = mode;
                    _flag_b = 1U;
                    _cf = (uint32_t)(mode < 1U);
                    _flag_k = FK_CMP;
                    if (mode == 1U)
                        goto report_to_crt;
                } else {
                    _flag_a = category;
                    _flag_b = UINT32_C(0xFC);
                    _cf = (uint32_t)(category < UINT32_C(0xFC));
                    _flag_k = FK_CMP;
                    if (category == UINT32_C(0xFC))
                        goto finish;
                }

                /* GetModuleFileNameA(NULL, buffer, 0x104). */
                target = stack_range(UINT32_C(0x0041D0EC), 4U)
                    ? MEM32(UINT32_C(0x0041D0EC)) : 0U;
                if (target != 0U) {
                    const uint32_t filename_args[3] = {
                        0U, filename_buffer, UINT32_C(0x104)
                    };
                    result = hle_call_guest(target, 3, filename_args);
                    RECOMP_FLAGS_IN();
                } else {
                    result = 0U;
                }
                g_eax = result;

                if (result == 0U) {
                    const uint32_t fallback_args[2] = {
                        filename_buffer, UINT32_C(0x0041D934)
                    };
                    result = hle_call_guest(
                        UINT32_C(0x00419FD0), 2, fallback_args);
                    RECOMP_FLAGS_IN();
                    g_eax = result;
                }

                {
                    const uint32_t length_args[1] = {filename_buffer};
                    filename_length = hle_call_guest(
                        UINT32_C(0x00416680), 1, length_args);
                    RECOMP_FLAGS_IN();
                    g_eax = filename_length + 1U;
                    _flag_a = g_eax;
                    _flag_b = UINT32_C(0x3C);
                    _cf = (uint32_t)(g_eax < UINT32_C(0x3C));
                    _flag_k = FK_CMP;
                }

                filename_pointer = filename_buffer;
                if (g_eax > UINT32_C(0x3C)) {
                    const uint32_t length_args[1] = {filename_buffer};
                    filename_length = hle_call_guest(
                        UINT32_C(0x00416680), 1, length_args);
                    RECOMP_FLAGS_IN();
                    g_eax = filename_length;
                    filename_pointer =
                        filename_buffer + filename_length - UINT32_C(0x3B);
                    g_edi = filename_pointer;
                    {
                        const uint32_t truncate_args[3] = {
                            filename_pointer, UINT32_C(0x0041D930), 3U
                        };
                        result = hle_call_guest(
                            UINT32_C(0x0041B040), 3, truncate_args);
                        RECOMP_FLAGS_IN();
                        g_eax = result;
                    }
                } else {
                    g_edi = filename_buffer;
                }

                {
                    const uint32_t copy_args[2] = {
                        text_buffer, UINT32_C(0x0041D914)
                    };
                    result = hle_call_guest(
                        UINT32_C(0x00419FD0), 2, copy_args);
                    RECOMP_FLAGS_IN();
                    g_eax = result;
                }
                {
                    const uint32_t append_args[2] = {
                        text_buffer, filename_pointer
                    };
                    result = hle_call_guest(
                        UINT32_C(0x00419FE0), 2, append_args);
                    RECOMP_FLAGS_IN();
                    g_eax = result;
                }
                {
                    const uint32_t append_args[2] = {
                        text_buffer, UINT32_C(0x0041D910)
                    };
                    result = hle_call_guest(
                        UINT32_C(0x00419FE0), 2, append_args);
                    RECOMP_FLAGS_IN();
                    g_eax = result;
                }
                {
                    const uint32_t append_args[2] = {
                        text_buffer, message
                    };
                    result = hle_call_guest(
                        UINT32_C(0x00419FE0), 2, append_args);
                    RECOMP_FLAGS_IN();
                    g_eax = result;
                }
                {
                    const uint32_t message_box_args[3] = {
                        text_buffer, UINT32_C(0x0041D8E8),
                        UINT32_C(0x00012010)
                    };
                    result = hle_call_guest(
                        UINT32_C(0x0041AFB0), 3, message_box_args);
                    RECOMP_FLAGS_IN();
                }
                g_eax = result;
                goto finish;
            }
        }
    }

    goto finish;

report_to_crt:
    {
        const uint32_t length_args[1] = {message};
        result = hle_call_guest(
            UINT32_C(0x00416680), 1, length_args);
        RECOMP_FLAGS_IN();
        g_eax = result;
    }
    target = stack_range(UINT32_C(0x0041D060), 4U)
        ? MEM32(UINT32_C(0x0041D060)) : 0U;
    if (target != 0U) {
        const uint32_t write_args[3] = {
            UINT32_C(0xFFFFFFF4), message, result
        };
        result = hle_call_guest(target, 3, write_args);
        RECOMP_FLAGS_IN();
    } else {
        result = 0U;
    }
    g_eax = result;

    target = stack_range(UINT32_C(0x0041D098), 4U)
        ? MEM32(UINT32_C(0x0041D098)) : 0U;
    if (target != 0U) {
        result = hle_call_guest(target, 1, &result);
        RECOMP_FLAGS_IN();
    }
    g_eax = result;

finish:
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416E63: unwind continuation into the shared CRT cleanup dispatcher.
 *
 * The native code is MOV ESP,[EBP-18h] followed by JMP 0x00416F4C.
 * This is a tail transfer: the saved ESP still points at the original
 * caller's return address, so invoke the HLE entry directly rather than
 * synthesizing a guest CALL/RET pair.
 */
void sub_00416E63(void)
{
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416E63));
    mach_enter();

    if (frame_ebp >= 0x18U &&
        stack_range(frame_ebp - 0x18U, 4U)) {
        const uint32_t saved_esp = MEM32(frame_ebp - 0x18U);

        /* Validate the exact stack window consumed by the shared HLE target. */
        if (saved_esp >= 0x28U &&
            stack_range(saved_esp - 0x28U, 0x28U) &&
            stack_range(FS_BASE, 4U)) {
            g_esp = saved_esp;
            sub_00416F4C();
            RECOMP_FLAGS_IN();
        }
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


void sub_00416ECA(void)
{
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416ECA));
    mach_enter();

    if (frame_ebp >= 0x18U &&
        stack_range(frame_ebp - 0x18U, 4U)) {
        const uint32_t saved_esp = MEM32(frame_ebp - 0x18U);

        /* Validate the exact stack window consumed by the shared HLE target. */
        if (saved_esp >= 0x28U &&
            stack_range(saved_esp - 0x28U, 0x28U) &&
            stack_range(FS_BASE, 4U)) {
            g_esp = saved_esp;
            sub_00416F4C();
            RECOMP_FLAGS_IN();
        }
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


void sub_00416F4C(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t tib = FS_BASE;
    uint32_t old_fs_head = 0U;
    uint32_t frame_ebp = 0U;
    uint32_t frame_esp = 0U;
    uint32_t seh_record = 0U;
    uint32_t callback = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416F4C));
    mach_enter();

    if (entry_esp >= 0x28U &&
        stack_range(entry_esp - 0x28U, 0x28U) &&
        stack_range(tib, 4U)) {
        frame_ebp = entry_esp - 4U;
        frame_esp = entry_esp - 0x28U;
        seh_record = frame_ebp - 0x10U;
        old_fs_head = MEM32(tib);

        /* push EBP; push -1; push scope table; push handler; push old FS:[0] */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 0x04U) = UINT32_MAX;
        MEM32(frame_ebp - 0x08U) = UINT32_C(0x0041D578);
        MEM32(frame_ebp - 0x0CU) = UINT32_C(0x004196CC);
        MEM32(seh_record) = old_fs_head;
        MEM32(frame_ebp - 0x14U) = saved_ecx;
        MEM32(frame_ebp - 0x18U) = saved_ecx;
        MEM32(frame_ebp - 0x1CU) = saved_ebx;
        MEM32(frame_ebp - 0x20U) = saved_esi;
        MEM32(frame_ebp - 0x24U) = saved_edi;

        /* The original overwrites the second ECX local with its saved ESP. */
        MEM32(frame_ebp - 0x18U) = frame_esp;
        MEM32(tib) = seh_record;
        g_ebp = frame_ebp;
        g_esp = frame_esp;
        MEM32(frame_ebp - 0x04U) = 0U;

        callback = MEM32(UINT32_C(0x00918858));
        _flag_a = callback;
        _flag_b = callback;
        _cf = 0U;
        _flag_k = FK_TEST;
        if (callback != 0U) {
            MEM32(frame_ebp - 0x04U) = 1U;
            (void)hle_call_guest(callback, 0, NULL);
            RECOMP_FLAGS_IN();
            MEM32(frame_ebp - 0x04U) = 0U;
        }

        /* The shared tail's -1 state marks the cleanup scope complete. */
        MEM32(frame_ebp - 0x04U) = UINT32_MAX;
        (void)spinwin_runtime_call1(UINT32_C(0x004197DD), 0x0AU);
        (void)spinwin_runtime_call1(UINT32_C(0x0041BF79), 0x16U);
        (void)spinwin_runtime_call1(UINT32_C(0x00415895), 3U);

        /*
         * The real termination routine does not return. Restore the link only
         * for portable hosts/tests whose terminal shim returns to its caller.
         */
        MEM32(tib) = old_fs_head;
    }

    g_eax = 0U;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    g_ecx = saved_ecx;
    g_esp = entry_esp + 4U;

    mach_leave();
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}




/*
 * Shared terminal/reporting tail at 0x0041AB74. The real termination
 * routine does not return; the portable host's shim does, so callers
 * complete the final XOR/RET state after this sequence.
 */
static void spinwin_crt_cleanup_reporting_tail(void)
{
    (void)spinwin_runtime_call1(UINT32_C(0x004197DD), 0x0AU);
    (void)spinwin_runtime_call1(UINT32_C(0x0041BF79), 0x16U);
    (void)spinwin_runtime_call1(UINT32_C(0x00415895), 3U);
    g_ecx = 0x0AU; /* The native tail pops the two cdecl arguments. */
    g_eax = 0U;    /* XOR EAX,EAX at 0x0041AB8B. */
}


/*
 * sub_00416F8D: unwind continuation for the optional cleanup callback.
 * It deliberately inherits the active 0x00416F4C EBP frame.
 */
void sub_00416F8D(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416F8D));
    mach_enter();

    if (frame_ebp >= 0x18U &&
        stack_range(frame_ebp - 0x18U, 4U) &&
        stack_range(frame_ebp - 4U, 4U)) {
        const uint32_t saved_esp = MEM32(frame_ebp - 0x18U);
        if (saved_esp >= 8U &&
            stack_range(saved_esp - 8U, 8U)) {
            /* MOV ESP,[EBP-18h]; AND [EBP-4],0; OR [EBP-4],-1. */
            g_esp = saved_esp;
            MEM32(frame_ebp - 4U) = 0U;
            MEM32(frame_ebp - 4U) = UINT32_MAX;
            spinwin_crt_cleanup_reporting_tail();
        }
    }

    g_eax = 0U;
    g_esp = entry_esp + 4U;
    mach_leave();
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


/* sub_00416F90: normal callback-return path, inheriting the active EBP. */
void sub_00416F90(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416F90));
    mach_enter();

    if (frame_ebp >= 4U &&
        stack_range(frame_ebp - 4U, 4U) &&
        entry_esp >= 8U &&
        stack_range(entry_esp - 8U, 8U)) {
        MEM32(frame_ebp - 4U) = 0U;
        MEM32(frame_ebp - 4U) = UINT32_MAX;
        spinwin_crt_cleanup_reporting_tail();
    }

    g_eax = 0U;
    g_esp = entry_esp + 4U;
    mach_leave();
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


/* sub_00416F94: no-callback path, inheriting the active EBP. */
void sub_00416F94(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416F94));
    mach_enter();

    if (frame_ebp >= 4U &&
        stack_range(frame_ebp - 4U, 4U) &&
        entry_esp >= 8U &&
        stack_range(entry_esp - 8U, 8U)) {
        MEM32(frame_ebp - 4U) = UINT32_MAX;
        spinwin_crt_cleanup_reporting_tail();
    }

    g_eax = 0U;
    g_esp = entry_esp + 4U;
    mach_leave();
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


/* sub_00416F9D: shared tail entry at the start of CRT fatal reporting. */
void sub_00416F9D(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416F9D));
    mach_enter();

    if (entry_esp >= 8U && stack_range(entry_esp - 8U, 8U))
        spinwin_crt_cleanup_reporting_tail();

    g_eax = 0U;
    g_esp = entry_esp + 4U;
    mach_leave();
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00416FA2: secondary CRT SEH callback dispatcher.
 *
 * This entry owns a distinct scope table and callback at 0x00424D64. After
 * its callback completes, the original 0x00416FF3 tail-jump enters the
 * 0x00416F4C cleanup handler as a nested SEH frame. The common handler is
 * called explicitly here so both linked FS:[0] records remain visible to
 * guest callbacks. The portable host does not dispatch guest exceptions.
 */
void sub_00416FA2(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t tib = FS_BASE;
    uint32_t old_fs_head = 0U;
    uint32_t frame_ebp = 0U;
    uint32_t frame_esp = 0U;
    uint32_t seh_record = 0U;
    uint32_t callback = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416FA2));
    mach_enter();

    if (entry_esp >= 0x28U &&
        stack_range(entry_esp - 0x28U, 0x28U) &&
        stack_range(tib, 4U)) {
        frame_ebp = entry_esp - 4U;
        frame_esp = entry_esp - 0x28U;
        seh_record = frame_ebp - 0x10U;
        old_fs_head = MEM32(tib);

        /* Outer SEH frame: handler 0x4196CC, scope table 0x41D590. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 0x04U) = UINT32_MAX;
        MEM32(frame_ebp - 0x08U) = UINT32_C(0x0041D590);
        MEM32(frame_ebp - 0x0CU) = UINT32_C(0x004196CC);
        MEM32(seh_record) = old_fs_head;
        MEM32(frame_ebp - 0x14U) = saved_ecx;
        MEM32(frame_ebp - 0x18U) = saved_ecx;
        MEM32(frame_ebp - 0x1CU) = saved_ebx;
        MEM32(frame_ebp - 0x20U) = saved_esi;
        MEM32(frame_ebp - 0x24U) = saved_edi;
        MEM32(frame_ebp - 0x18U) = frame_esp;
        MEM32(tib) = seh_record;
        g_ebp = frame_ebp;
        g_esp = frame_esp;
        MEM32(frame_ebp - 0x04U) = 0U;

        callback = MEM32(UINT32_C(0x00424D64));
        _flag_a = callback;
        _flag_b = callback;
        _cf = 0U;
        _flag_k = FK_TEST;
        if (callback != 0U) {
            MEM32(frame_ebp - 0x04U) = 1U;
            (void)hle_call_guest(callback, 0, NULL);
            RECOMP_FLAGS_IN();
            MEM32(frame_ebp - 0x04U) = 0U;
        }

        /* 0x416FEA marks the outer scope complete before the tail-jump. */
        MEM32(frame_ebp - 0x04U) = UINT32_MAX;

        /*
         * 0x00416FF3 is a JMP into 0x00416F4C, not an independent frame.
         * The preceding CALL supplies a return address, so call the readable
         * nested handler with zero arguments to reproduce that stack link.
         */
        result = hle_call_guest(UINT32_C(0x00416F4C), 0, NULL);
        RECOMP_FLAGS_IN();

        /* The nested handler restores the outer link; now close the outer. */
        MEM32(tib) = old_fs_head;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    g_ecx = saved_ecx;
    g_esp = entry_esp + 4U;

    mach_leave();
    _flag_a = result;
    _flag_b = result;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}



/*
 * Shared continuation for the secondary CRT SEH frame.
 *
 * The four continuation entries are entered with the original 0x416FA2
 * EBP frame still active.  They are not ordinary callable functions: their
 * stack and try-state fields belong to that parent frame.  A returning host
 * terminal shim is modeled by invoking the common 0x416FF3 tail once and
 * then unlinking the outer frame, matching the portable 0x416FA2 HLE path.
 */
static uint32_t spinwin_crt_seh_secondary_continue(int restore_saved_esp,
                                                    int clear_try_state)
{
    const uint32_t frame_ebp = g_ebp;
    const uint32_t tib = FS_BASE;
    uint32_t record;
    uint32_t previous_head;
    uint32_t result;

    if (frame_ebp < 0x18U ||
        !stack_range(frame_ebp - 0x18U, 0x18U) ||
        !stack_range(tib, 4U))
        return g_eax;

    record = frame_ebp - 0x10U;
    if (!stack_range(record, 4U))
        return g_eax;
    previous_head = MEM32(record);

    if (restore_saved_esp) {
        const uint32_t saved_esp = MEM32(frame_ebp - 0x18U);
        if (!stack_range(saved_esp, 4U))
            return g_eax;
        g_esp = saved_esp;
    }

    if (clear_try_state)
        MEM32(frame_ebp - 0x04U) = 0U;

    MEM32(frame_ebp - 0x04U) = UINT32_MAX;
    result = spinwin_runtime_call0(UINT32_C(0x00416FF3));

    /* The real CRT terminal routine does not return; this is the host shim. */
    if (MEM32(tib) == record)
        MEM32(tib) = previous_head;
    return result;
}

/* sub_00416FE3: restore ESP and enter the common secondary cleanup tail. */
void sub_00416FE3(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416FE3));
    mach_enter();
    g_eax = spinwin_crt_seh_secondary_continue(1, 1);
    mach_leave();
    _flag_a = g_eax;
    _flag_b = g_eax;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/* sub_00416FE6: clear the callback try-state and enter common cleanup. */
void sub_00416FE6(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416FE6));
    mach_enter();
    g_eax = spinwin_crt_seh_secondary_continue(0, 1);
    mach_leave();
    _flag_a = g_eax;
    _flag_b = g_eax;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/* sub_00416FEA: mark the secondary scope complete and call the tail entry. */
void sub_00416FEA(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416FEA));
    mach_enter();
    g_eax = spinwin_crt_seh_secondary_continue(0, 0);
    mach_leave();
    _flag_a = g_eax;
    _flag_b = g_eax;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/* sub_00416FF3: tail-jump alias for the shared 0x00416F4C cleanup handler. */
void sub_00416FF3(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00416FF3));
    mach_enter();
    sub_00416F4C();
    mach_leave();
    _flag_a = g_eax;
    _flag_b = g_eax;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AA2F: MSVC C++ exception filter and optional user-filter dispatch. */
void sub_0041AA2F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t exception_pointers = 0U, exception_record = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AA2F));
    mach_enter();
    if (stack_range(entry_esp, 8U)) {
        exception_pointers = MEM32(entry_esp + 4U);
        if (stack_range(exception_pointers, 4U))
            exception_record = MEM32(exception_pointers);
    }

    if (stack_range(exception_record, 0x18U) &&
        MEM32(exception_record) == UINT32_C(0xE06D7363) &&
        MEM32(exception_record + 0x10U) == 3U &&
        MEM32(exception_record + 0x14U) == UINT32_C(0x19930520)) {
        /* The protected 0x416F4C cleanup dispatcher retains its lifted SEH frame. */
        result = hle_call_guest(UINT32_C(0x00416F4C), 0, NULL);
        RECOMP_FLAGS_IN();
    } else {
        const uint32_t filter = stack_range(UINT32_C(0x009189B8), 4U)
            ? MEM32(UINT32_C(0x009189B8)) : 0U;
        if (filter != 0U) {
            const uint32_t bad = spinwin_call_import_slot(
                UINT32_C(0x0041D040), 1, &filter);
            RECOMP_FLAGS_IN();
            if (bad == 0U) {
                result = hle_call_guest(filter, 1, &exception_pointers);
                RECOMP_FLAGS_IN();
            }
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 8U;
    _flag_a = result; _flag_b = result; _cf = 0U; _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}


/* sub_0041AA75: install the game's unhandled-exception filter. */
void sub_0041AA75(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t filter = UINT32_C(0x0041AA2F);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AA75));
    mach_enter();

    g_eax = spinwin_call_import_slot(UINT32_C(0x0041D048), 1, &filter);
    RECOMP_FLAGS_IN();
    if (stack_range(UINT32_C(0x009189B8), 4U))
        MEM32(UINT32_C(0x009189B8)) = g_eax;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AA86: unregister the saved unhandled-exception filter. */
void sub_0041AA86(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t registration = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AA86));
    mach_enter();

    if (stack_range(UINT32_C(0x009189B8), 4U))
        registration = MEM32(UINT32_C(0x009189B8));
    g_eax = spinwin_call_import_slot(UINT32_C(0x0041D048), 1, &registration);
    RECOMP_FLAGS_IN();

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AA93: IsBadReadPtr wrapper, converted into a valid-pointer predicate. */
void sub_0041AA93(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t arguments[2] = {0U, 0U};
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AA93));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        arguments[0] = MEM32(entry_esp + 4U);
        arguments[1] = MEM32(entry_esp + 8U);
    }
    const uint32_t bad = spinwin_call_import_slot(
        UINT32_C(0x0041D044), 2, arguments);
    RECOMP_FLAGS_IN();

    g_eax = (bad == 0U) ? 1U : 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AAAF: IsBadWritePtr wrapper, converted into a valid-pointer predicate. */
void sub_0041AAAF(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t arguments[2] = {0U, 0U};
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AAAF));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        arguments[0] = MEM32(entry_esp + 4U);
        arguments[1] = MEM32(entry_esp + 8U);
    }
    const uint32_t bad = spinwin_call_import_slot(
        UINT32_C(0x0041D080), 2, arguments);
    RECOMP_FLAGS_IN();

    g_eax = (bad == 0U) ? 1U : 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AACB: IsBadCodePtr wrapper, converted into a valid-pointer predicate. */
void sub_0041AACB(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t argument = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AACB));
    mach_enter();

    if (stack_range(entry_esp, 8U))
        argument = MEM32(entry_esp + 4U);
    const uint32_t bad = spinwin_call_import_slot(
        UINT32_C(0x0041D040), 1, &argument);
    RECOMP_FLAGS_IN();

    g_eax = (bad == 0U) ? 1U : 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AB74: report the CRT error, raise its runtime message and notify the callback. */
void sub_0041AB74(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t report_category = 0x0AU;
    const uint32_t runtime_error = 0x16U;
    const uint32_t callback_code = 3U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x0041AB74));
    mach_enter();

    (void)hle_call_guest(UINT32_C(0x004197DD), 1, &report_category);
    RECOMP_FLAGS_IN();
    (void)hle_call_guest(UINT32_C(0x0041BF79), 1, &runtime_error);
    RECOMP_FLAGS_IN();
    (void)hle_call_guest(UINT32_C(0x00415895), 1, &callback_code);
    RECOMP_FLAGS_IN();

    g_eax = 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AB8B: zero-return continuation following the CRT exception report. */
void sub_0041AB8B(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AB8B));
    mach_enter();

    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    g_eax = 0U;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AB8E: classify a character with the CRT's fixed punctuation mask. */
void sub_0041AB8E(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t arguments[3] = {0U, 0U, 4U};
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AB8E));
    mach_enter();

    if (stack_range(entry_esp, 8U))
        arguments[0] = MEM32(entry_esp + 4U);
    g_eax = hle_call_guest(UINT32_C(0x0041AB9F), 3, arguments);
    RECOMP_FLAGS_IN();

    /* The original ADD ESP,0x0C removes the three helper arguments. */
    _flag_a = entry_esp - 12U;
    _flag_b = 12U;
    _cf = (uint32_t)((_flag_a + _flag_b) < _flag_a);
    _flag_k = FK_ADD;

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AAF0: compare two NUL-terminated strings as unsigned bytes. */
void sub_0041AAF0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U, left = 0U, right = 0U;

    RECOMP_ENTER(UINT32_C(0x0041AAF0));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        left = MEM32(entry_esp + 4U);
        right = MEM32(entry_esp + 8U);
        for (;;) {
            if (!stack_range(left, 1U) || !stack_range(right, 1U)) {
                result = 0U;
                _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
                break;
            }
            const uint32_t left_byte = MEM8(left);
            const uint32_t right_byte = MEM8(right);
            _flag_a = left_byte << 24;
            _flag_b = right_byte << 24;
            _cf = (uint32_t)(left_byte < right_byte);
            _flag_k = FK_NARROW(FK_CMP, 24);
            if (left_byte != right_byte) {
                result = (left_byte < right_byte) ? UINT32_MAX : 1U;
                break;
            }
            if (left_byte == 0U) {
                result = 0U;
                _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
                break;
            }
            ++left;
            ++right;
        }
    }
    g_edx = left;
    g_ecx = right;
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041AB9F: CRT _isctype-style lookup over the byte and locale tables. */
void sub_0041AB9F(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x0041AB9F));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t character = MEM8(entry_esp + 4U);
        const uint32_t fallback_mask = MEM32(entry_esp + 8U);
        const uint32_t byte_mask = MEM8(entry_esp + 12U);
        const uint32_t ctype_address = UINT32_C(0x00918B21) + character;
        const uint32_t locale_address = UINT32_C(0x00424FC6) + character * 2U;

        g_ecx = (g_ecx & UINT32_C(0xFFFFFF00)) | byte_mask;
        g_eax = character;
        if (stack_range(ctype_address, 1U)) {
            const uint32_t ctype_bits = MEM8(ctype_address);
            _flag_a = ctype_bits << 24;
            _flag_b = byte_mask << 24;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);
            if ((ctype_bits & byte_mask) != 0U) {
                result = 1U;
            } else if (fallback_mask != 0U && stack_range(locale_address, 2U)) {
                const uint32_t locale_bits = MEM16(locale_address);
                result = ((locale_bits & fallback_mask) != 0U) ? 1U : 0U;
                _flag_a = result; _flag_b = result; _cf = 0U; _flag_k = FK_TEST;
            } else {
                result = 0U;
                _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
            }
        }
    }
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_0041AD69: resolve OEM, ANSI, default, or explicit codepage selection. */
void sub_0041AD69(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t status = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041AD69));
    mach_enter();
    if (stack_range(entry_esp, 8U))
        status = MEM32(entry_esp + 4U);
    if (stack_range(UINT32_C(0x009189BC), 4U))
        MEM32(UINT32_C(0x009189BC)) = 0U;

    _flag_a = status; _flag_b = UINT32_MAX - 1U;
    _cf = (uint32_t)(status < UINT32_MAX - 1U); _flag_k = FK_CMP;
    if (status == UINT32_MAX - 1U) {
        if (stack_range(UINT32_C(0x009189BC), 4U))
            MEM32(UINT32_C(0x009189BC)) = 1U;
        result = spinwin_call_import_slot(UINT32_C(0x0041D034), 0, NULL);
        RECOMP_FLAGS_IN();
    } else {
        _flag_a = status; _flag_b = UINT32_MAX - 2U;
        _cf = (uint32_t)(status < UINT32_MAX - 2U); _flag_k = FK_CMP;
        if (status == UINT32_MAX - 2U) {
            if (stack_range(UINT32_C(0x009189BC), 4U))
                MEM32(UINT32_C(0x009189BC)) = 1U;
            result = spinwin_call_import_slot(UINT32_C(0x0041D038), 0, NULL);
            RECOMP_FLAGS_IN();
        } else {
            _flag_a = status; _flag_b = UINT32_MAX - 3U;
            _cf = (uint32_t)(status < UINT32_MAX - 3U); _flag_k = FK_CMP;
            if (status == UINT32_MAX - 3U) {
                result = stack_range(UINT32_C(0x009189EC), 4U)
                    ? MEM32(UINT32_C(0x009189EC)) : 0U;
                if (stack_range(UINT32_C(0x009189BC), 4U))
                    MEM32(UINT32_C(0x009189BC)) = 1U;
            } else result = status;
        }
    }
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041ABD0: initialize locale/codepage state and rebuild CRT maps. */
void sub_0041ABD0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx, saved_esi = g_esi;
    const uint32_t saved_edi = g_edi, saved_ebp = g_ebp;
    uint32_t frame_ebp = 0U, cpinfo = 0U, codepage = 0U, result = 0U;
    uint32_t selected = UINT32_MAX;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041ABD0));
    mach_enter();
    if (entry_esp >= 0x2CU && stack_range(entry_esp, 8U)) {
        frame_ebp = entry_esp - 4U;
        valid = stack_range(frame_ebp - 0x28U, 0x30U) &&
                stack_range(frame_ebp, 8U);
    }

    if (valid) {
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 0x1CU) = saved_ebx;
        MEM32(frame_ebp - 0x20U) = saved_esi;
        MEM32(frame_ebp - 0x24U) = saved_edi;
        cpinfo = frame_ebp - 0x18U;
        g_ebp = frame_ebp;
        g_esp = frame_ebp - 0x24U;
        g_ebx = 0U; g_esi = 0U; g_edi = 0U;

        {
            const uint32_t status = MEM32(entry_esp + 4U);
            codepage = hle_call_guest(UINT32_C(0x0041AD69), 1, &status);
            RECOMP_FLAGS_IN();
        }
        g_esi = codepage;
        MEM32(entry_esp + 4U) = codepage;

        const uint32_t active_cp = stack_range(
            UINT32_C(0x00918A0C), 4U)
            ? MEM32(UINT32_C(0x00918A0C)) : 0U;
        _flag_a = codepage; _flag_b = active_cp;
        _cf = (uint32_t)(codepage < active_cp); _flag_k = FK_CMP;
        if (codepage == active_cp) {
            result = 0U;
            goto done;
        }

        if (codepage == 0U) {
            (void)hle_call_guest(UINT32_C(0x0041ADE6), 0, NULL);
            RECOMP_FLAGS_IN();
            (void)hle_call_guest(UINT32_C(0x0041AE0F), 0, NULL);
            RECOMP_FLAGS_IN();
            result = 0U;
            goto done;
        }

        /* Eight precomputed descriptors, each containing a key and four ranges. */
        if (stack_range(UINT32_C(0x00425600), 8U * 0x30U)) {
            for (uint32_t i = 0U; i < 8U; ++i) {
                const uint32_t record = UINT32_C(0x00425600) + i * 0x30U;
                _flag_a = MEM32(record); _flag_b = codepage;
                _cf = (uint32_t)(_flag_a < _flag_b); _flag_k = FK_CMP;
                if (MEM32(record) == codepage) {
                    selected = i;
                    break;
                }
            }
        }

        if (selected != UINT32_MAX) {
            const uint32_t record =
                UINT32_C(0x00425600) + selected * 0x30U;
            const uint32_t ranges = record + 0x10U;
            const uint32_t mask = stack_range(
                UINT32_C(0x004255F8) + selected, 1U)
                ? MEM8(UINT32_C(0x004255F8) + selected) : 0U;
            if (stack_range(UINT32_C(0x00918B20), 0x41U))
                memset(hle_ptr(UINT32_C(0x00918B20)), 0, 0x41U);

            for (uint32_t pair = 0U; pair < 4U; ++pair) {
                const uint32_t base = ranges + pair * 8U;
                if (!stack_range(base, 8U) || MEM8(base) == 0U) break;
                for (uint32_t off = 0U; off < 8U; off += 2U) {
                    const uint32_t first = MEM8(base + off);
                    const uint32_t last = MEM8(base + off + 1U);
                    if (first == 0U || last == 0U) break;
                    if (first <= last) {
                        for (uint32_t v = first; v <= last; ++v) {
                            const uint32_t a = UINT32_C(0x00918B21) + v;
                            if (stack_range(a, 1U)) MEM8(a) |= (uint8_t)mask;
                        }
                    }
                }
            }
            if (stack_range(UINT32_C(0x00918A1C), 4U))
                MEM32(UINT32_C(0x00918A1C)) = 1U;
            if (stack_range(UINT32_C(0x00918A0C), 4U))
                MEM32(UINT32_C(0x00918A0C)) = codepage;
            {
                const uint32_t arg = codepage;
                const uint32_t lcid =
                    hle_call_guest(UINT32_C(0x0041ADB3), 1, &arg);
                RECOMP_FLAGS_IN();
                if (stack_range(UINT32_C(0x00918C24), 4U))
                    MEM32(UINT32_C(0x00918C24)) = lcid;
            }
            if (stack_range(UINT32_C(0x00918A10), 12U) &&
                stack_range(record + 4U, 12U))
                memcpy(hle_ptr(UINT32_C(0x00918A10)),
                       hle_ptr(record + 4U), 12U);
            (void)hle_call_guest(UINT32_C(0x0041AE0F), 0, NULL);
            RECOMP_FLAGS_IN();
            result = 0U;
            goto done;
        }

        if (stack_range(cpinfo, 20U))
            memset(hle_ptr(cpinfo), 0, 20U);
        {
            const uint32_t args[2] = {codepage, cpinfo};
            const uint32_t got_info = spinwin_call_import_slot(
                UINT32_C(0x0041D03C), 2, args);
            RECOMP_FLAGS_IN();
            _flag_a = got_info; _flag_b = 1U;
            _cf = (uint32_t)(got_info < 1U); _flag_k = FK_CMP;
            if (got_info != 1U) {
                const uint32_t selector = stack_range(
                    UINT32_C(0x009189BC), 4U)
                    ? MEM32(UINT32_C(0x009189BC)) : 0U;
                if (selector != 0U) {
                    result = UINT32_MAX;
                    goto done;
                }
                (void)hle_call_guest(UINT32_C(0x0041ADE6), 0, NULL);
                RECOMP_FLAGS_IN();
                (void)hle_call_guest(UINT32_C(0x0041AE0F), 0, NULL);
                RECOMP_FLAGS_IN();
                result = 0U;
                goto done;
            }
        }

        if (stack_range(UINT32_C(0x00918B20), 0x41U))
            memset(hle_ptr(UINT32_C(0x00918B20)), 0, 0x41U);
        if (stack_range(UINT32_C(0x00918A0C), 4U))
            MEM32(UINT32_C(0x00918A0C)) = codepage;
        if (stack_range(UINT32_C(0x00918C24), 4U))
            MEM32(UINT32_C(0x00918C24)) = 0U;

        if (MEM32(cpinfo) > 1U) {
            for (uint32_t pair = 0U; pair < 6U; ++pair) {
                const uint32_t first = MEM8(cpinfo + 6U + pair * 2U);
                const uint32_t last = MEM8(cpinfo + 7U + pair * 2U);
                if (first == 0U || last == 0U) break;
                if (first <= last) {
                    for (uint32_t v = first; v <= last; ++v) {
                        const uint32_t a = UINT32_C(0x00918B21) + v;
                        if (stack_range(a, 1U)) MEM8(a) |= 0x04U;
                    }
                }
            }
            for (uint32_t v = 1U; v <= 0xFFU; ++v) {
                const uint32_t a = UINT32_C(0x00918B21) + v;
                if (stack_range(a, 1U)) MEM8(a) |= 0x08U;
            }
            {
                const uint32_t arg = codepage;
                const uint32_t lcid =
                    hle_call_guest(UINT32_C(0x0041ADB3), 1, &arg);
                RECOMP_FLAGS_IN();
                if (stack_range(UINT32_C(0x00918C24), 4U))
                    MEM32(UINT32_C(0x00918C24)) = lcid;
            }
            if (stack_range(UINT32_C(0x00918A1C), 4U))
                MEM32(UINT32_C(0x00918A1C)) = 1U;
        } else if (stack_range(UINT32_C(0x00918A1C), 4U)) {
            MEM32(UINT32_C(0x00918A1C)) = 0U;
        }
        if (stack_range(UINT32_C(0x00918A10), 12U))
            memset(hle_ptr(UINT32_C(0x00918A10)), 0, 12U);
        (void)hle_call_guest(UINT32_C(0x0041AE0F), 0, NULL);
        RECOMP_FLAGS_IN();
        result = 0U;
    }

done:
    g_eax = result;
    if (valid) {
        g_ebx = saved_ebx; g_esi = saved_esi; g_edi = saved_edi;
        g_ebp = MEM32(frame_ebp);
    } else g_ebp = saved_ebp;
    g_esp = entry_esp + 4U;
    _flag_a = result; _flag_b = result; _cf = 0U; _flag_k = FK_TEST;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041ADB3: map four CRT error constants to their internal values. */
void sub_0041ADB3(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x0041ADB3));
    mach_enter();
    if (stack_range(entry_esp, 8U)) {
        const uint32_t input = MEM32(entry_esp + 4U);
        uint32_t adjusted = input - UINT32_C(0x3A4);
        _flag_a = adjusted; _flag_b = 0U; _cf = 0U; _flag_k = FK_CMP;
        if (adjusted == 0U) {
            result = UINT32_C(0x411);
        } else {
            adjusted -= 4U;
            _flag_a = adjusted;
            if (adjusted == 0U) {
                result = UINT32_C(0x804);
            } else {
                adjusted -= UINT32_C(0xD);
                _flag_a = adjusted;
                if (adjusted == 0U) {
                    result = UINT32_C(0x412);
                } else {
                    adjusted -= 1U;
                    _flag_a = adjusted;
                    if (adjusted == 0U) result = UINT32_C(0x404);
                    else {
                        result = 0U;
                        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
                    }
                }
            }
        }
    }
    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041ADE6: reset the CRT byte-classification table and state globals. */
void sub_0041ADE6(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041ADE6));
    mach_enter();
    if (stack_range(UINT32_C(0x00918B20), 0x101U))
        memset(hle_ptr(UINT32_C(0x00918B20)), 0, 0x101U);
    if (stack_range(UINT32_C(0x00918A0C), 4U))
        MEM32(UINT32_C(0x00918A0C)) = 0U;
    if (stack_range(UINT32_C(0x00918A10), 12U))
        memset(hle_ptr(UINT32_C(0x00918A10)), 0, 12U);
    if (stack_range(UINT32_C(0x00918A1C), 4U))
        MEM32(UINT32_C(0x00918A1C)) = 0U;
    if (stack_range(UINT32_C(0x00918C24), 4U))
        MEM32(UINT32_C(0x00918C24)) = 0U;
    g_eax = 0U;
    g_ecx = 0U;
    g_edi = saved_edi;
    _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041AFB0: lazily resolve the user32 message-box/window functions.
 * The three function pointers are cached at 0x009189C0..0x009189C8.
 */
void sub_0041AFB0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t result = 0U;
    uint32_t owner = 0U;
    uint32_t message_box = 0U;
    uint32_t active_window = 0U;
    uint32_t last_active_popup = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid_args = 0;

    RECOMP_ENTER(UINT32_C(0x0041AFB0));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t text = MEM32(entry_esp + 4U);
        const uint32_t caption = MEM32(entry_esp + 8U);
        const uint32_t type = MEM32(entry_esp + 12U);
        valid_args = 1;

        message_box = MEM32(UINT32_C(0x009189C0));
        _flag_a = message_box;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;

        if (message_box == 0U) {
            const uint32_t module_name = UINT32_C(0x0041D97C);
            const uint32_t module = spinwin_call_import_slot(
                UINT32_C(0x0041D030), 1, &module_name);
            RECOMP_FLAGS_IN();

            _flag_a = module;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;

            if (module != 0U) {
                const uint32_t get_proc_address =
                    stack_range(UINT32_C(0x0041D0E0), 4U)
                    ? MEM32(UINT32_C(0x0041D0E0)) : 0U;
                const uint32_t message_box_args[2] = {
                    module, UINT32_C(0x0041D970)
                };
                message_box = get_proc_address != 0U
                    ? hle_call_guest(get_proc_address, 2, message_box_args)
                    : 0U;
                RECOMP_FLAGS_IN();
                MEM32(UINT32_C(0x009189C0)) = message_box;

                _flag_a = message_box;
                _flag_b = message_box;
                _cf = 0U;
                _flag_k = FK_TEST;
                if (message_box != 0U) {
                    const uint32_t active_args[2] = {
                        module, UINT32_C(0x0041D960)
                    };
                    const uint32_t popup_args[2] = {
                        module, UINT32_C(0x0041D94C)
                    };
                    active_window = get_proc_address != 0U
                        ? hle_call_guest(get_proc_address, 2, active_args)
                        : 0U;
                    RECOMP_FLAGS_IN();
                    MEM32(UINT32_C(0x009189C4)) = active_window;

                    last_active_popup = get_proc_address != 0U
                        ? hle_call_guest(get_proc_address, 2, popup_args)
                        : 0U;
                    RECOMP_FLAGS_IN();
                    MEM32(UINT32_C(0x009189C8)) = last_active_popup;
                }
            } else {
                message_box = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        }

        if (message_box != 0U) {
            active_window = MEM32(UINT32_C(0x009189C4));
            if (active_window != 0U) {
                owner = hle_call_guest(active_window, 0, NULL);
                RECOMP_FLAGS_IN();
                _flag_a = owner;
                _flag_b = owner;
                _cf = 0U;
                _flag_k = FK_TEST;

                if (owner != 0U) {
                    last_active_popup = MEM32(UINT32_C(0x009189C8));
                    if (last_active_popup != 0U) {
                        owner = hle_call_guest(
                            last_active_popup, 1, &owner);
                        RECOMP_FLAGS_IN();
                    }
                }
            }

            {
                const uint32_t message_args[4] = {
                    owner, text, caption, type
                };
                result = hle_call_guest(message_box, 4, message_args);
                RECOMP_FLAGS_IN();
            }
        }
    }

    g_eax = valid_args ? result : 0U;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    if (result == 0U) {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    RECOMP_FLAGS_OUT();
}


/* sub_0041B040: bounded strncpy, including NUL padding when source ends early. */
void sub_0041B040(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x0041B040));
    mach_enter();
    if (stack_range(entry_esp, 16U)) {
        const uint32_t destination = MEM32(entry_esp + 4U);
        const uint32_t source = MEM32(entry_esp + 8U);
        const uint32_t count = MEM32(entry_esp + 12U);
        if (count == 0U) {
            result = destination;
            _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
        } else if (stack_range(destination, count)) {
            uint32_t copied = 0U;
            int terminated = 0;
            for (; copied < count; ++copied) {
                const uint64_t address = (uint64_t)source + copied;
                if (address > UINT32_MAX || !stack_range((uint32_t)address, 1U)) {
                    terminated = -1;
                    break;
                }
                if (MEM8((uint32_t)address) == 0U) {
                    terminated = 1;
                    break;
                }
            }
            if (terminated >= 0) {
                for (uint32_t i = 0U; i < copied; ++i)
                    MEM8(destination + i) = MEM8(source + i);
                if (terminated == 1) {
                    for (uint32_t i = copied; i < count; ++i)
                        MEM8(destination + i) = 0U;
                }
                g_ecx = 0U;
                g_esi = source + copied + (terminated == 1 ? 1U : 0U);
                g_edi = destination + count;
                result = destination;
                _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
            }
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



void sub_0041B4AB(void);
void sub_0041B677(void);

/* Reproduce the native stack-probe allocations within the guest stack. */
static uint32_t spinwin_locale_stack_alloc(uint32_t *stack_top,
                                           uint32_t bytes)
{
    if (stack_top == NULL || bytes == 0U || *stack_top < bytes)
        return 0U;
    const uint32_t address = *stack_top - bytes;
    if (!stack_range(address, bytes))
        return 0U;
    *stack_top = address;
    g_esp = address;
    return address;
}

/*
 * sub_0041B13E: locale character-type query wrapper.
 *
 * Cache GetStringTypeW availability separately from the ANSI fallback.
 * ANSI calls retain the supplied LCID (or the CRT's cached default); wide
 * calls first size and then fill a stack-backed UTF-16 buffer with
 * MultiByteToWideChar before dispatching GetStringTypeW.
 */
void sub_0041B13E(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t frame_ebp = 0U, temp_stack_top = 0U;
    uint32_t type = 0U, source = 0U, source_count = 0U, output = 0U;
    uint32_t codepage = 0U, locale = 0U, wide_mode = 0U;
    uint32_t state = 0U, result = 0U, wide_source_count = 0U;
    uint32_t wide_source = 0U, mb_flags = 1U;
    uint32_t probe_storage = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0, failed = 0;

    RECOMP_ENTER(UINT32_C(0x0041B13E));
    mach_enter();

    /*
     * Native frame: EBP-34h is the saved-register/SEH floor, and EBP-1Ch
     * is the scratch WORD used while probing the two Win32 entry points.
     */
    if (entry_esp >= 0x38U &&
        stack_range(entry_esp, 0x20U) &&
        stack_range(entry_esp - 0x38U, 0x38U)) {
        frame_ebp = entry_esp - 4U;
        temp_stack_top = frame_ebp - 0x34U;
        probe_storage = frame_ebp - 0x1CU;
        type = MEM32(entry_esp + 4U);
        source = MEM32(entry_esp + 8U);
        source_count = MEM32(entry_esp + 0x0CU);
        output = MEM32(entry_esp + 0x10U);
        codepage = MEM32(entry_esp + 0x14U);
        locale = MEM32(entry_esp + 0x18U);
        wide_mode = MEM32(entry_esp + 0x1CU);
        MEM16(probe_storage) = 0U;
        g_ebp = frame_ebp;
        g_ebx = 0U;
        g_esi = 1U;
        g_edi = 0U;
        g_esp = temp_stack_top;
        valid = 1;
    }

    if (valid) {
        state = stack_range(SPINWIN_LOCALE_CHARACTER_TYPE_STATE, 4U)
            ? MEM32(SPINWIN_LOCALE_CHARACTER_TYPE_STATE) : 0U;

        if (state == 0U) {
            const uint32_t wide_probe[4] = {
                1U, UINT32_C(0x0041D98C), 1U, probe_storage
            };
            result = spinwin_call_import_slot(
                SPINWIN_GET_STRING_TYPE_W_IAT, 4, wide_probe);
            RECOMP_FLAGS_IN();
            if (result != 0U) {
                state = 1U;
            } else {
                const uint32_t ansi_probe[5] = {
                    0U, 1U, UINT32_C(0x0041D988), 1U, probe_storage
                };
                result = spinwin_call_import_slot(
                    SPINWIN_GET_STRING_TYPE_A_IAT, 5, ansi_probe);
                RECOMP_FLAGS_IN();
                if (result != 0U)
                    state = 2U;
                else
                    failed = 1;
            }
            if (state != 0U &&
                stack_range(SPINWIN_LOCALE_CHARACTER_TYPE_STATE, 4U))
                MEM32(SPINWIN_LOCALE_CHARACTER_TYPE_STATE) = state;
        }

        if (!failed && state == 2U) {
            if (locale == 0U &&
                stack_range(SPINWIN_LOCALE_CHARACTER_TYPE_LCID, 4U))
                locale = MEM32(SPINWIN_LOCALE_CHARACTER_TYPE_LCID);
            const uint32_t ansi_args[5] = {
                locale, type, source, source_count, output
            };
            result = spinwin_call_import_slot(
                SPINWIN_GET_STRING_TYPE_A_IAT, 5, ansi_args);
            RECOMP_FLAGS_IN();
        } else if (!failed && state == 1U) {
            if (codepage == 0U &&
                stack_range(SPINWIN_LOCALE_CODEPAGE, 4U))
                codepage = MEM32(SPINWIN_LOCALE_CODEPAGE);
            mb_flags = wide_mode != 0U ? 9U : 1U;

            {
                const uint32_t query_args[6] = {
                    codepage, mb_flags, source, source_count, 0U, 0U
                };
                wide_source_count = spinwin_call_import_slot(
                    SPINWIN_MULTI_BYTE_TO_WIDE_IAT, 6, query_args);
                RECOMP_FLAGS_IN();
            }

            if (wide_source_count == 0U) {
                failed = 1;
            } else {
                const uint64_t bytes =
                    ((uint64_t)wide_source_count * 2U + 3U) & ~UINT64_C(3);
                if (bytes == 0U || bytes > UINT32_MAX) {
                    failed = 1;
                } else {
                    wide_source = spinwin_locale_stack_alloc(
                        &temp_stack_top, (uint32_t)bytes);
                    if (wide_source == 0U)
                        failed = 1;
                    else
                        memset(hle_ptr(wide_source), 0, (size_t)bytes);
                }
            }

            if (!failed) {
                const uint32_t convert_args[6] = {
                    codepage, 1U, source, source_count,
                    wide_source, wide_source_count
                };
                result = spinwin_call_import_slot(
                    SPINWIN_MULTI_BYTE_TO_WIDE_IAT, 6, convert_args);
                RECOMP_FLAGS_IN();
                if (result == 0U)
                    failed = 1;
            }

            if (!failed) {
                const uint32_t wide_args[4] = {
                    type, wide_source, result, output
                };
                result = spinwin_call_import_slot(
                    SPINWIN_GET_STRING_TYPE_W_IAT, 4, wide_args);
                RECOMP_FLAGS_IN();
            }
        } else if (!failed) {
            failed = 1;
        }
    } else {
        failed = 1;
    }

    if (failed) {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    if (stack_range(g_fs_base, 4U))
        g_ecx = MEM32(g_fs_base);
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041B287: locale case/character mapping backend.
 *
 * The CRT probes LCMapStringW once. If the wide API is unavailable it records
 * state 2 and forwards all later conversions through LCMapStringA. When the
 * wide API is available, input bytes are converted to UTF-16, mapped, then
 * converted back to the active codepage (or emitted as an LCMAP_SORTKEY).
 *
 * The original uses stack probes and an SEH frame for its two temporary
 * buffers. This HLE reserves the same aligned sizes below the guest frame and
 * releases them together at the common epilogue; API-visible pointers,
 * lengths, flags, and return values are preserved.
 */
void sub_0041B287(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t locale = 0U, map_flags = 0U, source = 0U;
    uint32_t source_length = 0U, destination = 0U, destination_length = 0U;
    uint32_t codepage = 0U, wide_mode = 0U, state = 0U, result = 0U;
    uint32_t wide_source = 0U, wide_destination = 0U;
    uint32_t wide_source_count = 0U, mapped_count = 0U, mapped_result = 0U;
    uint32_t frame_ebp = 0U, temp_stack_top = 0U;
    uint32_t mb_flags = 1U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0, failed = 0;

    RECOMP_ENTER(UINT32_C(0x0041B287));
    mach_enter();

    if (entry_esp >= 0x3CU &&
        stack_range(entry_esp, 0x24U) &&
        stack_range(entry_esp - 0x3CU, 0x38U)) {
        frame_ebp = entry_esp - 4U;
        temp_stack_top = frame_ebp - 0x38U;
        g_ebp = frame_ebp;
        g_esp = temp_stack_top;
        locale = MEM32(entry_esp + 4U);
        map_flags = MEM32(entry_esp + 8U);
        source = MEM32(entry_esp + 0x0CU);
        source_length = MEM32(entry_esp + 0x10U);
        destination = MEM32(entry_esp + 0x14U);
        destination_length = MEM32(entry_esp + 0x18U);
        codepage = MEM32(entry_esp + 0x1CU);
        wide_mode = MEM32(entry_esp + 0x20U);
        valid = 1;
    }

    if (valid) {
        state = stack_range(SPINWIN_LOCALE_CONVERSION_STATE, 4U)
            ? MEM32(SPINWIN_LOCALE_CONVERSION_STATE) : 0U;

        if (state == 0U) {
            const uint32_t wide_probe[6] = {
                0U, 0x100U, UINT32_C(0x0041D98C), 1U, 0U, 0U
            };
            result = spinwin_call_import_slot(
                SPINWIN_LC_MAP_STRING_W_IAT, 6, wide_probe);
            RECOMP_FLAGS_IN();
            if (result != 0U) {
                state = 1U;
                if (stack_range(SPINWIN_LOCALE_CONVERSION_STATE, 4U))
                    MEM32(SPINWIN_LOCALE_CONVERSION_STATE) = state;
            } else {
                const uint32_t ansi_probe[6] = {
                    0U, 0x100U, UINT32_C(0x0041D988), 1U, 0U, 0U
                };
                result = spinwin_call_import_slot(
                    SPINWIN_LC_MAP_STRING_A_IAT, 6, ansi_probe);
                RECOMP_FLAGS_IN();
                if (result != 0U) {
                    state = 2U;
                    if (stack_range(SPINWIN_LOCALE_CONVERSION_STATE, 4U))
                        MEM32(SPINWIN_LOCALE_CONVERSION_STATE) = state;
                } else {
                    failed = 1;
                }
            }
        }

        /* B2FD bounds positive lengths only after locale initialization. */
        if (!failed && (int32_t)source_length > 0) {
            const uint32_t length_args[2] = {source, source_length};
            if (spinwin_call_hle_frame(
                    sub_0041B4AB, UINT32_C(0x0041B302),
                    length_args, 2U)) {
                RECOMP_FLAGS_IN();
                source_length = g_eax;
                MEM32(entry_esp + 0x10U) = source_length;
            } else {
                failed = 1;
            }
        }

        if (!failed && state == 2U) {
            const uint32_t map_args[6] = {
                locale, map_flags, source, source_length,
                destination, destination_length
            };
            result = spinwin_call_import_slot(
                SPINWIN_LC_MAP_STRING_A_IAT, 6, map_args);
            RECOMP_FLAGS_IN();
        } else if (!failed && state == 1U) {
            uint64_t buffer_bytes;

            if (codepage == 0U &&
                stack_range(SPINWIN_LOCALE_CODEPAGE, 4U))
                codepage = MEM32(SPINWIN_LOCALE_CODEPAGE);
            mb_flags = wide_mode != 0U ? 9U : 1U;

            {
                const uint32_t query_args[6] = {
                    codepage, mb_flags, source, source_length, 0U, 0U
                };
                wide_source_count = spinwin_call_import_slot(
                    SPINWIN_MULTI_BYTE_TO_WIDE_IAT, 6, query_args);
                RECOMP_FLAGS_IN();
            }
            if (wide_source_count == 0U) {
                failed = 1;
            } else {
                buffer_bytes = (uint64_t)wide_source_count * 2U + 3U;
                buffer_bytes &= ~UINT64_C(3);
                if (buffer_bytes > UINT32_MAX) {
                    failed = 1;
                } else {
                    wide_source = spinwin_locale_stack_alloc(
                        &temp_stack_top, (uint32_t)buffer_bytes);
                    if (wide_source == 0U)
                        failed = 1;
                }
            }

            if (!failed) {
                const uint32_t convert_args[6] = {
                    codepage, 1U, source, source_length,
                    wide_source, wide_source_count
                };
                result = spinwin_call_import_slot(
                    SPINWIN_MULTI_BYTE_TO_WIDE_IAT, 6, convert_args);
                RECOMP_FLAGS_IN();
                if (result == 0U)
                    failed = 1;
            }

            if (!failed) {
                const uint32_t map_query_args[6] = {
                    locale, map_flags, wide_source, wide_source_count,
                    0U, 0U
                };
                mapped_count = spinwin_call_import_slot(
                    SPINWIN_LC_MAP_STRING_W_IAT, 6, map_query_args);
                RECOMP_FLAGS_IN();
                if (mapped_count == 0U)
                    failed = 1;
            }

            if (!failed && (map_flags & 0x400U) != 0U) {
                if (destination_length == 0U) {
                    result = mapped_count;
                } else if (mapped_count > destination_length) {
                    failed = 1;
                } else {
                    const uint32_t sort_key_args[6] = {
                        locale, map_flags, wide_source, wide_source_count,
                        destination, destination_length
                    };
                    result = spinwin_call_import_slot(
                        SPINWIN_LC_MAP_STRING_W_IAT, 6, sort_key_args);
                    RECOMP_FLAGS_IN();
                    if (result == 0U)
                        failed = 1;
                }
            } else if (!failed) {
                buffer_bytes = (uint64_t)mapped_count * 2U + 3U;
                buffer_bytes &= ~UINT64_C(3);
                if (buffer_bytes > UINT32_MAX) {
                    failed = 1;
                } else {
                    wide_destination = spinwin_locale_stack_alloc(
                        &temp_stack_top, (uint32_t)buffer_bytes);
                    if (wide_destination == 0U)
                        failed = 1;
                }

                if (!failed) {
                    const uint32_t map_args[6] = {
                        locale, map_flags, wide_source, wide_source_count,
                        wide_destination, mapped_count
                    };
                    mapped_result = spinwin_call_import_slot(
                        SPINWIN_LC_MAP_STRING_W_IAT, 6, map_args);
                    RECOMP_FLAGS_IN();
                    if (mapped_result == 0U)
                        failed = 1;
                }

                if (!failed) {
                    const uint32_t narrow_args[8] = {
                        codepage, 0x220U, wide_destination, mapped_result,
                        destination_length != 0U ? destination : 0U,
                        destination_length, 0U, 0U
                    };
                    result = spinwin_call_import_slot(
                        SPINWIN_WIDE_TO_MULTI_BYTE_IAT, 8, narrow_args);
                    RECOMP_FLAGS_IN();
                    if (result == 0U)
                        failed = 1;
                }
            }
        } else if (!failed) {
            failed = 1;
        }
    } else {
        failed = 1;
    }

    /* The native shared epilogue discards both probed stack buffers at once. */
    g_esp = temp_stack_top;

    if (failed) {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    if (stack_range(g_fs_base, 4U))
        g_ecx = MEM32(g_fs_base);
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_0041AE0F: build the 256-entry locale case map and character flags.
 *
 * GetCPInfo supplies the codepage lead-byte ranges. The helper then creates
 * an identity byte table (with NUL and lead bytes replaced by spaces),
 * obtains CT_CTYPE1 flags through sub_0041B13E, and uses sub_0041B287 twice
 * to build the lower- and uppercase maps. If GetCPInfo fails, the native
 * routine falls back to ASCII A-Z/a-z only.
 */
void sub_0041AE0F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t frame_ebp = 0U;
    uint32_t cpinfo = 0U, class_table = 0U;
    uint32_t upper_table = 0U, lower_table = 0U, source_table = 0U;
    uint32_t codepage = 0U, locale = 0U, cpinfo_result = 0U;
    uint32_t result = 0x100U;
    uint32_t _cf = 0U, _flag_a = 0x100U, _flag_b = 0x100U;
    uint32_t _flag_k = FK_CMP;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041AE0F));
    mach_enter();

    if (entry_esp >= 0x51CU &&
        stack_range(entry_esp, 4U) &&
        stack_range(entry_esp - 0x51CU, 0x51CU)) {
        frame_ebp = entry_esp - 4U;
        cpinfo = frame_ebp - 0x14U;
        class_table = frame_ebp - 0x514U;
        upper_table = frame_ebp - 0x314U;
        lower_table = frame_ebp - 0x214U;
        source_table = frame_ebp - 0x114U;
        codepage = stack_range(SPINWIN_LOCALE_CODEPAGE_GLOBAL, 4U)
            ? MEM32(SPINWIN_LOCALE_CODEPAGE_GLOBAL) : 0U;
        locale = stack_range(SPINWIN_LOCALE_LCID_GLOBAL, 4U)
            ? MEM32(SPINWIN_LOCALE_LCID_GLOBAL) : 0U;

        /* PUSH EBP / MOV EBP,ESP / SUB ESP,514h / PUSH ESI. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 0x518U) = saved_esi;
        g_ebp = frame_ebp;
        g_esi = 0x100U;
        g_esp = frame_ebp - 0x518U;
        memset(hle_ptr(class_table), 0, 0x400U);
        memset(hle_ptr(cpinfo), 0, 20U);

        {
            const uint32_t cpinfo_args[2] = {codepage, cpinfo};
            cpinfo_result = spinwin_call_import_slot(
                SPINWIN_GET_CP_INFO_IAT, 2, cpinfo_args);
            RECOMP_FLAGS_IN();
        }

        if (cpinfo_result == 1U) {
            /* Build the complete byte identity table, then substitute space
             * for byte zero and every codepage lead byte. */
            for (uint32_t i = 0U; i < 256U; ++i)
                MEM8(source_table + i) = (uint8_t)i;
            MEM8(source_table) = (uint8_t)' ';

            for (uint32_t pair = 0U; pair < 6U; ++pair) {
                const uint32_t first = MEM8(cpinfo + 6U + pair * 2U);
                const uint32_t last = MEM8(cpinfo + 7U + pair * 2U);
                if (first == 0U)
                    break;
                if (first <= last) {
                    for (uint32_t byte = first; byte <= last; ++byte)
                        MEM8(source_table + byte) = (uint8_t)' ';
                }
            }

            {
                const uint32_t ctype_args[7] = {
                    1U, source_table, 0x100U, class_table,
                    codepage, locale, 0U
                };
                (void)hle_call_guest(
                    UINT32_C(0x0041B13E), 7, ctype_args);
                RECOMP_FLAGS_IN();
            }

            {
                const uint32_t lower_args[8] = {
                    locale, 0x100U, source_table, 0x100U,
                    lower_table, 0x100U, codepage, 0U
                };
                (void)hle_call_guest(
                    UINT32_C(0x0041B287), 8, lower_args);
                RECOMP_FLAGS_IN();
            }

            {
                const uint32_t upper_args[8] = {
                    locale, 0x200U, source_table, 0x100U,
                    upper_table, 0x100U, codepage, 0U
                };
                (void)hle_call_guest(
                    UINT32_C(0x0041B287), 8, upper_args);
                RECOMP_FLAGS_IN();
            }

            /* The native loop reads one WORD of ctype data per byte. Upper
             * entries use the lower map; lower entries use the upper map. */
            for (uint32_t i = 0U; i < 256U; ++i) {
                const uint32_t ctype = MEM16(class_table + i * 2U);
                g_edx = (g_edx & 0xFFFF0000U) | ctype;
                if ((ctype & 1U) != 0U) {
                    const uint32_t flag_address =
                        SPINWIN_LOCALE_CLASS_FLAGS + i;
                    if (stack_range(flag_address, 1U))
                        MEM8(flag_address) |= 0x10U;
                    MEM8(SPINWIN_LOCALE_CASE_MAP + i) =
                        MEM8(lower_table + i);
                } else if ((ctype & 2U) != 0U) {
                    const uint32_t flag_address =
                        SPINWIN_LOCALE_CLASS_FLAGS + i;
                    if (stack_range(flag_address, 1U))
                        MEM8(flag_address) |= 0x20U;
                    MEM8(SPINWIN_LOCALE_CASE_MAP + i) =
                        MEM8(upper_table + i);
                } else {
                    MEM8(SPINWIN_LOCALE_CASE_MAP + i) = 0U;
                }
            }

            /* INC ECX twice for each of the 256 WORD entries. */
            g_ecx = class_table + 0x200U;
        } else {
            /* GetCPInfo failure: the original takes its ASCII-only path. */
            for (uint32_t i = 0U; i < 256U; ++i) {
                if (i >= (uint32_t)'A' && i <= (uint32_t)'Z') {
                    const uint32_t flag_address =
                        SPINWIN_LOCALE_CLASS_FLAGS + i;
                    if (stack_range(flag_address, 1U))
                        MEM8(flag_address) |= 0x10U;
                    MEM8(SPINWIN_LOCALE_CASE_MAP + i) =
                        (uint8_t)(i + 0x20U);
                } else if (i >= (uint32_t)'a' &&
                           i <= (uint32_t)'z') {
                    const uint32_t flag_address =
                        SPINWIN_LOCALE_CLASS_FLAGS + i;
                    if (stack_range(flag_address, 1U))
                        MEM8(flag_address) |= 0x20U;
                    MEM8(SPINWIN_LOCALE_CASE_MAP + i) =
                        (uint8_t)(i - 0x20U);
                } else {
                    MEM8(SPINWIN_LOCALE_CASE_MAP + i) = 0U;
                }
            }
        }
        valid = 1;
    }

    if (!valid) {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        /* Both loops finish with CMP EAX,ESI (256 == 256). */
        _flag_a = 0x100U;
        _flag_b = 0x100U;
        _cf = 0U;
        _flag_k = FK_CMP;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_0041B44B: isolated exception-cleanup success leaf (PUSH 1; POP EAX; RET). */
void sub_0041B44B(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B44B));
    mach_enter();
    g_eax = 1U;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041B4AB: bounded string length, returning min(strlen, count). */
void sub_0041B4AB(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;
    uint32_t remaining = 0U;
    uint32_t end_byte = 0U;
    int terminated = 0;
    int invalid = 0;

    RECOMP_ENTER(UINT32_C(0x0041B4AB));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t source = MEM32(entry_esp + 4U);
        const uint32_t count = MEM32(entry_esp + 8U);
        remaining = count - 1U;

        for (uint32_t i = 0U; i < count; ++i) {
            const uint64_t address = (uint64_t)source + i;
            if (address > UINT32_MAX ||
                !stack_range((uint32_t)address, 1U)) {
                invalid = 1;
                break;
            }
            end_byte = MEM8((uint32_t)address);
            if (end_byte == 0U) {
                result = i;
                remaining = count - 1U - i;
                terminated = 1;
                break;
            }
        }

        if (!terminated && !invalid) {
            const uint64_t address = (uint64_t)source + count;
            if (address > UINT32_MAX ||
                !stack_range((uint32_t)address, 1U)) {
                invalid = 1;
            } else {
                end_byte = MEM8((uint32_t)address);
                result = count;
                remaining = UINT32_MAX;
            }
        }

        if (invalid) {
            result = 0U;
            remaining = UINT32_MAX;
            _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
        } else if (terminated) {
            const uint32_t cursor = source + result;
            _flag_a = cursor;
            _flag_b = source;
            _cf = (uint32_t)(cursor < source);
            _flag_k = FK_CMP;
        } else {
            _flag_a = end_byte << 24;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_CMP, 24);
        }
        g_ecx = remaining;
        g_edx = count;
    }

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041B4D6: checked unsigned DWORD addition; writes the wrapped sum. */
void sub_0041B4D6(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U, sum = 0U, destination = 0U;

    RECOMP_ENTER(UINT32_C(0x0041B4D6));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t left = MEM32(entry_esp + 4U);
        const uint32_t right = MEM32(entry_esp + 8U);
        destination = MEM32(entry_esp + 12U);
        sum = left + right;
        result = (sum < left || sum < right) ? 1U : 0U;
        if (stack_range(destination, 4U))
            MEM32(destination) = sum;

        if (sum < left) {
            _flag_a = sum;
            _flag_b = left;
            _cf = 1U;
        } else {
            _flag_a = sum;
            _flag_b = right;
            _cf = (uint32_t)(sum < right);
        }
        _flag_k = FK_CMP;
    }

    g_eax = result;
    g_ecx = sum;
    g_edx = destination;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041B4F7: add two little-endian three-DWORD (96-bit) values. */
void sub_0041B4F7(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U, high = 0U, destination = 0U;

    RECOMP_ENTER(UINT32_C(0x0041B4F7));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        destination = MEM32(entry_esp + 4U);
        const uint32_t source = MEM32(entry_esp + 8U);
        if (stack_range(destination, 12U) && stack_range(source, 12U)) {
            const uint32_t a0 = MEM32(destination);
            const uint32_t a1 = MEM32(destination + 4U);
            const uint32_t a2 = MEM32(destination + 8U);
            const uint32_t b0 = MEM32(source);
            const uint32_t b1 = MEM32(source + 4U);
            const uint32_t b2 = MEM32(source + 8U);
            const uint64_t low_sum = (uint64_t)a0 + b0;
            const uint64_t middle_sum =
                (uint64_t)a1 + b1 + (low_sum >> 32U);
            const uint64_t high_sum =
                (uint64_t)a2 + b2 + (middle_sum >> 32U);

            MEM32(destination) = (uint32_t)low_sum;
            MEM32(destination + 4U) = (uint32_t)middle_sum;
            MEM32(destination + 8U) = (uint32_t)high_sum;
            high = (uint32_t)high_sum;
            result = (uint32_t)(high_sum >> 32U);
            _flag_a = high;
            _flag_b = b2;
            _cf = result;
            _flag_k = FK_CMP;
            g_ecx = high;
            g_edx = destination + 8U;
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041B555: shift a little-endian three-DWORD value left by one bit. */
void sub_0041B555(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t pointer = 0U, middle_carry = 0U, high = 0U;

    RECOMP_ENTER(UINT32_C(0x0041B555));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        pointer = MEM32(entry_esp + 4U);
        if (stack_range(pointer, 12U)) {
            const uint32_t low = MEM32(pointer);
            const uint32_t middle = MEM32(pointer + 4U);
            const uint32_t old_high = MEM32(pointer + 8U);
            const uint32_t new_low = low << 1U;
            const uint32_t new_middle = (middle << 1U) | (low >> 31U);
            middle_carry = middle >> 31U;
            high = (old_high << 1U) | middle_carry;
            MEM32(pointer) = new_low;
            MEM32(pointer + 4U) = new_middle;
            MEM32(pointer + 8U) = high;
            _flag_a = high;
            _flag_b = middle_carry;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = pointer;
    g_ecx = high;
    g_edx = middle_carry;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041B583: shift a little-endian three-DWORD value right by one bit. */
void sub_0041B583(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t pointer = 0U, low = 0U, high = 0U;

    RECOMP_ENTER(UINT32_C(0x0041B583));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        pointer = MEM32(entry_esp + 4U);
        if (stack_range(pointer, 12U)) {
            const uint32_t old_low = MEM32(pointer);
            const uint32_t old_middle = MEM32(pointer + 4U);
            const uint32_t old_high = MEM32(pointer + 8U);
            low = (old_low >> 1U) | (old_middle << 31U);
            const uint32_t middle =
                (old_middle >> 1U) | (old_high << 31U);
            high = old_high >> 1U;
            MEM32(pointer) = low;
            MEM32(pointer + 4U) = middle;
            MEM32(pointer + 8U) = high;
            _flag_a = low;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
            g_ecx = low;
            g_edx = high;
        }
    }

    g_eax = pointer;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_00419A96: locale-table character-class lookup.
 *
 * Bytes below 0x100 use the 16-bit ctype entry directly. Larger values are
 * converted to one or two source bytes according to the high-byte marker in
 * the same table, then delegated to the CRT multibyte conversion helper.
 * This is the character-class dependency used by the B677 numeric parser.
 */
void sub_00419A96(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ecx = g_ecx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;
    uint32_t table = 0U;
    uint32_t character = 0U;
    uint32_t mask = 0U;
    uint32_t high_index = 0U;
    uint32_t output_address = 0U;
    uint32_t frame_ebp = 0U;
    uint32_t local_bytes = 0U;
    int valid_frame = 0;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x00419A96));
    mach_enter();

    valid_frame = entry_esp >= 8U &&
                  stack_range(entry_esp - 8U, 8U) &&
                  stack_range(entry_esp, 12U);
    if (valid_frame) {
        /* PUSH EBP; MOV EBP,ESP; PUSH ECX. */
        frame_ebp = entry_esp - 4U;
        local_bytes = entry_esp - 8U;
        MEM32(frame_ebp) = saved_ebp;
        MEM32(local_bytes) = saved_ecx;
        g_ebp = frame_ebp;
        g_esp = local_bytes;

        if (stack_range(UINT32_C(0x00424FBC), 4U)) {
            character = MEM32(entry_esp + 4U);
            mask = MEM32(entry_esp + 8U);
            table = MEM32(UINT32_C(0x00424FBC));
            valid = stack_range(table, 0x200U);
        }
    }

    if (valid && character <= UINT32_C(0xFF)) {
        const uint32_t entry = table + character * 2U;
        const uint32_t class_word = MEM16(entry);

        result = class_word & mask;
        g_ecx = table;
        _flag_a = class_word;
        _flag_b = mask;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else if (valid) {
        const int32_t shifted_character = (int32_t)character >> 8;
        high_index = (uint32_t)shifted_character & 0xFFU;
        const uint32_t marker_address = table + high_index * 2U + 1U;

        g_ecx = (uint32_t)shifted_character;
        g_edx = high_index;
        if (!stack_range(marker_address, 1U)) {
            valid = 0;
        } else {
            const int two_byte_sequence =
                (MEM8(marker_address) & 0x80U) != 0U;
            const uint32_t length = two_byte_sequence ? 2U : 1U;

            if (two_byte_sequence) {
                MEM8(local_bytes) = (uint8_t)(character >> 8U);
                MEM8(local_bytes + 1U) = (uint8_t)character;
                MEM8(local_bytes + 2U) = 0U;
            } else {
                MEM8(local_bytes) = (uint8_t)character;
                MEM8(local_bytes + 1U) = 0U;
            }

            output_address = frame_ebp + 0x0AU;
            if (stack_range(output_address, 2U)) {
                const uint32_t convert_args[7] = {
                    1U,
                    local_bytes,
                    length,
                    output_address,
                    0U,
                    0U,
                    1U
                };
                g_ecx = output_address;
                result = hle_call_guest(UINT32_C(0x0041B13E), 7,
                                        convert_args);

                /* The native caller tests the conversion return before it
                 * reads the 16-bit value from its overlapping stack slot. */
                if (result == 0U) {
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                } else {
                    const uint32_t converted_word = MEM16(output_address);
                    result = converted_word & mask;
                    _flag_a = converted_word;
                    _flag_b = mask;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                }
            } else {
                valid = 0;
            }
        }
    }

    if (!valid) {
        result = 0U;
        g_ecx = 0U;
        g_edx = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00419B0B: convert one character through the active CRT locale.
 *
 * The no-locale path folds ASCII uppercase directly. The locale path checks
 * the active ctype entry, determines whether the code point is represented
 * by one or two source bytes, and delegates the actual locale conversion to
 * the existing sub_0041B287 routine.
 */
void sub_00419B0B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ecx = g_ecx;
    uint32_t frame_ebp = 0U;
    uint32_t character = 0U;
    uint32_t result = 0U;
    uint32_t locale = 0U;
    uint32_t table = 0U;
    uint32_t high_index = 0U;
    uint32_t source_length = 0U;
    uint32_t output = 0U;
    uint32_t conversion_length = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid_frame = 0;
    int class_match = 0;

    RECOMP_ENTER(UINT32_C(0x00419B0B));
    mach_enter();

    if (entry_esp >= 16U &&
        stack_range(entry_esp, 8U) &&
        stack_range(entry_esp - 16U, 16U)) {
        frame_ebp = entry_esp - 4U;
        if (stack_range(frame_ebp + 8U, 4U) &&
            stack_range(frame_ebp - 4U, 4U)) {
            valid_frame = 1;
        }
    }

    if (valid_frame) {
        /* PUSH EBP / MOV EBP,ESP / PUSH ECX / PUSH EBX,ESI,EDI. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(frame_ebp - 4U) = saved_ecx;
        MEM32(frame_ebp - 8U) = saved_ebx;
        MEM32(frame_ebp - 0x0CU) = saved_esi;
        MEM32(frame_ebp - 0x10U) = saved_edi;
        g_ebp = frame_ebp;
        g_esp = frame_ebp - 0x10U;

        character = MEM32(frame_ebp + 8U);
        result = character;
        locale = stack_range(UINT32_C(0x009189DC), 4U)
            ? MEM32(UINT32_C(0x009189DC)) : 0U;

        if (locale == 0U) {
            /* The native fast path is a signed ASCII range check. */
            _flag_a = character;
            _flag_b = (uint32_t)'A';
            _cf = (uint32_t)((int32_t)character < (int32_t)'A');
            _flag_k = FK_CMP;
            if ((int32_t)character >= (int32_t)'A') {
                _flag_a = character;
                _flag_b = (uint32_t)'Z';
                _cf = (uint32_t)((int32_t)character < (int32_t)'Z');
                _flag_k = FK_CMP;
                if ((int32_t)character <= (int32_t)'Z') {
                    result = character + 0x20U;
                    _flag_a = character;
                    _flag_b = 0x20U;
                    _cf = (uint32_t)(result < character);
                    _flag_k = FK_ADD;
                }
            }
        } else {
            g_ebx = character;
            g_esi = 1U;
            g_edi = 0x100U;

            if ((int32_t)character < 0x100) {
                uint32_t max_char_size = 0U;
                if (stack_range(UINT32_C(0x00424FB0), 4U))
                    max_char_size = MEM32(UINT32_C(0x00424FB0));

                _flag_a = max_char_size;
                _flag_b = 1U;
                _cf = (uint32_t)(max_char_size < 1U);
                _flag_k = FK_CMP;

                if (max_char_size > 1U) {
                    const uint32_t class_args[2] = {character, 1U};
                    if (spinwin_call_hle_frame(
                            sub_00419A96, UINT32_C(0x00419B51),
                            class_args, 2U)) {
                        RECOMP_FLAGS_IN();
                        class_match = g_eax != 0U;
                    }
                } else if (stack_range(UINT32_C(0x00424FBC), 4U)) {
                    table = MEM32(UINT32_C(0x00424FBC));
                    const uint64_t class_address =
                        (uint64_t)table + (uint64_t)character * 2U;
                    if (table != 0U && class_address <= UINT32_MAX &&
                        stack_range((uint32_t)class_address, 1U)) {
                        const uint32_t class_byte =
                            MEM8((uint32_t)class_address);
                        class_match = (class_byte & 1U) != 0U;
                        _flag_a = class_byte;
                        _flag_b = 1U;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    }
                }

                if (!class_match) {
                    result = character;
                    goto sub_00419B0B_finish;
                }
            }

            if (stack_range(UINT32_C(0x00424FBC), 4U))
                table = MEM32(UINT32_C(0x00424FBC));
            if (table == 0U) {
                result = character;
                goto sub_00419B0B_finish;
            }

            high_index = ((uint32_t)((int32_t)character >> 8U)) & 0xFFU;
            const uint64_t marker_address =
                (uint64_t)table + (uint64_t)high_index * 2U + 1U;
            if (marker_address > UINT32_MAX ||
                !stack_range((uint32_t)marker_address, 1U) ||
                !stack_range(frame_ebp + 8U, 3U)) {
                result = character;
                goto sub_00419B0B_finish;
            }

            g_edx = table;
            g_ecx = high_index;
            if ((MEM8((uint32_t)marker_address) & 0x80U) != 0U) {
                /* DBCS input is stored high byte first, then low byte. */
                MEM8(frame_ebp + 8U) = (uint8_t)(character >> 8U);
                MEM8(frame_ebp + 9U) = (uint8_t)character;
                MEM8(frame_ebp + 0x0AU) = 0U;
                source_length = 2U;
            } else {
                MEM8(frame_ebp + 8U) = (uint8_t)character;
                MEM8(frame_ebp + 9U) = 0U;
                source_length = 1U;
            }

            output = frame_ebp - 4U;
            {
                const uint32_t convert_args[8] = {
                    locale,
                    0x100U,
                    frame_ebp + 8U,
                    source_length,
                    output,
                    3U,
                    0U,
                    1U
                };
                conversion_length = hle_call_guest(
                    UINT32_C(0x0041B287), 8, convert_args);
                RECOMP_FLAGS_IN();
            }

            _flag_a = conversion_length;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
            if (conversion_length == 0U) {
                result = character;
            } else {
                _flag_a = conversion_length;
                _flag_b = 1U;
                _cf = (uint32_t)(conversion_length < 1U);
                _flag_k = FK_CMP;
                if (conversion_length == 1U) {
                    result = MEM8(output);
                } else {
                    result = ((uint32_t)MEM8(output + 1U) << 8U) |
                             (uint32_t)MEM8(output);
                }
            }
        }
    }

sub_00419B0B_finish:
    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041B5B0: convert parser digits to a normalized 80-bit decimal value.
 * The caller supplies binary digit bytes (0..9), not ASCII, and guarantees
 * at least one nonzero digit after trimming trailing zeroes. */
void sub_0041B5B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result_eax = 0U;
    uint32_t result_ecx = 0U;
    uint32_t result_edx = 0U;
    uint32_t result_high = 0U;
    uint32_t result_exponent = UINT32_C(0x404E);
    int converted = 0;

    RECOMP_ENTER(UINT32_C(0x0041B5B0));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t source = MEM32(entry_esp + 4U);
        const uint32_t count = MEM32(entry_esp + 8U);
        const uint32_t output = MEM32(entry_esp + 12U);

        /* The original parser caps the digit buffer at 0x18 bytes. */
        if (count != 0U && count <= 0x18U &&
            stack_range(source, count) && stack_range(output, 12U)) {
            uint32_t low = 0U;
            uint32_t middle = 0U;
            uint32_t high = 0U;
            uint32_t last_add_carry = 0U;
            int valid_digits = 1;

            MEM32(output) = 0U;
            MEM32(output + 4U) = 0U;
            MEM32(output + 8U) = 0U;

            for (uint32_t i = 0U; i < count; ++i) {
                const uint32_t digit = MEM8(source + i);
                /* B677 can increment the 24th retained digit to ten while
                 * reducing its 25-byte buffer; the native accumulator accepts
                 * that carry digit as value*10 + 10. */
                if (digit > 10U) {
                    valid_digits = 0;
                    break;
                }

                /* Original sequence: (accumulator << 1) twice, add the
                 * saved accumulator, then shift once more: accumulator*10. */
                uint64_t product = (uint64_t)low * 10U;
                low = (uint32_t)product;
                uint64_t carry = product >> 32U;

                product = (uint64_t)middle * 10U + carry;
                middle = (uint32_t)product;
                carry = product >> 32U;

                product = (uint64_t)high * 10U + carry;
                high = (uint32_t)product;

                /* Add the next unpacked decimal digit as a 96-bit value. */
                product = (uint64_t)low + digit;
                low = (uint32_t)product;
                carry = product >> 32U;

                product = (uint64_t)middle + carry;
                middle = (uint32_t)product;
                carry = product >> 32U;

                product = (uint64_t)high + carry;
                high = (uint32_t)product;
                last_add_carry = (uint32_t)(product >> 32U);
            }

            if (valid_digits && (low != 0U || middle != 0U || high != 0U)) {
                /* The CRT stores the 96-bit accumulator as three DWORDs,
                 * then aligns its leading one with bit 79. Each 16-bit
                 * alignment step reduces the exponent by sixteen. */
                result_eax = last_add_carry;
                result_ecx = high;
                while (high == 0U) {
                    const uint32_t old_low = low;
                    const uint32_t old_middle = middle;
                    high = old_middle >> 16U;
                    middle = (old_middle << 16U) | (old_low >> 16U);
                    low = old_low << 16U;
                    result_eax = old_low << 16U;
                    result_ecx = old_middle << 16U;
                    result_exponent -= 16U;
                }

                /* Finish with one-bit shifts. These correspond to calls to
                 * sub_0041B555 and therefore leave EAX=output, ECX=high,
                 * and EDX=the carry from the middle DWORD. */
                while ((high & UINT32_C(0x8000)) == 0U) {
                    const uint32_t old_middle = middle;
                    const uint32_t middle_carry = old_middle >> 31U;
                    high = (high << 1U) | middle_carry;
                    middle = (middle << 1U) | (low >> 31U);
                    low <<= 1U;
                    result_eax = output;
                    result_ecx = high;
                    result_edx = middle_carry;
                    result_exponent -= 1U;
                }

                MEM32(output) = low;
                MEM32(output + 4U) = middle;
                MEM32(output + 8U) = high;
                MEM16(output + 10U) = (uint16_t)result_exponent;

                /* MOV AX, exponent preserves the upper half of EAX. */
                result_eax = (result_eax & UINT32_C(0xFFFF0000)) |
                             (result_exponent & UINT32_C(0xFFFF));
                result_high = high;
                converted = 1;
            }
        }
    }

    g_eax = converted ? result_eax : 0U;
    if (converted) {
        g_ecx = result_ecx;
        g_edx = result_edx;
        _flag_a = result_high;
        _flag_b = UINT32_C(0x8000);
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        g_ecx = 0U;
        g_edx = 0U;
    }
    _cf = 0U;
    _flag_k = FK_TEST;

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041C0F0: compiler stack-probe helper.
 *
 * The native helper touches each 4 KiB boundary crossed by the requested
 * allocation, then the final stack address. Its PUSH ECX / indirect RET
 * sequence restores ECX, resumes at the saved return address, and leaves
 * ESP at entry_ESP + 4 - allocation. A live guest reservation is already
 * committed at the HLE VM's reservation granularity, so volatile reads
 * preserve the page-touch ordering without relying on the host C stack.
 */
void sub_0041C0F0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t allocation = g_eax;
    uint32_t new_esp = 0U;
    uint32_t remaining = allocation;
    uint32_t probe_address = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C0F0));
    mach_enter();

    /*
     * The original sequence faults when any probe leaves committed guest
     * memory. The HLE uses the same valid-stack path and declines malformed
     * or unreserved ranges before performing any guest read.
     */
    if (entry_esp >= 4U && entry_esp <= UINT32_MAX - 4U &&
        (uint64_t)allocation <= (uint64_t)entry_esp + 4U) {
        new_esp = entry_esp + 4U - allocation;
        const uint32_t probe_span = allocation < 4U ? 4U : allocation;

        if (stack_range(entry_esp - 4U, 8U) &&
            stack_range(new_esp, probe_span)) {
            const uint32_t saved_ecx = MEM32(entry_esp - 4U);
            const uint32_t return_address = MEM32(entry_esp);

            probe_address = entry_esp + 4U;
            while (remaining >= UINT32_C(0x1000)) {
                probe_address -= UINT32_C(0x1000);
                remaining -= UINT32_C(0x1000);
                (void)*(volatile const uint32_t *)hle_ptr(probe_address);
            }

            probe_address -= remaining;
            _flag_a = *(volatile const uint32_t *)hle_ptr(probe_address);
            _flag_b = entry_esp - 4U;
            _cf = 0U;
            _flag_k = FK_TEST;

            g_ecx = saved_ecx;
            g_eax = return_address;
            g_esp = new_esp;
        }
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

void sub_0041C0A6(void);

/*
 * sub_0041BF79: dispatch a CRT runtime-state selector through its callback.
 *
 * Selectors 2, 15, 21 and 22 address fixed state slots. Selectors 4, 8 and
 * 11 resolve the callback slot in the 12-byte runtime-record table. Selector
 * 8 also drains the seven callback slots in the active runtime range while
 * temporarily replacing the value at 0x00424F14.
 */
void sub_0041BF79(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t selector = 0U;
    uint32_t callback_slot = 0U;
    uint32_t callback = 0U;
    uint32_t previous_state = 0U;
    uint32_t previous_runtime_value = 0U;
    uint32_t runtime_argument = 0U;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int uses_shared_state = 0;
    int is_selector_eight = 0;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041BF79));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        selector = MEM32(entry_esp + 4U);
        g_edi = selector;
        switch (selector) {
        case 2U:
            callback_slot = UINT32_C(0x009189F8);
            break;
        case 4U:
        case 8U:
        case 11U: {
            const uint32_t args[1] = {selector};
            if (spinwin_call_hle_frame(
                    sub_0041C0A6, UINT32_C(0x0041BFD7), args, 1U)) {
                const uint32_t record = g_eax;
                if (record != 0U && stack_range(record + 8U, 4U)) {
                    callback_slot = record + 8U;
                    valid = 1;
                }
            }
            is_selector_eight = selector == 8U;
            uses_shared_state = 1;
            break;
        }
        case 15U:
            callback_slot = UINT32_C(0x00918A04);
            break;
        case 21U:
            callback_slot = UINT32_C(0x009189FC);
            break;
        case 22U:
            callback_slot = UINT32_C(0x00918A00);
            break;
        default:
            break;
        }

        if (callback_slot != 0U && !uses_shared_state)
            valid = stack_range(callback_slot, 4U);
        if (valid && stack_range(callback_slot, 4U)) {
            callback = MEM32(callback_slot);
            g_esi = callback;
            if (callback == 1U) {
                result = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
                goto sub_0041BF79_finish;
            }

            /*
             * The PE reports selector 3 through its stream wrapper before
             * attempting the null callback. A null callback cannot be
             * invoked safely by the HLE dispatcher, so surface failure.
             */
            if (callback == 0U) {
                const uint32_t error_args[1] = {3U};
                (void)spinwin_call_hle_frame(
                    sub_00415895, UINT32_C(0x0041BFFA),
                    error_args, 1U);
                result = UINT32_MAX;
                _flag_a = UINT32_MAX;
                _flag_b = UINT32_MAX;
                _cf = 0U;
                _flag_k = FK_TEST;
                goto sub_0041BF79_finish;
            }

            if (uses_shared_state) {
                previous_state = MEM32(UINT32_C(0x0091886C));
                g_ebx = previous_state;
                MEM32(UINT32_C(0x0091886C)) = 0U;
            } else {
                g_ebx = selector;
            }

            if (is_selector_eight) {
                previous_runtime_value = MEM32(UINT32_C(0x00424F14));
                MEM32(UINT32_C(0x00424F14)) = UINT32_C(0x8C);
                runtime_argument = UINT32_C(0x8C);

                const uint32_t first = MEM32(UINT32_C(0x00424F08));
                const uint32_t count = MEM32(UINT32_C(0x00424F0C));
                const uint64_t end = (uint64_t)first + count;
                if (end <= UINT32_MAX && count <= 0x10000U) {
                    uint64_t index = first;
                    while (index < end) {
                        const uint64_t slot =
                            UINT64_C(0x00424E98) + index * 12U;
                        if (slot > UINT32_MAX ||
                            !stack_range((uint32_t)slot, 4U))
                            break;
                        MEM32((uint32_t)slot) = 0U;
                        ++index;
                    }
                }
            }

            /* Clear the selected callback slot before invoking the callback. */
            MEM32(callback_slot) = 0U;
            if (is_selector_eight) {
                const uint32_t args[2] = {
                    8U, runtime_argument
                };
                (void)hle_call_guest(callback, 2, args);
                RECOMP_FLAGS_IN();
            } else {
                const uint32_t args[1] = {selector};
                (void)hle_call_guest(callback, 1, args);
                RECOMP_FLAGS_IN();
            }

            if (uses_shared_state)
                MEM32(UINT32_C(0x0091886C)) = previous_state;
            if (is_selector_eight)
                MEM32(UINT32_C(0x00424F14)) = previous_runtime_value;

            result = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

sub_0041BF79_finish:
    if (result == UINT32_MAX) {
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_0041C3BB(void);

/*
 * sub_0041BE33: manage the backing size and contents of one allocator page.
 *
 * The native routine reserves a 4 KiB local transfer buffer with the compiler
 * stack probe. It checks the allocator page's live bit, obtains the prior
 * size and backing extent through 0x00418052, then grows by transferring
 * bounded 4 KiB chunks or shrinks the backing file through SetEndOfFile.
 */
void sub_0041BE33(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_ecx = g_ecx;
    uint32_t frame_ebp = 0U;
    uint32_t page_index = 0U;
    uint32_t requested_size = 0U;
    uint32_t original_size = 0U;
    uint32_t backing_size = 0U;
    uint32_t remaining = 0U;
    uint32_t previous_mode = 0U;
    uint32_t transfer_buffer = 0U;
    uint32_t status = 0U;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid_frame = 0;
    int valid_page = 0;

    RECOMP_ENTER(UINT32_C(0x0041BE33));
    mach_enter();

    if (entry_esp >= UINT32_C(0x100C) &&
        stack_range(entry_esp, 12U) &&
        stack_range(entry_esp - UINT32_C(0x100C),
                    UINT32_C(0x1010))) {
        frame_ebp = entry_esp - 4U;
        transfer_buffer = frame_ebp - UINT32_C(0x1000);
        valid_frame = 1;
    }

    if (!valid_frame) {
        if (stack_range(UINT32_C(0x00918800), 4U))
            MEM32(UINT32_C(0x00918800)) = 9U;
        goto sub_0041BE33_finish;
    }

    /*
     * PUSH EBP / MOV EBP,ESP / CALL __chkstk(0x1000). The probe's own PUSH
     * ECX slot and synthetic return are materialized for the real HLE helper.
     */
    MEM32(frame_ebp) = saved_ebp;
    g_ebp = frame_ebp;
    MEM32(frame_ebp - 8U) = saved_ecx;
    MEM32(frame_ebp - 4U) = UINT32_C(0x0041BE40);
    g_eax = UINT32_C(0x1000);
    g_esp = frame_ebp - 4U;
    sub_0041C0F0();

    if (g_eax != UINT32_C(0x0041BE40) ||
        g_esp != transfer_buffer) {
        if (stack_range(UINT32_C(0x00918800), 4U))
            MEM32(UINT32_C(0x00918800)) = 9U;
        goto sub_0041BE33_finish;
    }

    /* PUSH EBX; PUSH ESI after the stack probe. */
    MEM32(frame_ebp - UINT32_C(0x1004)) = saved_ebx;
    MEM32(frame_ebp - UINT32_C(0x1008)) = saved_esi;
    g_esp = frame_ebp - UINT32_C(0x1008);

    page_index = MEM32(frame_ebp + 8U);
    requested_size = MEM32(frame_ebp + 0x0CU);
    g_ebx = page_index;
    g_esi = 0U;

    _flag_a = page_index;
    _flag_b = MEM32(UINT32_C(0x00919D60));
    _cf = (uint32_t)(page_index < _flag_b);
    _flag_k = FK_CMP;

    if (page_index < _flag_b) {
        const uint32_t record = spinwin_allocator_page_record(page_index);
        if (record != 0U) {
            const uint32_t flags = MEM8(record + 4U);
            g_ecx = record;
            _flag_a = flags << 24U;
            _flag_b = UINT32_C(1) << 24U;
            _cf = 0U;
            _flag_k = FK_NARROW(FK_TEST, 24);
            valid_page = (flags & 1U) != 0U;
        }
    }

    if (!valid_page) {
        if (stack_range(UINT32_C(0x00918800), 4U))
            MEM32(UINT32_C(0x00918800)) = 9U;
        result = UINT32_MAX;
        goto sub_0041BE33_finish;
    }

    {
        const uint32_t args[3] = {page_index, 0U, 1U};
        original_size = hle_call_guest(UINT32_C(0x00418052), 3, args);
        RECOMP_FLAGS_IN();
        MEM32(frame_ebp + 8U) = original_size;
    }
    if (original_size == UINT32_MAX) {
        result = UINT32_MAX;
        goto sub_0041BE33_finish;
    }

    {
        const uint32_t args[3] = {page_index, 0U, 2U};
        backing_size = hle_call_guest(UINT32_C(0x00418052), 3, args);
        RECOMP_FLAGS_IN();
    }
    if (backing_size == UINT32_MAX) {
        result = UINT32_MAX;
        goto sub_0041BE33_finish;
    }

    remaining = requested_size - backing_size;
    g_edi = remaining;
    _flag_a = requested_size;
    _flag_b = backing_size;
    _cf = (uint32_t)(requested_size < backing_size);
    _flag_k = FK_CMP;

    if ((int32_t)remaining > 0) {
        /* Zero the transfer page, then temporarily clear its busy flag. */
        {
            const uint32_t fill_args[3] = {transfer_buffer, 0U, 0x1000U};
            (void)spinwin_call_hle_frame(
                sub_00418DE0, UINT32_C(0x0041BEB8), fill_args, 3U);
            RECOMP_FLAGS_IN();
        }
        {
            const uint32_t mode_args[2] = {page_index, UINT32_C(0x8000)};
            previous_mode = 0U;
            (void)spinwin_call_hle_frame(
                sub_0041C3BB, UINT32_C(0x0041BEC3), mode_args, 2U);
            RECOMP_FLAGS_IN();
            previous_mode = g_eax;
            MEM32(frame_ebp + 0x0CU) = previous_mode;
        }

        while ((int32_t)remaining > 0) {
            uint32_t chunk = remaining;
            if (chunk > UINT32_C(0x1000))
                chunk = UINT32_C(0x1000);

            {
                const uint32_t args[3] = {
                    page_index, transfer_buffer, chunk
                };
                g_eax = hle_call_guest(UINT32_C(0x00417EA5), 3, args);
                RECOMP_FLAGS_IN();
            }

            if (g_eax == UINT32_MAX) {
                if (stack_range(UINT32_C(0x00918804), 4U) &&
                    MEM32(UINT32_C(0x00918804)) == 5U &&
                    stack_range(UINT32_C(0x00918800), 4U)) {
                    MEM32(UINT32_C(0x00918800)) = 0x0DU;
                }
                status = UINT32_MAX;
                break;
            }

            remaining -= g_eax;
            g_edi = remaining;
            _flag_a = remaining;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;
        }

        {
            const uint32_t restore_args[2] = {
                page_index, MEM32(frame_ebp + 0x0CU)
            };
            (void)spinwin_call_hle_frame(
                sub_0041C3BB, UINT32_C(0x0041BF13), restore_args, 2U);
            RECOMP_FLAGS_IN();
        }
    } else if ((int32_t)remaining < 0) {
        /* Shrink the logical page, then resize its backing file. */
        {
            const uint32_t args[3] = {
                page_index, requested_size, 0U
            };
            (void)hle_call_guest(UINT32_C(0x00418052), 3, args);
            RECOMP_FLAGS_IN();
        }

        {
            const uint32_t page_args[1] = {page_index};
            (void)spinwin_call_hle_frame(
                sub_0041A6C2, UINT32_C(0x0041BF28), page_args, 1U);
            RECOMP_FLAGS_IN();
        }

        {
            const uint32_t args[1] = {g_eax};
            const uint32_t set_end = spinwin_call_import_slot(
                UINT32_C(0x0041D0C0), 1, args);
            RECOMP_FLAGS_IN();
            status = (set_end != 0U) ? 0U : UINT32_MAX;
        }

        if (status == UINT32_MAX) {
            if (stack_range(UINT32_C(0x00918800), 4U))
                MEM32(UINT32_C(0x00918800)) = 0x0DU;
            {
                const uint32_t last_error = spinwin_call_import_slot(
                    UINT32_C(0x0041D0A8), 0, NULL);
                RECOMP_FLAGS_IN();
                if (stack_range(UINT32_C(0x00918804), 4U))
                    MEM32(UINT32_C(0x00918804)) = last_error;
            }
        }
    }

    /* Restore the saved page value and return ESI's success/failure status. */
    {
        const uint32_t args[3] = {page_index, original_size, 0U};
        (void)hle_call_guest(UINT32_C(0x00418052), 3, args);
        RECOMP_FLAGS_IN();
    }
    result = status;

sub_0041BE33_finish:
    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041C0A6: find a 12-byte runtime record by its DWORD key. */
void sub_0041C0A6(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t table_base = UINT32_C(0x00424E90);
    const uint32_t count_address = UINT32_C(0x00424F10);
    uint32_t key = 0U;
    uint32_t table_end = table_base;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C0A6));
    mach_enter();

    if (stack_range(entry_esp, 8U) &&
        stack_range(count_address, 4U)) {
        key = MEM32(entry_esp + 4U);
        const uint32_t count = MEM32(count_address);
        const uint64_t table_bytes = (uint64_t)count * 12U;
        const uint64_t end_address = (uint64_t)table_base + table_bytes;

        g_edx = key;
        if (count == 0U) {
            /* The original's final end check rejects the empty table. */
            _flag_a = table_base;
            _flag_b = table_base;
            _cf = 0U;
            _flag_k = FK_CMP;
        } else if (table_bytes <= UINT32_MAX &&
                   end_address <= UINT32_MAX &&
                   stack_range(table_base, (uint32_t)table_bytes)) {
            table_end = (uint32_t)end_address;
            for (uint32_t i = 0U; i < count; ++i) {
                const uint32_t record =
                    table_base + i * UINT32_C(12);
                const uint32_t record_key = MEM32(record + 4U);

                _flag_a = record_key;
                _flag_b = key;
                _cf = (uint32_t)(record_key < key);
                _flag_k = FK_CMP;
                if (record_key == key) {
                    result = record;
                    break;
                }
            }

            if (result == 0U) {
                /* A miss exits the original scan with EAX == table_end. */
                _flag_a = table_end;
                _flag_b = table_end;
                _cf = 0U;
                _flag_k = FK_CMP;
            } else {
                /* The final key comparison is equal after the bounds check. */
                _flag_a = key;
                _flag_b = key;
                _cf = 0U;
                _flag_k = FK_CMP;
            }
        } else {
            /* Invalid or unmapped table metadata: return the no-match value. */
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ecx = table_end;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_0041C3BB: read or update the high-bit class of a locale-table byte. */
void sub_0041C3BB(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t table_vector = UINT32_C(0x00919C60);
    const uint32_t table_count = UINT32_C(0x00919D60);
    uint32_t index = 0U;
    uint32_t mode = 0U;
    uint32_t table = 0U;
    uint32_t slot = 0U;
    uint32_t result = UINT32_MAX;
    uint32_t error_status = 9U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C3BB));
    mach_enter();

    if (stack_range(entry_esp, 12U) &&
        stack_range(table_count, 4U)) {
        index = MEM32(entry_esp + 4U);
        mode = MEM32(entry_esp + 8U);

        const uint32_t count = MEM32(table_count);
        const uint64_t vector_slot =
            (uint64_t)table_vector + (uint64_t)(index >> 5U) * 4U;

        if (index < count && vector_slot <= UINT32_MAX &&
            stack_range((uint32_t)vector_slot, 4U)) {
            table = MEM32((uint32_t)vector_slot);

            const uint64_t record_slot =
                (uint64_t)table + (uint64_t)(index & 31U) * 8U + 4U;
            if (record_slot <= UINT32_MAX &&
                stack_range((uint32_t)record_slot, 1U)) {
                slot = (uint32_t)record_slot;
                const uint8_t original = MEM8(slot);
                const uint8_t valid = (uint8_t)(original & 1U);

                g_ecx = (table & UINT32_C(0xFFFFFF00)) | original;
                g_edx = slot;

                if (valid != 0U) {
                    uint8_t updated = original;
                    if (mode == UINT32_C(0x8000)) {
                        updated = (uint8_t)(updated & UINT8_C(0x7F));
                    } else if (mode == UINT32_C(0x4000)) {
                        updated = (uint8_t)(updated | UINT8_C(0x80));
                    } else {
                        error_status = 0x16U;
                        goto sub_0041C3BB_error;
                    }

                    g_ecx = (table & UINT32_C(0xFFFFFF00)) | updated;
                    MEM8(slot) = updated;
                    result = (original & UINT8_C(0x80)) != 0U
                        ? UINT32_C(0x4000) : UINT32_C(0x8000);

                    /* The original finishes with ADD EAX, 0x8000. */
                    _flag_a = (original & UINT8_C(0x80)) != 0U
                        ? UINT32_C(0xFFFFC000) : 0U;
                    _flag_b = UINT32_C(0x8000);
                    _cf = (original & UINT8_C(0x80)) != 0U ? 1U : 0U;
                    _flag_k = FK_ADD;
                    goto sub_0041C3BB_done;
                }
            }
        }
    }

sub_0041C3BB_error:
    if (stack_range(UINT32_C(0x00918800), 4U))
        MEM32(UINT32_C(0x00918800)) = error_status;
    result = UINT32_MAX;
    _flag_a = UINT32_MAX;
    _flag_b = UINT32_MAX;
    _cf = 0U;
    _flag_k = FK_TEST;

sub_0041C3BB_done:
    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}



/* sub_0041C450: compare two NUL-terminated strings without case. */
static uint8_t spinwin_ascii_fold(uint8_t value)
{
    return (value >= (uint8_t)'A' && value <= (uint8_t)'Z')
        ? (uint8_t)(value + (uint8_t)('a' - 'A')) : value;
}

/* Final flags after the original's SBB AL,AL; SBB AL,0xFF sequence. */
static uint32_t spinwin_compare_sbb8_flags(uint8_t left, uint8_t right)
{
    const uint32_t borrow = (left < right) ? 1U : 0U;
    const uint32_t first = (0U - borrow) & 0xFFU;
    const uint32_t result =
        (first - UINT32_C(0xFF) - borrow) & 0xFFU;
    const uint32_t cf = 1U;
    const uint32_t af = ((first ^ UINT32_C(0xFF) ^ result) >> 4U) & 1U;
    const uint32_t of =
        (((first ^ UINT32_C(0xFF)) & (first ^ result) & 0x80U) != 0U)
            ? 1U : 0U;
    uint32_t flags = recomp_flags_pack(result << 24U, cf, af, of);
    flags = (flags & ~UINT32_C(4)) |
            (recomp_parity8((uint8_t)result) << 2U);
    return flags;
}

void sub_0041C450(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t locale_state = UINT32_C(0x009189DC);
    uint32_t left_cursor = 0U;
    uint32_t right_cursor = 0U;
    uint32_t result = 0U;
    uint8_t final_or_value = 0U;
    uint8_t compared_left = 0U;
    uint8_t compared_right = 0U;
    int have_ordering = 0;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C450));
    mach_enter();

    if (stack_range(entry_esp, 12U) &&
        stack_range(locale_state, 4U)) {
        left_cursor = MEM32(entry_esp + 4U);
        right_cursor = MEM32(entry_esp + 8U);
        const int locale_aware = MEM32(locale_state) != 0U;
        int valid = 1;

        g_edi = left_cursor;
        g_esi = right_cursor;

        while (valid) {
            if (!stack_range(left_cursor, 1U) ||
                !stack_range(right_cursor, 1U)) {
                valid = 0;
                break;
            }

            const uint8_t left_byte = MEM8(left_cursor++);
            const uint8_t right_byte = MEM8(right_cursor++);
            g_edi = left_cursor;
            g_esi = right_cursor;

            /* The original compares identical bytes before invoking locale. */
            if (left_byte == right_byte) {
                if (right_byte == 0U) {
                    final_or_value = 0U;
                    break;
                }
                continue;
            }

            if (locale_aware) {
                uint32_t character = left_byte;
                g_ebx = character;
                g_eax = hle_call_guest(
                    UINT32_C(0x00419B0B), 1, &character);
                RECOMP_FLAGS_IN();
                g_ebx = g_eax;

                character = right_byte;
                g_eax = hle_call_guest(
                    UINT32_C(0x00419B0B), 1, &character);
                RECOMP_FLAGS_IN();

                compared_left = (uint8_t)g_ebx;
                compared_right = (uint8_t)g_eax;
                final_or_value = compared_right;
            } else {
                compared_left = spinwin_ascii_fold(left_byte);
                compared_right = spinwin_ascii_fold(right_byte);
                final_or_value = compared_left;

                /* SBB CL,CL; AND CL,0x20; ADD AL,CL leaves this mask. */
                g_ecx = (g_ecx & UINT32_C(0xFFFFFF00)) |
                    ((left_byte >= (uint8_t)'A' &&
                      left_byte <= (uint8_t)'Z') ? UINT32_C(0x20) : 0U);
            }

            if (compared_left == compared_right) {
                if (final_or_value == 0U) {
                    break;
                }
                continue;
            }

            result = compared_left < compared_right
                ? UINT32_MAX : 1U;
            have_ordering = 1;
            break;
        }

        if (!valid) {
            result = 0U;
            final_or_value = 0U;
        }
    }

    if (have_ordering) {
        _flag_a = spinwin_compare_sbb8_flags(
            compared_left, compared_right);
        _flag_b = 0U;
        _cf = _flag_a & 1U;
        _flag_k = FK_EFLAGS;
    } else {
        const uint32_t value = (uint32_t)final_or_value << 24U;
        /* The equal exit is OR AL,AL at the loop header. */
        _flag_a = value;
        _flag_b = value;
        _cf = 0U;
        _flag_k = FK_NARROW(FK_TEST, 24);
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
 * sub_0041C4DC: duplicate a NUL-terminated guest string with the CRT heap.
 * The original obtains strlen+1, allocates that many bytes, and copies the
 * source into the returned block. A null source or failed allocation returns
 * zero; the wrapper preserves ESI and uses cdecl stack cleanup.
 */
void sub_0041C4DC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t source = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C4DC));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        source = MEM32(entry_esp + 4U);

        if (source == 0U || !stack_range(source, 1U)) {
            /* TEST ESI,ESI is the last flag-setting instruction on this path. */
            _flag_a = source;
            _flag_b = source;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            const uint32_t length_args[1] = {source};
            g_esi = source;
            const uint32_t length =
                hle_call_guest(UINT32_C(0x00416680), 1, length_args);
            RECOMP_FLAGS_IN();

            const uint32_t allocation_size = length + 1U;
            result = hle_call_guest(
                UINT32_C(0x00414FF2), 1, &allocation_size);
            RECOMP_FLAGS_IN();

            /* The first POP ECX removes the allocator's size argument. */
            g_ecx = allocation_size;
            _flag_a = result;
            _flag_b = result;
            _cf = 0U;
            _flag_k = FK_TEST;

            if (result != 0U) {
                const uint32_t copy_args[2] = {result, source};
                result = hle_call_guest(
                    UINT32_C(0x00419FD0), 2, copy_args);
                RECOMP_FLAGS_IN();
                /* The two copy-argument POPs leave the original source. */
                g_ecx = source;
            } else {
                /* The second POP ECX removes the saved source argument. */
                g_ecx = source;
                result = 0U;
            }
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}




/*
 * sub_0041C11F: multiply two 80-bit extended mantissas into a 96-bit
 * working accumulator, normalize, round to 80 bits, and write the result.
 *
 * The five-by-five partial-product loop is triangular: diagonal k uses
 * (5-k) products, and each row starts two bytes farther into the 96-bit
 * accumulator. This is the exact high 96-bit portion of the 80x80 product;
 * the final row cannot overflow its 32-bit window for 16-bit input limbs.
 */
void sub_0041C11F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t frame_ebp = 0U;
    uint32_t destination = 0U;
    uint32_t source = 0U;
    uint32_t exponent_a = 0U;
    uint32_t exponent_b = 0U;
    uint32_t exponent = 0U;
    uint32_t sign = 0U;
    uint32_t result = 0U;
    uint32_t last_edx = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid_frame = 0;
    int completed_normalization = 0;
    uint16_t words[6] = {0U, 0U, 0U, 0U, 0U, 0U};

    RECOMP_ENTER(UINT32_C(0x0041C11F));
    mach_enter();

    if (entry_esp >= UINT32_C(0x34) &&
        stack_range(entry_esp, 12U) &&
        stack_range(entry_esp - UINT32_C(0x34), UINT32_C(0x40))) {
        frame_ebp = entry_esp - 4U;
        destination = MEM32(entry_esp + 4U);
        source = MEM32(entry_esp + 8U);

        if (stack_range(destination, 12U) && stack_range(source, 12U)) {
            valid_frame = 1;
        }
    }

    if (!valid_frame) {
        mach_leave();
        RECOMP_FLAGS_OUT();
        return;
    }

    /* Materialize the native frame, including its saved-register slots. */
    MEM32(frame_ebp) = saved_ebp;
    MEM32(frame_ebp - UINT32_C(0x28)) = saved_ebx;
    MEM32(frame_ebp - UINT32_C(0x2C)) = saved_esi;
    MEM32(frame_ebp - UINT32_C(0x30)) = saved_edi;
    MEM32(frame_ebp - UINT32_C(0x14)) = 0U;
    MEM32(frame_ebp - UINT32_C(0x24)) = 0U;
    MEM32(frame_ebp - UINT32_C(0x20)) = 0U;
    MEM32(frame_ebp - UINT32_C(0x1C)) = 0U;

    exponent_a = (uint32_t)(MEM16(destination + 10U) & UINT16_C(0x7FFF));
    exponent_b = (uint32_t)(MEM16(source + 10U) & UINT16_C(0x7FFF));
    sign = (uint32_t)((MEM16(destination + 10U) ^
                       MEM16(source + 10U)) & UINT16_C(0x8000));
    exponent = exponent_a + exponent_b;
    result = exponent_a;
    last_edx = exponent;

    /* The original stores the exponent sum over the first cdecl argument. */
    MEM32(frame_ebp + 8U) = exponent;
    g_ecx = exponent_b;
    g_edx = last_edx;
    g_eax = result;

    if (exponent_a >= UINT32_C(0x7FFF) ||
        exponent_b >= UINT32_C(0x7FFF) ||
        exponent > UINT32_C(0xBFFD)) {
        /* Initial invalid exponent: construct the signed infinity record. */
        const uint32_t old_low = MEM32(destination);
        const uint32_t infinity = UINT32_C(0x7FFF8000) |
                                  (sign != 0U ? UINT32_C(0x80000000) : 0U);
        MEM32(destination + 4U) = 0U;
        MEM32(destination + 8U) = infinity;
        MEM32(destination) = 0U;
        _flag_a = old_low;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        goto sub_0041C11F_finish;
    }

    if (exponent <= UINT32_C(0x3FBF)) {
        /* The CRT treats this exponent range as a flushed-to-zero result. */
        MEM32(destination) = 0U;
        MEM32(destination + 4U) = 0U;
        MEM32(destination + 8U) = 0U;
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        goto sub_0041C11F_finish;
    }

    if (exponent_a == 0U) {
        ++exponent;
        MEM32(frame_ebp + 8U) = exponent;
        if ((MEM32(destination + 8U) & UINT32_C(0x7FFFFFFF)) == 0U &&
            MEM32(destination + 4U) == 0U &&
            MEM32(destination) == 0U) {
            /* A zero first operand returns through the C319 store. */
            MEM16(destination + 10U) = 0U;
            result = 0U;
            _flag_a = MEM32(destination);
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;
            goto sub_0041C11F_finish;
        }
    }

    /* C188/C1AA leaves EDX at 0x7fffffff before the second zero check. */
    result = 0U;
    last_edx = UINT32_C(0x7FFFFFFF);
    g_edx = last_edx;

    if (exponent_b == 0U) {
        ++exponent;
        MEM32(frame_ebp + 8U) = exponent;
        if ((MEM32(source + 8U) & UINT32_C(0x7FFFFFFF)) == 0U &&
            MEM32(source + 4U) == 0U &&
            MEM32(source) == 0U) {
            /* A zero second operand clears all twelve destination bytes. */
            MEM32(destination) = 0U;
            MEM32(destination + 4U) = 0U;
            MEM32(destination + 8U) = 0U;
            _flag_a = MEM32(source);
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;
            goto sub_0041C11F_finish;
        }
    }

    /*
     * Reproduce the native 5+4+3+2+1 partial-product schedule. The accumulator
     * and loop locals live at their original guest-frame addresses, preserving
     * the carry destination and the native argument-slot side effects.
     */
    MEM32(frame_ebp - 4U) = frame_ebp - UINT32_C(0x20);
    MEM32(frame_ebp - UINT32_C(0x10)) = 0U;
    MEM32(frame_ebp + 12U) = 5U;

    while (MEM32(frame_ebp + 12U) != 0U) {
        const uint32_t row = MEM32(frame_ebp - UINT32_C(0x10));
        MEM32(frame_ebp - 8U) = destination + row * 2U;
        MEM32(frame_ebp - UINT32_C(0x0C)) = source + 8U;
        MEM32(frame_ebp - UINT32_C(0x18)) = MEM32(frame_ebp + 12U);

        uint32_t inner_guard = 0U;
        while (MEM32(frame_ebp - UINT32_C(0x18)) != 0U &&
               inner_guard < 8U) {
            const uint32_t a_pointer = MEM32(frame_ebp - 8U);
            const uint32_t b_pointer = MEM32(frame_ebp - UINT32_C(0x0C));
            const uint32_t accumulator_pointer =
                MEM32(frame_ebp - 4U) - 4U;

            if (!stack_range(a_pointer, 2U) ||
                !stack_range(b_pointer, 2U) ||
                !stack_range(accumulator_pointer, 4U) ||
                !stack_range(MEM32(frame_ebp - 4U), 2U)) {
                break;
            }

            const uint32_t product =
                (uint32_t)MEM16(a_pointer) * (uint32_t)MEM16(b_pointer);
            const uint32_t old_chunk = MEM32(accumulator_pointer);
            const uint64_t sum = (uint64_t)old_chunk + product;
            MEM32(accumulator_pointer) = (uint32_t)sum;
            last_edx = accumulator_pointer;

            if ((sum >> 32U) != 0U) {
                const uint32_t carry_word_address =
                    MEM32(frame_ebp - 4U);
                MEM16(carry_word_address) =
                    (uint16_t)(MEM16(carry_word_address) + 1U);
            }

            MEM32(frame_ebp - 8U) += 2U;
            MEM32(frame_ebp - UINT32_C(0x0C)) -= 2U;
            MEM32(frame_ebp - UINT32_C(0x18)) -= 1U;
            ++inner_guard;
        }

        MEM32(frame_ebp - 4U) += 2U;
        MEM32(frame_ebp - UINT32_C(0x10)) += 1U;
        MEM32(frame_ebp + 12U) -= 1U;
    }

    exponent += UINT32_C(0xC002);
    MEM32(frame_ebp + 8U) = exponent;

    for (uint32_t i = 0U; i < 6U; ++i)
        words[i] = MEM16(frame_ebp - UINT32_C(0x24) + i * 2U);

    /* Normalize left while the exponent is positive and the top bit is clear. */
    uint32_t left_shifts = 0U;
    int32_t signed_exponent = (int16_t)(uint16_t)exponent;
    while (signed_exponent > 0 &&
           (words[5] & UINT16_C(0x8000)) == 0U &&
           left_shifts < 64U) {
        last_edx = (uint32_t)(words[3] >> 15U);
        uint16_t carry = 0U;
        for (uint32_t i = 0U; i < 6U; ++i) {
            const uint16_t next_carry = (uint16_t)(words[i] >> 15U);
            words[i] = (uint16_t)((uint16_t)(words[i] << 1U) | carry);
            carry = next_carry;
        }
        exponent -= 1U;
        signed_exponent = (int16_t)(uint16_t)exponent;
        ++left_shifts;
    }

    /* Exponents at or below zero are shifted right with a sticky bit. */
    if (signed_exponent <= 0) {
        exponent -= 1U;
        signed_exponent = (int16_t)(uint16_t)exponent;
        if (signed_exponent < 0) {
            const uint32_t right_shifts =
                (uint32_t)(-(int32_t)signed_exponent);
            exponent += right_shifts;
            uint32_t sticky = 0U;
            for (uint32_t i = 0U; i < right_shifts && i < 64U; ++i) {
                if ((words[0] & 1U) != 0U)
                    ++sticky;
                for (uint32_t j = 0U; j < 6U; ++j) {
                    const uint16_t next_bit = (j == 5U)
                        ? 0U : (uint16_t)(words[j + 1U] << 15U);
                    words[j] = (uint16_t)((words[j] >> 1U) | next_bit);
                }
                last_edx = (uint32_t)words[4] |
                           ((uint32_t)words[5] << 16U);
            }
            if (sticky != 0U)
                words[0] = (uint16_t)(words[0] | 1U);
            MEM32(frame_ebp - UINT32_C(0x14)) = sticky;
        }
    }

    MEM32(frame_ebp + 8U) = exponent;

    /* Round the retained 80-bit significand to nearest, ties to even. */
    if (words[0] > UINT16_C(0x8000) ||
        (words[0] == UINT16_C(0x8000) &&
         (words[1] & 1U) != 0U)) {
        uint32_t limb = 1U;
        while (limb < 6U) {
            words[limb] = (uint16_t)(words[limb] + 1U);
            if (words[limb] != 0U)
                break;
            ++limb;
        }
        if (limb == 6U) {
            ++exponent;
            words[1] = 0U;
            words[2] = 0U;
            words[3] = 0U;
            words[4] = 0U;
            words[5] = UINT16_C(0x8000);
            MEM32(frame_ebp + 8U) = exponent;
        }
    }

    for (uint32_t i = 0U; i < 6U; ++i)
        MEM16(frame_ebp - UINT32_C(0x24) + i * 2U) = words[i];

    result = exponent;
    if ((uint16_t)exponent >= UINT16_C(0x7FFF)) {
        const uint32_t old_low = MEM32(destination);
        const uint32_t infinity = UINT32_C(0x7FFF8000) |
                                  (sign != 0U ? UINT32_C(0x80000000) : 0U);
        MEM32(destination + 4U) = 0U;
        MEM32(destination + 8U) = infinity;
        MEM32(destination) = 0U;
        _flag_a = old_low;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else {
        result |= sign;
        MEM16(destination) = words[1];
        MEM32(destination + 2U) =
            (uint32_t)words[2] | ((uint32_t)words[3] << 16U);
        MEM32(destination + 6U) =
            (uint32_t)words[4] | ((uint32_t)words[5] << 16U);
        MEM16(destination + 10U) = (uint16_t)result;

        _flag_a = result;
        _flag_b = result;
        _cf = 0U;
        _flag_k = FK_TEST;
        completed_normalization = 1;
    }

    if (completed_normalization) {
        g_ecx = (uint32_t)words[4] | ((uint32_t)words[5] << 16U);
        g_edx = last_edx;
    }

sub_0041C11F_finish:
    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041C33F: apply a signed decimal exponent by multiplying the destination
 * by powers of ten in base-eight exponent chunks. The original table records
 * are 12-byte extended values; the actual multiword multiply remains the
 * instruction-lifted sub_0041C11F and is dispatched as a guest call here.
 */
void sub_0041C33F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t result = g_eax;
    uint32_t remaining = 0U;
    uint32_t table_base = UINT32_C(0x00425690);
    uint32_t output = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C33F));
    mach_enter();

    g_ecx = 0U;

    if (stack_range(entry_esp, 16U)) {
        output = MEM32(entry_esp + 4U);
        const int32_t signed_scale = (int32_t)MEM32(entry_esp + 8U);
        const uint32_t initialize_output = MEM32(entry_esp + 12U);

        _flag_a = (uint32_t)signed_scale;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;

        /* The executable negates negative scales and selects the reciprocal
         * power table. INT32_MIN would remain negative after NEG/SAR and
         * make the native loop non-terminating, so reject that invalid input. */
        if (signed_scale != INT32_MIN && signed_scale != 0) {
            if (signed_scale < 0) {
                remaining = (uint32_t)(-signed_scale);
                table_base = UINT32_C(0x004257F0);
            } else {
                remaining = (uint32_t)signed_scale;
            }

            if (initialize_output == 0U && stack_range(output, 2U))
                MEM16(output) = 0U;

            uint32_t loop_count = 0U;
            while (remaining != 0U && loop_count < 11U) {
                const uint32_t current = remaining;
                uint32_t source = 0U;

                table_base += UINT32_C(0x54);
                remaining = (uint32_t)((int32_t)remaining >> 3U);
                const uint32_t digit = current & 7U;
                g_ebx = table_base;
                result = digit;

                if (digit != 0U) {
                    const uint64_t record64 = (uint64_t)table_base +
                                              (uint64_t)digit * 12U;
                    if (record64 <= UINT32_MAX &&
                        stack_range((uint32_t)record64, 12U)) {
                        const uint32_t record = (uint32_t)record64;
                        source = record;
                        g_esi = record;

                        if (MEM16(record) >= UINT16_C(0x8000)) {
                            /* The native code copies three DWORDs to [EBP-0xC],
                             * decrements the DWORD at local+2, then multiplies. */
                            const uint32_t temporary = entry_esp - 0x10U;
                            if (stack_range(temporary, 12U)) {
                                memcpy(hle_ptr(temporary), hle_ptr(record), 12U);
                                MEM32(temporary + 2U) -= 1U;
                                source = temporary;
                                g_esi = temporary;
                                g_edi = temporary + 12U;
                            } else {
                                source = 0U;
                            }
                        }

                        if (source != 0U) {
                            const uint32_t multiply_args[2] = {output, source};
                            result = hle_call_guest(
                                UINT32_C(0x0041C11F), 2, multiply_args);
                            RECOMP_FLAGS_IN();
                            g_ecx = 0U;
                        }
                    }
                }

                ++loop_count;
            }
        }
    }

    /* The loop exits with CMP [EBP+0xC],0; both zero-scale and completed
     * conversions therefore return with the zero comparison flags. */
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_CMP;

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041BB48: convert an 80-bit extended value to the CRT decimal record.
 *
 * The 0x1c-byte local frame contains the temporary 96-bit significand and
 * the native 0.1 multiplier. Decimal scaling is delegated to C33F; digit
 * extraction uses the same B555/B583/B4F7 multiword operations as the PE.
 */
void sub_0041BB48(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t frame_ebp = 0U;
    uint32_t local = 0U;
    uint32_t tenth = 0U;
    uint32_t output = 0U;
    uint32_t low = 0U;
    uint32_t high = 0U;
    uint32_t exponent_word = 0U;
    uint32_t precision = 0U;
    uint32_t format_flags = 0U;
    uint32_t decimal_exp_bits = 0U;
    int32_t decimal_exp = 0;
    uint32_t result = 1U;
    uint32_t cursor = 0U;
    uint32_t digit_count = 0U;
    int valid_frame = 0;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041BB48));
    mach_enter();

    if (entry_esp >= UINT32_C(0x2C) &&
        stack_range(entry_esp, 28U) &&
        stack_range(entry_esp - UINT32_C(0x2C), UINT32_C(0x2C))) {
        frame_ebp = entry_esp - 4U;
        local = frame_ebp - UINT32_C(0x10);
        tenth = frame_ebp - UINT32_C(0x1C);
        output = MEM32(frame_ebp + 0x1CU);

        if (stack_range(frame_ebp + 8U, 12U) &&
            stack_range(output, 26U) &&
            stack_range(local, 12U) &&
            stack_range(tenth, 12U)) {
            valid_frame = 1;
        }
    }

    if (valid_frame) {
        const uint32_t current_esp = frame_ebp - UINT32_C(0x28);

        /* PUSH EBP / MOV EBP,ESP / SUB ESP,1C / PUSH EBX,ESI,EDI. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(current_esp + 8U) = saved_ebx;
        MEM32(current_esp + 4U) = saved_esi;
        MEM32(current_esp) = saved_edi;
        g_ebp = frame_ebp;
        g_esp = current_esp;

        low = MEM32(frame_ebp + 8U);
        high = MEM32(frame_ebp + 0x0CU);
        exponent_word = MEM32(frame_ebp + 0x10U) & UINT32_C(0xFFFF);
        precision = MEM32(frame_ebp + 0x14U);
        format_flags = MEM32(frame_ebp + 0x18U);

        /* The PE fills an 80-bit approximation of 0.1 with 0xCC bytes. */
        memset(hle_ptr(tenth), 0xCC, 10U);
        MEM16(tenth + 10U) = UINT16_C(0x3FFB);
        MEM32(frame_ebp - 4U) = 1U;

        const uint32_t sign = exponent_word & UINT32_C(0x8000);
        const uint32_t exponent = exponent_word & UINT32_C(0x7FFF);
        MEM8(output + 2U) = sign != 0U ? (uint8_t)'-' : (uint8_t)' ';

        /* Zero is a special fast path; negative zero is printed unsigned. */
        if (exponent == 0U && high == 0U && low == 0U) {
            MEM16(output) = 0U;
            MEM8(output + 2U) = (uint8_t)' ';
            MEM8(output + 3U) = 1U;
            MEM8(output + 4U) = (uint8_t)'0';
            MEM8(output + 5U) = 0U;
            goto sub_0041BB48_finish;
        }

        if (exponent == UINT32_C(0x7FFF)) {
            const char *special = NULL;
            uint8_t special_length = 0U;

            MEM16(output) = 1U;
            if ((high != UINT32_C(0x80000000) || low != 0U) &&
                (high & UINT32_C(0x40000000)) == 0U) {
                special = "1#SNAN";
                special_length = 6U;
            } else if (sign != 0U &&
                       high == UINT32_C(0xC0000000) && low == 0U) {
                special = "1#IND";
                special_length = 5U;
            } else if (high == UINT32_C(0x80000000) && low == 0U) {
                special = "1#INF";
                special_length = 5U;
            } else {
                special = "1#QNAN";
                special_length = 6U;
            }

            if (special != NULL &&
                stack_range(output + 4U, (uint32_t)special_length + 1U)) {
                memcpy(hle_ptr(output + 4U), special,
                       (size_t)special_length + 1U);
                MEM8(output + 3U) = special_length;
            }
            MEM32(frame_ebp - 4U) = 0U;
            goto sub_0041BB48_finish;
        }

        /*
         * Fixed-point estimate of floor(log10(value)). This is the original
         * pair of IMUL constants and signed high-word extraction.
         */
        {
            const uint32_t product_exp = exponent * UINT32_C(0x4D10);
            const uint32_t mantissa_term =
                ((exponent >> 8U) + ((high >> 24U) * 2U)) *
                UINT32_C(0x4D);
            decimal_exp_bits =
                mantissa_term + product_exp - UINT32_C(0x134312F4);
            decimal_exp = (int32_t)(int16_t)(uint16_t)
                (decimal_exp_bits >> 16U);
        }

        /* Build the padded 12-byte extended record used by the math helpers. */
        MEM16(local) = 0U;
        MEM32(local + 2U) = low;
        MEM32(local + 6U) = high;
        MEM16(local + 10U) = (uint16_t)exponent;

        {
            const uint32_t scale_args[3] = {
                local, (uint32_t)(-decimal_exp), 1U
            };
            if (spinwin_call_hle_frame(sub_0041C33F,
                                       UINT32_C(0x0041BC99),
                                       scale_args, 3U)) {
                RECOMP_FLAGS_IN();
            }
        }

        /* Values at or above one are brought into the [0.1,1) decade. */
        if (MEM16(local + 10U) >= UINT16_C(0x3FFF)) {
            const uint32_t multiply_args[2] = {local, tenth};
            if (spinwin_call_hle_frame(sub_0041C11F,
                                       UINT32_C(0x0041BCB2),
                                       multiply_args, 2U)) {
                RECOMP_FLAGS_IN();
                g_ecx = tenth; /* Two native POP ECX instructions. */
            }
            ++decimal_exp;
        }

        /* Flag bit zero requests a precision relative to the decimal exponent. */
        if ((format_flags & 1U) != 0U) {
            precision = (uint32_t)((int32_t)precision + decimal_exp);
            if ((int32_t)precision <= 0) {
                MEM16(output) = 0U;
                MEM8(output + 2U) = (uint8_t)' ';
                MEM8(output + 3U) = 1U;
                MEM8(output + 4U) = (uint8_t)'0';
                MEM8(output + 5U) = 0U;
                goto sub_0041BB48_finish;
            }
        }

        if ((int32_t)precision > 21)
            precision = 21U;
        MEM16(output) = (uint16_t)decimal_exp;

        /* Normalize the 96-bit significand into the byte-extraction window. */
        {
            int32_t binary_exp =
                (int32_t)MEM16(local + 10U) - INT32_C(0x3FFE);
            MEM16(local + 10U) = 0U;

            for (uint32_t i = 0U; i < 8U; ++i) {
                const uint32_t shift_args[1] = {local};
                if (spinwin_call_hle_frame(sub_0041B555,
                                           UINT32_C(0x0041BCF8),
                                           shift_args, 1U)) {
                    RECOMP_FLAGS_IN();
                    g_ecx = local; /* The native caller pops the argument. */
                }
            }

            if (binary_exp < 0) {
                uint32_t right_shifts =
                    (uint32_t)(-(int64_t)binary_exp) & UINT32_C(0xFF);
                while (right_shifts != 0U) {
                    const uint32_t shift_args[1] = {local};
                    if (!spinwin_call_hle_frame(sub_0041B583,
                                                UINT32_C(0x0041BD15),
                                                shift_args, 1U))
                        break;
                    RECOMP_FLAGS_IN();
                    g_ecx = local;
                    --right_shifts;
                }
            }
        }

        digit_count = precision + 1U;
        cursor = output + 4U;
        MEM32(frame_ebp + 0x1CU) = cursor;
        if ((int32_t)digit_count > 0) {
            MEM32(frame_ebp + 0x14U) = digit_count;
            while (MEM32(frame_ebp + 0x14U) != 0U) {
                /* The native MOVSD trio refreshes the addend for every digit. */
                memcpy(hle_ptr(frame_ebp + 8U), hle_ptr(local), 12U);
                const uint32_t shift_args[1] = {local};
                if (spinwin_call_hle_frame(sub_0041B555,
                                           UINT32_C(0x0041BD3B),
                                           shift_args, 1U)) {
                    RECOMP_FLAGS_IN();
                    g_ecx = local;
                }
                if (spinwin_call_hle_frame(sub_0041B555,
                                           UINT32_C(0x0041BD44),
                                           shift_args, 1U)) {
                    RECOMP_FLAGS_IN();
                    g_ecx = local;
                }

                {
                    const uint32_t add_args[2] = {
                        local, frame_ebp + 8U
                    };
                    if (spinwin_call_hle_frame(sub_0041B4F7,
                                               UINT32_C(0x0041BD51),
                                               add_args, 2U)) {
                        RECOMP_FLAGS_IN();
                    }
                }

                if (spinwin_call_hle_frame(sub_0041B555,
                                           UINT32_C(0x0041BD5A),
                                           shift_args, 1U)) {
                    RECOMP_FLAGS_IN();
                    g_ecx = local;
                }

                {
                    const uint8_t digit = MEM8(frame_ebp - 5U);
                    MEM8(frame_ebp - 5U) = 0U;
                    MEM8(cursor) = (uint8_t)(digit + (uint8_t)'0');
                }
                ++cursor;
                MEM32(frame_ebp + 0x1CU) = cursor;
                MEM32(frame_ebp + 0x14U) -= 1U;
            }
        }

        /* Round using the last generated digit as the guard digit. */
        {
            uint32_t round_cursor = cursor - 2U;
            const uint8_t guard = MEM8(cursor - 1U);
            const uint32_t first_digit = output + 4U;
            g_ecx = first_digit;

            if (guard >= (uint8_t)'5') {
                if (round_cursor < first_digit) {
                    ++round_cursor;
                    MEM16(output) = (uint16_t)(MEM16(output) + 1U);
                } else {
                    while (round_cursor >= first_digit &&
                           MEM8(round_cursor) == (uint8_t)'9') {
                        MEM8(round_cursor) = (uint8_t)'0';
                        if (round_cursor == 0U)
                            break;
                        --round_cursor;
                    }
                    if (round_cursor < first_digit) {
                        ++round_cursor;
                        MEM16(output) = (uint16_t)(MEM16(output) + 1U);
                    }
                }
                MEM8(round_cursor) =
                    (uint8_t)(MEM8(round_cursor) + 1U);
            } else {
                while (round_cursor >= first_digit &&
                       MEM8(round_cursor) == (uint8_t)'0') {
                    if (round_cursor == 0U)
                        break;
                    --round_cursor;
                }
                if (round_cursor < first_digit) {
                    /* Every retained digit is zero: use the native zero record. */
                    MEM16(output) = 0U;
                    MEM8(output + 2U) = (uint8_t)' ';
                    MEM8(output + 3U) = 1U;
                    MEM8(output + 4U) = (uint8_t)'0';
                    MEM8(output + 5U) = 0U;
                    goto sub_0041BB48_finish;
                }
            }

            {
                const uint8_t length =
                    (uint8_t)(round_cursor - output - 3U);
                MEM8(output + 3U) = length;
                if (stack_range(output + 4U + length, 1U))
                    MEM8(output + 4U + length) = 0U;
            }
        }
        g_ecx = output + 4U;
    }

sub_0041BB48_finish:
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    g_eax = valid_frame ? MEM32(frame_ebp - 4U) : result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041BDDB: sweep the runtime resource-pointer table.
 *
 * Slots 0..2 are reserved by the owner. Entries with the stream flag mask
 * 0x83 are offered to the stream cleanup helper; only a result other than
 * -1 contributes to EDI. Starting at slot 20, every entry is also passed
 * through the descriptor/heap release helper and its table slot is cleared.
 */
void sub_0041BDDB(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t count = 0U;
    uint32_t table = 0U;
    uint32_t successes = 0U;

    RECOMP_ENTER(UINT32_C(0x0041BDDB));
    mach_enter();
    g_esi = 3U;
    g_edi = 0U;

    if (stack_range(SPINWIN_RESOURCE_SWEEP_COUNT, 4U) &&
        stack_range(SPINWIN_RESOURCE_SWEEP_ARRAY, 4U)) {
        count = MEM32(SPINWIN_RESOURCE_SWEEP_COUNT);

        /* The entry compares the signed global count against reserved slot 3. */
        _flag_a = count;
        _flag_b = 3U;
        _cf = (uint32_t)(count < 3U);
        _flag_k = FK_CMP;

        if ((int32_t)count > 3) {
            table = MEM32(SPINWIN_RESOURCE_SWEEP_ARRAY);
            const uint64_t table_bytes = (uint64_t)count * 4U;

            /* Reject malformed global state without walking invalid guest RAM. */
            if (table != 0U && table_bytes <= UINT32_MAX &&
                stack_range(table, (uint32_t)table_bytes)) {
                while ((int32_t)g_esi < (int32_t)count) {
                    const uint32_t slot =
                        table + g_esi * UINT32_C(4);
                    const uint32_t resource = MEM32(slot);

                    if (resource != 0U &&
                        stack_range(resource, 0x10U) &&
                        (MEM8(resource + 0x0CU) & UINT8_C(0x83)) != 0U) {
                        const uint32_t args[1] = {resource};
                        g_eax = resource;
                        g_eax = hle_call_guest(
                            SPINWIN_RESOURCE_SWEEP_CLEANUP, 1, args);
                        RECOMP_FLAGS_IN();
                        /* The native POP ECX consumes the pushed object. */
                        g_ecx = resource;

                        _flag_a = g_eax;
                        _flag_b = UINT32_MAX;
                        _cf = (uint32_t)(g_eax < UINT32_MAX);
                        _flag_k = FK_CMP;
                        if (g_eax != UINT32_MAX) {
                            ++g_edi;
                        }
                    }

                    _flag_a = g_esi;
                    _flag_b = 0x14U;
                    _cf = (uint32_t)(g_esi < 0x14U);
                    _flag_k = FK_CMP;

                    if (g_esi >= 0x14U) {
                        /*
                         * The executable calls the secondary helper for a
                         * null slot too. An inaccessible non-null pointer is
                         * skipped safely, but its slot is still cleared.
                         */
                        if (resource == 0U || stack_range(resource, 1U)) {
                            const uint32_t args[1] = {resource};
                            g_eax = table;
                            (void)hle_call_guest(
                                SPINWIN_RESOURCE_SWEEP_RELEASE, 1, args);
                            RECOMP_FLAGS_IN();
                        }
                        /* MOV EAX,[global table] follows the native call. */
                        g_eax = table;
                        g_ecx = resource;
                        MEM32(slot) = 0U;
                    }

                    ++g_esi;
                    _flag_a = g_esi;
                    _flag_b = count;
                    _cf = (uint32_t)(g_esi < count);
                    _flag_k = FK_CMP;
                }
            }
        }
    }

    successes = g_edi;
    g_eax = successes;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* Return whether a byte has the CRT digit class (ctype bit 0x04). */
static int spinwin_parser_is_digit(uint8_t character)
{
    if (MEM32(UINT32_C(0x00424FB0)) > 1U) {
        const uint32_t args[2] = {(uint32_t)character, UINT32_C(4)};
        if (!spinwin_call_hle_frame(sub_00419A96,
                                    UINT32_C(0x0041B7C6), args, 2U)) {
            return 0;
        }
        return g_eax != 0U;
    }

    const uint32_t table = MEM32(UINT32_C(0x00424FBC));
    const uint64_t entry = (uint64_t)table +
                           (uint64_t)character * 2U;
    if (entry > UINT32_MAX || !stack_range((uint32_t)entry, 1U)) {
        return 0;
    }
    return (MEM8((uint32_t)entry) & UINT8_C(0x04)) != 0U;
}

/*
 * sub_0041B677: locale-aware decimal parser.
 *
 * The input is a NUL-terminated byte string. The owning routine uses one
 * 0x5c-byte frame for the digit buffer and parser state, then delegates the
 * packed significand and decimal-power conversion to the already reconstructed
 * B5B0 and C33F arithmetic helpers. The caller supplies output, end-pointer,
 * input, and four optional scale/format arguments.
 */

/* sub_00419F3C / sub_00419F52: descriptor-specialized conversion wrappers. */
void sub_00419F3C(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419F3C));
    mach_enter();
    if (stack_range(entry_esp, 12U)) {
        const uint32_t arguments[3] = {
            MEM32(entry_esp + 4U), MEM32(entry_esp + 8U),
            UINT32_C(0x004251C8)
        };
        g_eax = hle_call_guest(UINT32_C(0x00419DD0), 3, arguments);
        RECOMP_FLAGS_IN();
        _flag_a = entry_esp - 12U;
        _flag_b = 12U;
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    } else {
        g_eax = 0U;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_00419F52(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00419F52));
    mach_enter();
    if (stack_range(entry_esp, 12U)) {
        const uint32_t arguments[3] = {
            MEM32(entry_esp + 4U), MEM32(entry_esp + 8U),
            UINT32_C(0x004251E0)
        };
        g_eax = hle_call_guest(UINT32_C(0x00419DD0), 3, arguments);
        RECOMP_FLAGS_IN();
        _flag_a = entry_esp - 12U;
        _flag_b = 12U;
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    } else {
        g_eax = 0U;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static void spinwin_decimal_descriptor_parse_wrapper(
    uint32_t entry_esp, uint32_t descriptor_entry)
{
    const uint32_t saved_ebp = g_ebp;
    const uint32_t local_record = entry_esp - 0x10U;
    const uint32_t input = MEM32(entry_esp + 8U);
    const uint32_t destination = MEM32(entry_esp + 4U);
    const uint32_t parser_args[7] = {
        local_record, entry_esp + 8U, input, 0U, 0U, 0U, 0U
    };
    const uint32_t descriptor_args[2] = {local_record, destination};
    const uint32_t return_address =
        descriptor_entry == UINT32_C(0x00419F3C)
            ? UINT32_C(0x00419F90) : UINT32_C(0x00419FBD);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    if (entry_esp < 0x34U ||
        !stack_range(entry_esp, 12U) ||
        !stack_range(local_record, 12U) ||
        !stack_range(input, 1U) ||
        !stack_range(destination, 12U)) {
        g_eax = 0U;
        g_ebp = saved_ebp;
        (void)_cf; (void)_flag_a; (void)_flag_b; (void)_flag_k;
        return;
    }

    g_ebp = entry_esp - 4U;
    g_esp = local_record;
    memset(hle_ptr(local_record), 0, 12U);

    if (spinwin_call_hle_frame(
            sub_0041B677, UINT32_C(0x00419F80), parser_args, 7U)) {
        RECOMP_FLAGS_IN();
        if (!spinwin_call_hle_frame(
                descriptor_entry == UINT32_C(0x00419F3C)
                    ? sub_00419F3C : sub_00419F52,
                return_address, descriptor_args, 2U)) {
            g_eax = 0U;
            _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
        } else {
            _flag_a = entry_esp - 0x34U;
            _flag_b = UINT32_C(0x24);
            _cf = (uint32_t)(entry_esp - 0x10U < _flag_a);
            _flag_k = FK_ADD;
        }
    } else {
        g_eax = 0U;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    }
    g_ebp = saved_ebp;
    (void)_cf; (void)_flag_a; (void)_flag_b; (void)_flag_k;
}

void sub_00419F68(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00419F68));
    mach_enter();
    if (stack_range(entry_esp, 12U)) {
        spinwin_decimal_descriptor_parse_wrapper(
            entry_esp, UINT32_C(0x00419F3C));
        _flag_a = entry_esp - 0x34U;
        _flag_b = UINT32_C(0x24);
        _cf = (uint32_t)(entry_esp - 0x10U < _flag_a);
        _flag_k = FK_ADD;
    } else {
        g_eax = 0U;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_00419F95(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00419F95));
    mach_enter();
    if (stack_range(entry_esp, 12U)) {
        spinwin_decimal_descriptor_parse_wrapper(
            entry_esp, UINT32_C(0x00419F52));
        _flag_a = entry_esp - 0x34U;
        _flag_b = UINT32_C(0x24);
        _cf = (uint32_t)(entry_esp - 0x10U < _flag_a);
        _flag_k = FK_ADD;
    } else {
        g_eax = 0U;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    }
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A0C0: decimal digit copy, rounding, and carry-to-scale helper. */

/*
 * sub_0041A19B: convert an IEEE-754 binary64 record into the CRT's
 * normalized 80-bit working record (two significand DWORDs plus exponent).
 */
void sub_0041A19B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx, saved_esi = g_esi;
    const uint32_t saved_edi = g_edi, saved_ebp = g_ebp;
    uint32_t output = 0U, input = 0U;
    uint32_t low = 0U, high = 0U, result_exp = 0U, sign = 0U;
    uint32_t edx_result = 0U, ecx_result = 0U;
    uint32_t exponent = 0U, _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041A19B));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        output = MEM32(entry_esp + 4U);
        input = MEM32(entry_esp + 8U);
        valid = stack_range(output, 10U) && stack_range(input, 8U);
    }

    if (valid) {
        const uint16_t sign_exp = MEM16(input + 6U);
        sign = sign_exp & UINT16_C(0x8000);
        exponent = ((uint32_t)sign_exp >> 4U) & UINT32_C(0x7FF);
        const uint32_t mantissa_high =
            MEM32(input + 4U) & UINT32_C(0x000FFFFF);
        const uint32_t mantissa_low = MEM32(input);

        if (exponent == 0U && mantissa_high == 0U &&
            mantissa_low == 0U) {
            MEM32(output) = 0U;
            MEM32(output + 4U) = 0U;
            MEM16(output + 8U) = 0U;
            low = 0U;
            high = 0U;
            result_exp = 0U;
            /* Native ECX remains the masked exponent (zero) on this path. */
            ecx_result = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_CMP;
        } else {
            uint64_t significand =
                ((uint64_t)mantissa_high << 32U) | mantissa_low;
            significand <<= 11U;
            low = (uint32_t)significand;
            high = (uint32_t)(significand >> 32U);
            edx_result = low;

            if (exponent == 0U) {
                result_exp = UINT32_C(0x3C01);
            } else {
                result_exp = exponent == UINT32_C(0x7FF)
                    ? UINT32_C(0x7FFF)
                    : exponent + UINT32_C(0x3C00);
                high |= UINT32_C(0x80000000);
            }

            while ((high & UINT32_C(0x80000000)) == 0U) {
                /* EDX is loaded with the pre-shift low DWORD on every pass. */
                edx_result = low;
                high = (high << 1U) | (low >> 31U);
                low <<= 1U;
                result_exp = (result_exp - 1U) & UINT32_C(0xFFFF);
            }

            MEM32(output) = low;
            MEM32(output + 4U) = high;
            MEM16(output + 8U) =
                (uint16_t)(sign | (result_exp & UINT32_C(0x7FFF)));
            ecx_result = sign | result_exp;
            _flag_a = sign | result_exp;
            _flag_b = sign | result_exp;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
        g_ecx = ecx_result;
    } else {
        output = 0U;
        g_ecx = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = output;
    g_edx = edx_result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A137: initialize the shared CRT numeric-information record. */
void sub_0041A137(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi, saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t frame_ebp = entry_esp - 4U;
    const uint32_t local = frame_ebp - 0x0CU;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041A137));
    mach_enter();

    if (entry_esp >= 0x20U &&
        stack_range(entry_esp, 12U) &&
        stack_range(local, 12U) &&
        stack_range(UINT32_C(0x00918980), 0x20U)) {
        const uint32_t convert_args[2] = {local, entry_esp + 4U};
        g_ebp = frame_ebp;
        g_esp = frame_ebp - 0x14U;
        memset(hle_ptr(local), 0, 12U);

        if (spinwin_call_hle_frame(
                sub_0041A19B, UINT32_C(0x0041A14C),
                convert_args, 2U)) {
            RECOMP_FLAGS_IN();
            const uint32_t format_args[6] = {
                MEM32(local), MEM32(local + 4U),
                MEM16(local + 8U), 17U, 0U,
                UINT32_C(0x00918980)
            };
            if (spinwin_call_hle_frame(
                    sub_0041BB48, UINT32_C(0x0041A168),
                    format_args, 6U)) {
                RECOMP_FLAGS_IN();
                MEM32(UINT32_C(0x009189A8)) = g_eax;
            } else {
                MEM32(UINT32_C(0x009189A8)) = 0U;
            }
        } else {
            MEM32(UINT32_C(0x009189A8)) = 0U;
        }

        MEM32(UINT32_C(0x009189A0)) =
            (uint32_t)(int32_t)(int8_t)MEM8(UINT32_C(0x00918982));
        MEM32(UINT32_C(0x009189A4)) =
            (uint32_t)(int32_t)(int16_t)MEM16(UINT32_C(0x00918980));
        MEM32(UINT32_C(0x009189AC)) = UINT32_C(0x00918984);
        g_eax = UINT32_C(0x009189A0);
        _flag_a = entry_esp - 0x18U;
        _flag_b = UINT32_C(0x18);
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    } else {
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A37D: locale-aware one-character UTF-16 to ANSI conversion. */
void sub_0041A37D(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t destination_slot = entry_esp + 4U;
    const uint32_t character_slot = entry_esp + 8U;
    const uint32_t original_ebp = g_ebp;
    uint32_t destination = 0U, character = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041A37D));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        destination = MEM32(destination_slot);
        character = MEM16(character_slot);
    }

    g_ebp = entry_esp - 4U;
    if (destination == 0U) {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else if (!stack_range(destination, 1U)) {
        result = UINT32_MAX;
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
        MEM32(UINT32_C(0x00918800)) = UINT32_C(0x2A);
    } else if (MEM32(UINT32_C(0x009189DC)) == 0U) {
        _flag_a = character;
        _flag_b = UINT32_C(0xFF);
        _cf = (uint32_t)(character < UINT32_C(0xFF));
        _flag_k = FK_CMP;
        if (character > UINT32_C(0xFF)) {
            result = UINT32_MAX;
            MEM32(UINT32_C(0x00918800)) = UINT32_C(0x2A);
            _flag_a = UINT32_MAX;
            _flag_b = UINT32_MAX;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            MEM8(destination) = (uint8_t)character;
            result = 1U;
        }
    } else {
        MEM32(destination_slot) = 0U;
        const uint32_t arguments[8] = {
            MEM32(UINT32_C(0x009189EC)), UINT32_C(0x220),
            character_slot, 1U, destination,
            MEM32(UINT32_C(0x00424FB0)), 0U, destination_slot
        };
        result = spinwin_call_import_slot(
            SPINWIN_WIDE_TO_MULTI_BYTE_IAT, 8, arguments);
        RECOMP_FLAGS_IN();

        if (result == 0U || MEM32(destination_slot) != 0U) {
            result = UINT32_MAX;
            MEM32(UINT32_C(0x00918800)) = UINT32_C(0x2A);
            _flag_a = UINT32_MAX;
            _flag_b = UINT32_MAX;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            _flag_a = result;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = result;
    g_ebp = original_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* Shared safe arithmetic for the quotient/remainder entry points. */
static int spinwin_u64_division_arguments(
    uint32_t entry_esp, uint64_t *dividend, uint64_t *divisor)
{
    if (dividend == NULL || divisor == NULL ||
        !stack_range(entry_esp, 20U))
        return 0;
    *dividend = ((uint64_t)MEM32(entry_esp + 8U) << 32U) |
                 MEM32(entry_esp + 4U);
    *divisor = ((uint64_t)MEM32(entry_esp + 16U) << 32U) |
                MEM32(entry_esp + 12U);
    return 1;
}

/* sub_0041A3F0: unsigned 64-bit quotient; see divide-by-zero note below. */
void sub_0041A3F0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx, saved_esi = g_esi;
    uint64_t dividend = 0U, divisor = 0U, quotient = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041A3F0));
    mach_enter();

    valid = spinwin_u64_division_arguments(entry_esp, &dividend, &divisor);
    if (valid && divisor != 0U) {
        quotient = dividend / divisor;
        g_eax = (uint32_t)quotient;
        g_edx = (uint32_t)(quotient >> 32U);
    } else {
        g_eax = 0U;
        g_edx = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    if (valid && (uint32_t)(divisor >> 32U) == 0U) {
        g_ecx = (uint32_t)divisor;
    } else if (valid) {
        g_ecx = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 20U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041A460: unsigned 64-bit remainder; zero divisor returns zero here. */
void sub_0041A460(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    uint64_t dividend = 0U, divisor = 0U, remainder = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041A460));
    mach_enter();

    valid = spinwin_u64_division_arguments(entry_esp, &dividend, &divisor);
    if (valid && divisor != 0U) {
        remainder = dividend % divisor;
        g_eax = (uint32_t)remainder;
        g_edx = (uint32_t)(remainder >> 32U);
    } else {
        g_eax = 0U;
        g_edx = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    if (valid && (uint32_t)(divisor >> 32U) == 0U) {
        g_ecx = (uint32_t)divisor;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    } else if (valid) {
        g_ecx = 0U;
    }
    g_ebx = saved_ebx;
    mach_leave();
    g_esp = entry_esp + 20U;
    RECOMP_FLAGS_OUT();
}

void sub_0041A0C0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx, saved_esi = g_esi;
    const uint32_t saved_edi = g_edi, saved_ebp = g_ebp;
    uint32_t destination = 0U, count = 0U, record = 0U, source = 0U;
    uint32_t cursor = 0U, copied = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0, rounded_overflow = 0;

    RECOMP_ENTER(UINT32_C(0x0041A0C0));
    mach_enter();

    if (stack_range(entry_esp, 16U) && entry_esp >= 16U) {
        destination = MEM32(entry_esp + 4U);
        count = MEM32(entry_esp + 8U);
        record = MEM32(entry_esp + 0x0CU);
        if (stack_range(record, 16U) &&
            stack_range(destination, 2U)) {
            source = MEM32(record + 0x0CU);
            if (stack_range(source, 1U) &&
                ((int32_t)count <= 0 || count <= UINT32_C(0x10000)) &&
                ((int32_t)count <= 0 ||
                 stack_range(destination, count + 2U)))
                valid = 1;
        }
    }

    if (valid) {
        copied = (int32_t)count > 0 ? count : 0U;
        const uint32_t digit_start = destination + 1U;
        cursor = source;

        g_ebp = entry_esp - 4U;
        g_esp = entry_esp - 16U;
        g_ebx = count;
        g_esi = destination;
        g_edi = digit_start;
        g_edx = record;
        g_ecx = cursor;
        MEM8(destination) = (uint8_t)'0';

        if (copied != 0U) {
            g_ebx = 0U;
            for (uint32_t i = 0U; i < copied; ++i) {
                if (!stack_range(cursor, 1U)) {
                    valid = 0;
                    break;
                }
                const uint8_t value = MEM8(cursor);
                if (value != 0U) {
                    g_edx = (uint32_t)(int32_t)(int8_t)value;
                    ++cursor;
                } else {
                    g_edx = (uint32_t)'0';
                }
                MEM8(digit_start + i) = (uint8_t)g_edx;
            }
            g_edx = record;
        }

        if (valid && stack_range(digit_start + copied, 1U)) {
            MEM8(digit_start + copied) = 0U;
            g_ecx = cursor;
            result = destination;

            if ((int32_t)g_ebx >= 0 &&
                MEM8(cursor) >= (uint8_t)'5') {
                uint32_t position = digit_start + copied - 1U;
                while (MEM8(position) == (uint8_t)'9' &&
                       position > destination) {
                    MEM8(position) = (uint8_t)'0';
                    --position;
                }
                MEM8(position) = (uint8_t)(MEM8(position) + 1U);
                if (MEM8(destination) == (uint8_t)'1') {
                    const uint32_t old_scale = MEM32(record + 4U);
                    MEM32(record + 4U) = old_scale + 1U;
                    rounded_overflow = 1;
                    _flag_a = old_scale;
                    _flag_b = 1U;
                    _cf = 0U;
                    _flag_k = FK_INC;
                }
            }

            if (valid && !rounded_overflow) {
                uint32_t length = 0U;
                while (length <= copied &&
                       stack_range(digit_start + length, 1U) &&
                       MEM8(digit_start + length) != 0U)
                    ++length;
                if (length > copied ||
                    !stack_range(destination, length + 1U) ||
                    !stack_range(digit_start, length + 1U)) {
                    valid = 0;
                } else {
                    memmove(hle_ptr(destination), hle_ptr(digit_start),
                            (size_t)length + 1U);
                    _flag_a = entry_esp - 32U;
                    _flag_b = 16U;
                    _cf = (uint32_t)(entry_esp - 16U < _flag_a);
                    _flag_k = FK_ADD;
                }
            }
        } else {
            valid = 0;
        }
    }

    if (!valid) {
        result = 0U;
        _flag_a = 0U; _flag_b = 0U; _cf = 0U; _flag_k = FK_TEST;
    }
    g_eax = result;
    g_edx = record;
    g_ebx = saved_ebx; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_0041B677(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t output = 0U;
    uint32_t end_pointer = 0U;
    uint32_t input = 0U;
    uint32_t initialize_output = 0U;
    uint32_t caller_scale_add = 0U;
    uint32_t caller_scale_sub = 0U;
    uint32_t sign_mask = 0U;
    uint32_t digit_buffer = 0U;
    uint32_t temporary = 0U;
    uint32_t cursor = 0U;
    uint32_t end_cursor = 0U;
    uint32_t count = 0U;
    int32_t decimal_scale = 0;
    int32_t exponent_sign = 1;
    uint32_t exponent_value = 0U;
    uint32_t status = 4U;
    uint32_t result_low = 0U;
    uint32_t result_middle = 0U;
    uint32_t result_high = 0U;
    uint32_t result_exponent = 0U;
    uint32_t flag_value = 0U;
    int frame_valid = 0;
    int input_valid = 0;
    int has_number = 0;
    int has_decimal = 0;
    int has_exponent = 0;
    int exponent_consumed = 0;
    int leading_integer_zeroes_only = 0;
    int overflow = 0;
    int underflow = 0;

    RECOMP_ENTER(UINT32_C(0x0041B677));
    mach_enter();

    if (entry_esp >= UINT32_C(0x6C) &&
        stack_range(entry_esp - UINT32_C(0x6C),
                    UINT32_C(0x8C)) &&
        stack_range(entry_esp, 32U)) {
        const uint32_t frame_ebp = entry_esp - 4U;
        const uint32_t locals = frame_ebp - UINT32_C(0x5C);
        const uint32_t current_esp = locals - 12U;

        /* Native prologue: PUSH EBP / MOV EBP,ESP / SUB ESP,5C /
         * PUSH EBX / PUSH ESI / PUSH EDI. */
        MEM32(frame_ebp) = saved_ebp;
        MEM32(current_esp + 8U) = saved_ebx;
        MEM32(current_esp + 4U) = saved_esi;
        MEM32(current_esp) = saved_edi;
        g_ebp = frame_ebp;
        g_esp = current_esp;

        output = MEM32(frame_ebp + 8U);
        end_pointer = MEM32(frame_ebp + 0x0CU);
        input = MEM32(frame_ebp + 0x10U);
        initialize_output = MEM32(frame_ebp + 0x14U);
        caller_scale_add = MEM32(frame_ebp + 0x18U);
        caller_scale_sub = MEM32(frame_ebp + 0x1CU);
        const uint32_t allow_sign_after_mantissa =
            MEM32(frame_ebp + 0x20U);

        digit_buffer = frame_ebp - UINT32_C(0x5C);
        temporary = frame_ebp - UINT32_C(0x40);

        if (stack_range(output, 12U) &&
            stack_range(end_pointer, 4U) &&
            stack_range(input, 1U) &&
            stack_range(UINT32_C(0x00424FB4), 4U) &&
            stack_range(UINT32_C(0x00424FBC), 4U)) {
            frame_valid = 1;
            input_valid = 1;
            memset(hle_ptr(locals), 0, 0x5CU);
            MEM32(frame_ebp - 0x0CU) = digit_buffer;
            MEM32(frame_ebp - 0x28U) = 0U;
            MEM32(frame_ebp - 0x18U) = 1U;
            MEM32(frame_ebp - 0x04U) = 0U;
            MEM32(frame_ebp - 0x10U) = 0U;
            MEM32(frame_ebp - 0x24U) = 0U;
            MEM32(frame_ebp - 0x20U) = 0U;
            MEM32(frame_ebp - 0x2CU) = 0U;
            MEM32(frame_ebp - 0x30U) = 0U;
            MEM32(frame_ebp - 0x1CU) = 0U;
            MEM32(frame_ebp - 0x08U) = 0U;
            MEM32(frame_ebp - 0x14U) = 1U;
            MEM32(frame_ebp + 0x10U) = input;

            /* Skip only the four whitespace bytes recognized by the native
             * entry: SPACE, TAB, LF and CR. */
            cursor = input;
            for (uint32_t skipped = 0U; skipped < UINT32_C(0x10000);
                 ++skipped) {
                if (!stack_range(cursor, 1U)) {
                    input_valid = 0;
                    break;
                }
                const uint8_t ch = MEM8(cursor);
                if (ch != UINT8_C(0x20) && ch != UINT8_C(0x09) &&
                    ch != UINT8_C(0x0A) && ch != UINT8_C(0x0D)) {
                    break;
                }
                if (cursor == UINT32_MAX) {
                    input_valid = 0;
                    break;
                }
                ++cursor;
            }
            if (input_valid && stack_range(cursor, 1U)) {
                uint8_t ch = MEM8(cursor);

                /* Optional leading sign. */
                if (ch == (uint8_t)'+' || ch == (uint8_t)'-') {
                    if (ch == (uint8_t)'-') {
                        sign_mask = UINT32_C(0x8000);
                        MEM32(frame_ebp - 0x28U) = sign_mask;
                    }
                    ++cursor;
                    if (!stack_range(cursor, 1U)) {
                        input_valid = 0;
                    }
                }

                /* Integer digits. Leading zeroes are consumed without
                 * occupying the significant-digit buffer. */
                int saw_nonzero_integer_digit = 0;
                if (input_valid) {
                    while (stack_range(cursor, 1U) &&
                           spinwin_parser_is_digit(MEM8(cursor))) {
                        ch = MEM8(cursor);
                        has_number = 1;
                        if (count == 0U && !saw_nonzero_integer_digit &&
                            ch == (uint8_t)'0') {
                            leading_integer_zeroes_only = 1;
                        } else {
                            saw_nonzero_integer_digit = 1;
                            leading_integer_zeroes_only = 0;
                            if (count < 25U) {
                                MEM8(digit_buffer + count) =
                                    (uint8_t)(ch - (uint8_t)'0');
                                ++count;
                            } else {
                                ++decimal_scale;
                            }
                        }
                        ++cursor;
                    }
                }

                /* The locale decimal separator starts the fractional scan.
                 * Each retained fractional digit moves the decimal scale
                 * down by one; leading fractional zeroes do so even before
                 * a nonzero significand digit has been stored. */
                const uint8_t decimal_separator =
                    MEM8(UINT32_C(0x00424FB4));
                if (input_valid && stack_range(cursor, 1U) &&
                    MEM8(cursor) == decimal_separator) {
                    has_decimal = 1;
                    leading_integer_zeroes_only = 0;
                    ++cursor;
                    while (stack_range(cursor, 1U) &&
                           spinwin_parser_is_digit(MEM8(cursor))) {
                        ch = MEM8(cursor);
                        has_number = 1;
                        if (count == 0U && ch == (uint8_t)'0') {
                            --decimal_scale;
                        } else if (count < 25U) {
                            MEM8(digit_buffer + count) =
                                (uint8_t)(ch - (uint8_t)'0');
                            ++count;
                            --decimal_scale;
                        }
                        ++cursor;
                    }
                }

                /* D/d and E/e are both native exponent introducers. A marker
                 * with no following exponent digit is left unconsumed. */
                if (input_valid && has_number && stack_range(cursor, 1U)) {
                    ch = MEM8(cursor);
                    if (ch == (uint8_t)'D' || ch == (uint8_t)'d' ||
                        ch == (uint8_t)'E' || ch == (uint8_t)'e') {
                        const uint32_t exponent_marker = cursor;
                        uint32_t exponent_cursor = cursor + 1U;
                        int32_t parsed_exponent_sign = 1;
                        int exponent_has_digit = 0;
                        if (stack_range(exponent_cursor, 1U)) {
                            const uint8_t sign_ch = MEM8(exponent_cursor);
                            if (sign_ch == (uint8_t)'+' ||
                                sign_ch == (uint8_t)'-') {
                                if (sign_ch == (uint8_t)'-')
                                    parsed_exponent_sign = -1;
                                ++exponent_cursor;
                            }
                        }

                        while (stack_range(exponent_cursor, 1U) &&
                               spinwin_parser_is_digit(
                                   MEM8(exponent_cursor))) {
                            const uint8_t digit_ch = MEM8(exponent_cursor);
                            exponent_has_digit = 1;
                            if (exponent_value <= UINT32_C(0x1450)) {
                                const uint32_t next =
                                    exponent_value * 10U +
                                    (uint32_t)(digit_ch - (uint8_t)'0');
                                exponent_value =
                                    next > UINT32_C(0x1450) ?
                                    UINT32_C(0x1451) : next;
                            }
                            ++exponent_cursor;
                        }

                        if (exponent_has_digit) {
                            exponent_consumed = 1;
                            cursor = exponent_cursor;
                            exponent_sign = parsed_exponent_sign;
                            has_exponent = exponent_value != 0U;
                            MEM32(frame_ebp - 0x20U) =
                                has_exponent ? 1U : 0U;
                            MEM32(frame_ebp - 0x1CU) = exponent_value;
                            MEM32(frame_ebp - 0x18U) =
                                (uint32_t)exponent_sign;
                        } else {
                            cursor = exponent_marker;
                            exponent_value = 0U;
                        }
                    }
                }

                /* A sign following a completed mantissa is normally a
                 * delimiter. The optional seventh argument enables the
                 * native exponent-sign continuation. */
                if (input_valid && allow_sign_after_mantissa != 0U &&
                    stack_range(cursor, 1U) &&
                    (MEM8(cursor) == (uint8_t)'+' ||
                     MEM8(cursor) == (uint8_t)'-')) {
                    const uint8_t sign_ch = MEM8(cursor);
                    ++cursor;
                    if (sign_ch == (uint8_t)'-')
                        exponent_sign = -1;
                    MEM32(frame_ebp - 0x18U) =
                        (uint32_t)exponent_sign;
                }

                if (leading_integer_zeroes_only && !has_decimal &&
                    !exponent_consumed) {
                    /* The native leading-zero state backs the cursor to the
                     * original input when it sees no decimal/exponent suffix. */
                    cursor = input;
                }

                if (!has_number) {
                    /* The native no-conversion branch restores the caller's
                     * original string pointer, including leading whitespace. */
                    cursor = input;
                    status = 4U;
                } else {
                    /* Match the parser's 25th-digit reduction step. */
                    if (count > 24U) {
                        if (MEM8(digit_buffer + 23U) >= 5U)
                            MEM8(digit_buffer + 23U) =
                                (uint8_t)(MEM8(digit_buffer + 23U) + 1U);
                        count = 24U;
                        ++decimal_scale;
                    }

                    /* Strip insignificant trailing zeroes and compensate
                     * the decimal power for every removed digit. */
                    while (count != 0U &&
                           MEM8(digit_buffer + count - 1U) == 0U) {
                        --count;
                        ++decimal_scale;
                    }

                    if (count != 0U) {
                        const uint32_t convert_args[3] = {
                            digit_buffer, count, temporary
                        };
                        if (spinwin_call_hle_frame(
                                sub_0041B5B0, UINT32_C(0x0041BA46),
                                convert_args, 3U)) {
                            RECOMP_FLAGS_IN();
                        }
                    }

                    int64_t scale = (int64_t)decimal_scale;
                    if (has_exponent) {
                        scale += (int64_t)exponent_sign *
                                 (int64_t)exponent_value;
                    } else {
                        scale += (int64_t)(int32_t)caller_scale_add;
                    }
                    if (!has_decimal)
                        scale -= (int64_t)(int32_t)caller_scale_sub;

                    if (scale > INT32_C(0x1450)) {
                        overflow = 1;
                    } else if (scale < -INT32_C(0x1450)) {
                        underflow = 1;
                    } else if (count != 0U) {
                        const uint32_t scale_args[3] = {
                            temporary, (uint32_t)(int32_t)scale,
                            initialize_output
                        };
                        if (spinwin_call_hle_frame(
                                sub_0041C33F, UINT32_C(0x0041BABC),
                                scale_args, 3U)) {
                            RECOMP_FLAGS_IN();
                        }
                    }

                    status = overflow ? 2U : 1U;
                }

                /* All-zero values stay zero, but retain successful status. */
                if (!overflow && !underflow && has_number && count == 0U) {
                    result_low = 0U;
                    result_middle = 0U;
                    result_high = 0U;
                    result_exponent = sign_mask;
                    flag_value = sign_mask;
                } else if (overflow) {
                    result_low = 0U;
                    result_middle = 0U;
                    result_high = UINT32_C(0x80000000);
                    result_exponent = UINT32_C(0x7FFF) | sign_mask;
                    flag_value = result_exponent;
                } else if (underflow || !has_number) {
                    result_low = 0U;
                    result_middle = 0U;
                    result_high = 0U;
                    result_exponent = sign_mask;
                    flag_value = sign_mask;
                } else {
                    result_low = MEM32(temporary);
                    result_middle = MEM32(temporary + 2U);
                    result_high = MEM32(temporary + 6U);
                    flag_value = MEM32(temporary + 10U) | sign_mask;
                    result_exponent = flag_value & UINT32_C(0xFFFF);
                }
            } else {
                input_valid = 0;
                cursor = input;
            }

            end_cursor = has_number && input_valid ? cursor : input;
            MEM32(end_pointer) = end_cursor;
            MEM16(output) = (uint16_t)result_low;
            MEM32(output + 2U) = result_middle;
            MEM32(output + 6U) = result_high;
            MEM16(output + 10U) = (uint16_t)result_exponent;
        }
    }

    if (!frame_valid) {
        status = 4U;
        result_low = 0U;
        result_middle = 0U;
        result_high = 0U;
        result_exponent = 0U;
        flag_value = 0U;
    }

    g_eax = status;
    g_ecx = output;
    g_edx = result_low;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;

    _flag_a = flag_value;
    _flag_b = flag_value;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
}



/*
 * sub_0041C319 and sub_0041C33A are tails inside sub_0041C11F's frame.
 * C319 stores the final low exponent word, then both entries restore the
 * parent's saved EDI/ESI/EBX and execute LEAVE; RET.
 */
void sub_0041C319(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C319));
    mach_enter();

    if (g_esi <= UINT32_MAX - 12U && stack_range(g_esi + 10U, 2U))
        MEM16(g_esi + 10U) = (uint16_t)g_eax;

    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041C33A: shared wide-converter POP/LEAVE/RET continuation. */
void sub_0041C33A(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041C33A));
    mach_enter();
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * Common body behind the two static CRT initializer thunks at 0x41C518 and
 * 0x41C538. The original saves EBX/ESI/EDI, forwards the four caller
 * arguments plus the fixed object pointer and three zero DWORDs to
 * sub_004166FB, stores that result over the caller's fourth argument, and
 * returns it in EAX. The ADD ESP,0x20 after the helper is the final flag
 * producer.
 */
static void spinwin_static_crt_initializer(uint32_t object_address,
                                           uint32_t entrypoint)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(entrypoint);
    mach_enter();

    if (stack_range(entry_esp, 20U)) {
        const uint32_t helper_args[8] = {
            MEM32(entry_esp + 4U),
            MEM32(entry_esp + 8U),
            MEM32(entry_esp + 12U),
            MEM32(entry_esp + 16U),
            object_address,
            0U, 0U, 0U
        };

        result = hle_call_guest(UINT32_C(0x004166FB), 8, helper_args);
        RECOMP_FLAGS_IN();

        /* The shared body overwrites its fourth stack argument with EAX. */
        MEM32(entry_esp + 16U) = result;

        /* Emulate ADD ESP,0x20 after the eight-argument helper call. */
        _flag_a = entry_esp - 20U;
        _flag_b = UINT32_C(0x20);
        _cf = (uint32_t)((_flag_a + _flag_b) < _flag_a);
        _flag_k = FK_ADD;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041C518: shared static initializer for object 0x0041D9D8. */
void sub_0041C518(void)
{
    spinwin_static_crt_initializer(
        UINT32_C(0x0041D9D8), UINT32_C(0x0041C518));
}

/* sub_0041C538: shared static initializer for object 0x0041DA00. */
void sub_0041C538(void)
{
    spinwin_static_crt_initializer(
        UINT32_C(0x0041DA00), UINT32_C(0x0041C538));
}



/*
 * The 0x41C510 and 0x41C530 entries are tail continuations from an active
 * SEH parent frame. Each loads the object pointer from [EBP-0x10] and jumps
 * to the one-instruction leaf at 0x0040B4C0, which stores vtable 0x0041D434
 * through ECX and returns. No flags are changed by the original sequence.
 */
static void spinwin_crt_seh_vtable_continuation(uint32_t entrypoint)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame = g_ebp;
    uint32_t object = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(entrypoint);
    mach_enter();

    if (frame >= 0x10U && stack_range(frame - 0x10U, 4U)) {
        object = MEM32(frame - 0x10U);
        g_ecx = object;
        if (stack_range(object, 4U))
            MEM32(object) = UINT32_C(0x0041D434);
    }

    mach_leave();
    /* The tail-called 0x0040B4C0 finishes with RET into the SEH owner. */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041C510: install the CRT vtable from the parent SEH frame. */
void sub_0041C510(void)
{
    spinwin_crt_seh_vtable_continuation(UINT32_C(0x0041C510));
}

/* sub_0041C530: second parent-frame vtable installation continuation. */
void sub_0041C530(void)
{
    spinwin_crt_seh_vtable_continuation(UINT32_C(0x0041C530));
}


/*
 * Shared CRT stream epilogues. Each enters with the parent frame active:
 * POP EDI; POP ESI; POP EBX; LEAVE; RET. The checked helper restores those
 * saved values without changing the parent routine's EAX or x87 state.
 */

/*
 * sub_004180EC: calculate the logical position of a buffered CRT stream.
 *
 * Start with the descriptor's physical file position. For ordinary streams,
 * subtract the unread byte count. The special buffered path accounts for
 * bytes consumed from the buffer, text-mode LF expansion, the EOF position,
 * and the descriptor's buffer mode/size. The original uses the seek helper
 * for SEEK_CUR, SEEK_END, and restoring the original position.
 */
void sub_004180EC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t frame_ebp = entry_esp - 4U;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U;
    uint32_t _flag_a = UINT32_MAX;
    uint32_t _flag_b = UINT32_MAX;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x004180EC));
    mach_enter();

    if (entry_esp >= 0x1CU &&
        stack_range(entry_esp - 0x1CU, 0x20U) &&
        stack_range(entry_esp, 8U)) {
        const uint32_t stream = MEM32(entry_esp + 4U);

        if (stack_range(stream, 0x1CU)) {
            const uint32_t descriptor = MEM32(stream + 0x10U);
            uint32_t stream_count = MEM32(stream + 4U);
            const uint32_t stream_flags = MEM32(stream + 0x0CU);
            const uint32_t descriptor_count =
                MEM32(UINT32_C(0x00919D60));
            uint32_t record =
                descriptor < descriptor_count
                    ? spinwin_allocator_page_record(descriptor) : 0U;
            uint32_t file_position = 0U;
            uint32_t buffered_count = 0U;
            uint32_t adjustment = 0U;
            int valid = 1;

            MEM32(frame_ebp) = caller_ebp;
            MEM32(frame_ebp - 0x10U) = saved_ebx;
            MEM32(frame_ebp - 0x14U) = saved_esi;
            MEM32(frame_ebp - 0x18U) = saved_edi;
            MEM32(frame_ebp - 0x0CU) = descriptor;
            MEM32(frame_ebp - 0x08U) = 0U;
            MEM32(frame_ebp - 0x04U) = 0U;
            g_ebp = frame_ebp;
            g_esp = entry_esp - 0x1CU;
            g_ebx = 0U;
            g_esi = descriptor;
            g_edi = stream;

            if ((int32_t)stream_count < 0) {
                stream_count = 0U;
                MEM32(stream + 4U) = 0U;
            }

            {
                const uint32_t seek_args[3] = {
                    descriptor, 0U, 1U
                };
                file_position = hle_call_guest(
                    UINT32_C(0x00418052), 3, seek_args);
                RECOMP_FLAGS_IN();
            }
            MEM32(frame_ebp - 0x04U) = file_position;

            _flag_a = file_position;
            _flag_b = 0U;
            _cf = 0U; /* CMP file_position, 0 is unsigned no-borrow. */
            _flag_k = FK_CMP;

            if ((int32_t)file_position < 0) {
                result = UINT32_MAX;
                _flag_a = UINT32_MAX;
                _flag_b = UINT32_MAX;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else if ((stream_flags & UINT32_C(0x108)) == 0U) {
                result = file_position - stream_count;
                _flag_a = file_position;
                _flag_b = stream_count;
                _cf = (uint32_t)(file_position < stream_count);
                _flag_k = FK_CMP;
            } else {
                const uint32_t stream_pointer = MEM32(stream);
                const uint32_t stream_base = MEM32(stream + 8U);
                uint32_t descriptor_flags = 0U;

                buffered_count = stream_pointer - stream_base;
                MEM32(frame_ebp - 0x08U) = buffered_count;
                g_eax = stream_pointer;
                g_ecx = stream_base;
                g_ebx = buffered_count;
                g_edx = stream_flags;

                /*
                 * For the low stream mode bits, the descriptor's text flag
                 * controls whether LF bytes already consumed from the buffer
                 * contribute to the logical file position.
                 */
                if ((stream_flags & 3U) != 0U) {
                    if (record == 0U) {
                        valid = 0;
                    } else {
                        descriptor_flags = MEM8(record + 4U);
                        if ((descriptor_flags & UINT32_C(0x80)) != 0U &&
                            stream_pointer > stream_base) {
                            const uint32_t scan_length =
                                stream_pointer - stream_base;
                            if (!stack_range(stream_base, scan_length)) {
                                valid = 0;
                            } else {
                                for (uint32_t i = 0U;
                                     i < scan_length; ++i) {
                                    if (MEM8(stream_base + i) ==
                                        UINT8_C(0x0A)) {
                                        ++buffered_count;
                                    }
                                }
                                MEM32(frame_ebp - 0x08U) =
                                    buffered_count;
                            }
                        }
                    }
                } else if ((stream_flags & UINT32_C(0x80)) == 0U) {
                    valid = 0;
                }

                if (!valid) {
                    MEM32(UINT32_C(0x00918800)) = UINT32_C(0x16);
                    result = UINT32_MAX;
                    _flag_a = UINT32_MAX;
                    _flag_b = UINT32_MAX;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                } else if (file_position == 0U) {
                    result = buffered_count;
                    _flag_a = file_position;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_CMP;
                } else if ((stream_flags & 1U) == 0U) {
                    result = buffered_count + file_position;
                    _flag_a = buffered_count;
                    _flag_b = file_position;
                    _cf = (uint32_t)(result < buffered_count);
                    _flag_k = FK_ADD;
                    g_ecx = file_position;
                } else if (stream_count == 0U) {
                    buffered_count = 0U;
                    MEM32(frame_ebp - 0x08U) = 0U;
                    result = file_position;
                    _flag_a = 0U;
                    _flag_b = file_position;
                    _cf = 0U;
                    _flag_k = FK_ADD;
                    g_ecx = file_position;
                } else {
                    adjustment = file_position - stream_base + stream_count;
                    MEM32(entry_esp + 4U) = adjustment;

                    if (record == 0U)
                        record = spinwin_allocator_page_record(descriptor);
                    if (record == 0U) {
                        valid = 0;
                    } else {
                        descriptor_flags = MEM8(record + 4U);
                    }

                    if (valid &&
                        (descriptor_flags & UINT32_C(0x80)) != 0U) {
                        uint32_t end_position;
                        const uint32_t end_args[3] = {
                            descriptor, 0U, 2U
                        };
                        end_position = hle_call_guest(
                            UINT32_C(0x00418052), 3, end_args);
                        RECOMP_FLAGS_IN();

                        _flag_a = end_position;
                        _flag_b = file_position;
                        _cf = (uint32_t)(end_position < file_position);
                        _flag_k = FK_CMP;

                        if (end_position == file_position) {
                            const uint32_t scan_end =
                                stream_base + adjustment;
                            if (scan_end > stream_base) {
                                const uint32_t scan_length =
                                    scan_end - stream_base;
                                if (!stack_range(stream_base, scan_length)) {
                                    valid = 0;
                                } else {
                                    for (uint32_t i = 0U;
                                         i < scan_length; ++i) {
                                        if (MEM8(stream_base + i) ==
                                            UINT8_C(0x0A)) {
                                            ++adjustment;
                                        }
                                    }
                                }
                            }

                            if (valid &&
                                (MEM8(stream + 0x0DU) &
                                 UINT8_C(0x20)) != 0U) {
                                ++adjustment;
                            }
                        } else {
                            const uint32_t restore_args[3] = {
                                descriptor, file_position, 0U
                            };
                            (void)hle_call_guest(
                                UINT32_C(0x00418052), 3, restore_args);
                            RECOMP_FLAGS_IN();

                            adjustment = UINT32_C(0x200);
                            const uint32_t computed_adjustment =
                                file_position - stream_base + stream_count;
                            if (computed_adjustment > UINT32_C(0x200) ||
                                (stream_flags & UINT32_C(0x08)) == 0U ||
                                (stream_flags & UINT32_C(0x400)) != 0U) {
                                adjustment = MEM32(stream + 0x18U);
                            }
                            if ((descriptor_flags & UINT32_C(0x04)) != 0U)
                                ++adjustment;
                        }
                    }

                    if (!valid) {
                        MEM32(UINT32_C(0x00918800)) = UINT32_C(0x16);
                        result = UINT32_MAX;
                        _flag_a = UINT32_MAX;
                        _flag_b = UINT32_MAX;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    } else {
                        MEM32(entry_esp + 4U) = adjustment;
                        file_position -= adjustment;
                        MEM32(frame_ebp - 0x04U) = file_position;
                        result = buffered_count + file_position;
                        _flag_a = buffered_count;
                        _flag_b = file_position;
                        _cf = (uint32_t)(result < buffered_count);
                        _flag_k = FK_ADD;
                        g_ecx = file_position;
                    }
                }
            }
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = caller_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00418237: add the stream-position correction locals, then restore frame. */
void sub_00418237(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00418237));
    mach_enter();

    if (frame_ebp >= 8U && stack_range(frame_ebp - 8U, 8U)) {
        const uint32_t buffered_count = MEM32(frame_ebp - 8U);
        const uint32_t file_position = MEM32(frame_ebp - 4U);
        g_ecx = file_position;
        g_eax = buffered_count + file_position;
        _flag_a = buffered_count;
        _flag_b = file_position;
        _cf = (uint32_t)(g_eax < buffered_count);
        _flag_k = FK_ADD;
    }

    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);
    mach_leave();
    RECOMP_FLAGS_OUT();
}

void sub_0041804D(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x0041804D));
    mach_enter();
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);
    mach_leave();
    RECOMP_FLAGS_OUT();
}

void sub_0041823F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x0041823F));
    mach_enter();
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_00418244 calls the optional one-argument predicate at 0x00918860.
 * The original pops its forwarded argument into ECX and returns EAX=0/1.
 */
void sub_00418244(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00418244));
    mach_enter();

    uint32_t result = 0U;
    if (stack_range(entry_esp, 8U) &&
        stack_range(UINT32_C(0x00918860), 4U)) {
        const uint32_t callback = MEM32(UINT32_C(0x00918860));
        if (callback != 0U) {
            const uint32_t argument = MEM32(entry_esp + 4U);
            const uint32_t callback_result =
                hle_call_guest(callback, 1, &argument);
            g_ecx = argument;
            result = callback_result != 0U ? 1U : 0U;
            _flag_a = callback_result;
            _flag_b = callback_result;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041825F: initialize the process memory-manager resource.
 *
 * Request the initial 4 KiB resource through the callback at 0x0041D08C,
 * publish its handle, and create the allocator's bookkeeping block. If the
 * allocator cannot be initialized, release the resource through 0x0041D090.
 */
void sub_0041825F(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t result = 0U;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x0041825F));
    mach_enter();

    if (stack_range(entry_esp, 8U) &&
        stack_range(UINT32_C(0x0041D08C), 4U) &&
        stack_range(UINT32_C(0x00919D7C), 4U)) {
        const uint32_t mode =
            MEM32(entry_esp + 4U) == 0U ? 1U : 0U;
        const uint32_t create_args[3] = {
            mode, UINT32_C(0x1000), 0U
        };
        const uint32_t create_target =
            MEM32(UINT32_C(0x0041D08C));
        const uint32_t resource_handle =
            create_target != 0U
                ? hle_call_guest(create_target, 3, create_args) : 0U;
        RECOMP_FLAGS_IN();

        MEM32(UINT32_C(0x00919D7C)) = resource_handle;
        _flag_a = resource_handle;
        _flag_b = resource_handle;
        _cf = 0U;
        _flag_k = FK_TEST;

        if (resource_handle != 0U) {
            const uint32_t initialized =
                hle_call_guest(UINT32_C(0x0041829B), 0, NULL);
            RECOMP_FLAGS_IN();

            if (initialized != 0U) {
                result = 1U;
                _flag_a = initialized;
                _flag_b = initialized;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else {
                const uint32_t release_target =
                    MEM32(UINT32_C(0x0041D090));
                if (release_target != 0U) {
                    (void)hle_call_guest(
                        release_target, 1, &resource_handle);
                    RECOMP_FLAGS_IN();
                }
                result = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        } else {
            result = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041829B: allocate and initialize the allocator's bookkeeping block. */
void sub_0041829B(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t result = 0U;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_TEST;

    RECOMP_ENTER(UINT32_C(0x0041829B));
    mach_enter();

    if (stack_range(entry_esp, 4U) &&
        stack_range(UINT32_C(0x0041D108), 4U) &&
        stack_range(UINT32_C(0x00919D64), 28U)) {
        const uint32_t heap_handle =
            MEM32(UINT32_C(0x00919D7C));
        const uint32_t alloc_args[3] = {
            heap_handle, 0U, UINT32_C(0x140)
        };
        const uint32_t alloc_target =
            MEM32(UINT32_C(0x0041D108));
        const uint32_t allocation =
            alloc_target != 0U
                ? hle_call_guest(alloc_target, 3, alloc_args) : 0U;

        MEM32(UINT32_C(0x00919D78)) = allocation;
        _flag_a = allocation;
        _flag_b = allocation;
        _cf = 0U;
        _flag_k = FK_TEST;

        if (allocation != 0U) {
            MEM32(UINT32_C(0x00919D70)) = 0U;
            MEM32(UINT32_C(0x00919D74)) = 0U;
            MEM32(UINT32_C(0x00919D6C)) = allocation;
            MEM32(UINT32_C(0x00919D64)) = UINT32_C(0x10);
            result = 1U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * sub_0041862F: allocate from the region's 32 KiB small-block segments.
 * Region summary masks select a descriptor, per-segment masks select the
 * smallest eligible size-class list, and the chosen free block is split from
 * its high end. When the active region has no suitable block, the routine
 * initializes an unused segment or appends a new 1 MiB region.
 */
void sub_0041862F(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x0041862F));
    mach_enter();

    if (stack_range(entry_esp, 8U) &&
        stack_range(UINT32_C(0x00919D74), 4U) &&
        stack_range(UINT32_C(0x00919D78), 4U) &&
        stack_range(UINT32_C(0x00919D6C), 4U)) {
        const uint32_t requested = MEM32(entry_esp + 4U);
        const uint32_t aligned_size =
            (requested + UINT32_C(0x17)) & UINT32_C(0xFFFFFFF0);
        const uint32_t minimum_class = (aligned_size >> 4U) - 1U;
        uint32_t low_mask = UINT32_MAX;
        uint32_t high_mask = UINT32_MAX;
        uint32_t region = 0U;
        uint32_t metadata = 0U;
        uint32_t group = UINT32_MAX;
        uint32_t size_class = UINT32_MAX;
        int initialize_segment = 0;

        if (minimum_class < 32U) {
            low_mask = UINT32_MAX >> minimum_class;
        } else {
            low_mask = 0U;
            high_mask = UINT32_MAX >> ((minimum_class - 32U) & 31U);
        }

        {
            const uint32_t count = MEM32(UINT32_C(0x00919D74));
            const uint32_t table = MEM32(UINT32_C(0x00919D78));
            const uint64_t table_bytes = (uint64_t)count * 20U;
            const uint64_t table_end64 = (uint64_t)table + table_bytes;

            if (table_end64 <= UINT32_MAX &&
                (count == 0U || stack_range(table, (uint32_t)table_bytes))) {
                const uint32_t table_end = (uint32_t)table_end64;
                uint32_t active = MEM32(UINT32_C(0x00919D6C));
                if (active < table || active >= table_end ||
                    ((active - table) % 20U) != 0U)
                    active = table;

                /* First try the active descriptor and later table entries. */
                for (uint32_t candidate = active;
                     candidate < table_end; candidate += 20U) {
                    if (stack_range(candidate, 20U) &&
                        (((MEM32(candidate) & low_mask) |
                          (MEM32(candidate + 4U) & high_mask)) != 0U)) {
                        region = candidate;
                        break;
                    }
                }

                /* Then wrap to descriptors preceding the active one. */
                if (region == 0U) {
                    for (uint32_t candidate = table;
                         candidate < active; candidate += 20U) {
                        if (stack_range(candidate, 20U) &&
                            (((MEM32(candidate) & low_mask) |
                              (MEM32(candidate + 4U) & high_mask)) != 0U)) {
                            region = candidate;
                            break;
                        }
                    }
                }

                /* A descriptor with an uninitialized 32 KiB segment can
                 * replenish its free lists before a new region is allocated. */
                if (region == 0U) {
                    for (uint32_t candidate = table;
                         candidate < active; candidate += 20U) {
                        if (stack_range(candidate, 20U) &&
                            MEM32(candidate + 8U) != 0U) {
                            region = candidate;
                            initialize_segment = 1;
                            break;
                        }
                    }
                }
            }
        }

        if (region == 0U) {
            region = spinwin_invoke_hle(sub_00418938, NULL, 0U);
            RECOMP_FLAGS_IN();
            initialize_segment = region != 0U;
        }

        if (region != 0U && stack_range(region, 20U)) {
            if (initialize_segment) {
                const uint32_t args[1] = {region};
                const uint32_t new_group =
                    spinwin_invoke_hle(sub_004189E9, args, 1U);
                RECOMP_FLAGS_IN();
                if (new_group != UINT32_MAX &&
                    stack_range(MEM32(region + 0x10U), UINT32_C(0x41C4))) {
                    metadata = MEM32(region + 0x10U);
                    MEM32(metadata) = new_group;
                } else {
                    region = 0U;
                }
            } else {
                metadata = MEM32(region + 0x10U);
            }
        } else {
            region = 0U;
        }

        if (region != 0U && metadata != 0U &&
            stack_range(metadata, UINT32_C(0x41C4))) {
            const uint32_t current_group = MEM32(metadata);

            /* Prefer the segment most recently used by this region. */
            if (current_group < 32U) {
                const uint32_t low =
                    MEM32(metadata + 0x44U + current_group * 4U) & low_mask;
                const uint32_t high =
                    MEM32(metadata + 0xC4U + current_group * 4U) & high_mask;
                if ((low | high) != 0U)
                    group = current_group;
            }

            /* Otherwise find the first segment with an eligible free class. */
            if (group == UINT32_MAX) {
                for (uint32_t candidate = 0U; candidate < 32U; ++candidate) {
                    const uint32_t low =
                        MEM32(metadata + 0x44U + candidate * 4U) & low_mask;
                    const uint32_t high =
                        MEM32(metadata + 0xC4U + candidate * 4U) & high_mask;
                    if ((low | high) != 0U) {
                        group = candidate;
                        break;
                    }
                }
            }

            if (group < 32U) {
                const uint32_t low =
                    MEM32(metadata + 0x44U + group * 4U) & low_mask;
                const uint32_t high =
                    MEM32(metadata + 0xC4U + group * 4U) & high_mask;
                uint32_t candidates = low;
                uint32_t class_base = 0U;

                if (candidates == 0U) {
                    candidates = high;
                    class_base = 32U;
                }
                if (candidates != 0U) {
                    uint32_t leading = 0U;
                    while ((candidates & UINT32_C(0x80000000)) == 0U &&
                           leading < 32U) {
                        candidates <<= 1U;
                        ++leading;
                    }
                    if (leading < 32U)
                        size_class = class_base + leading;
                }
            }

        }

        if (region != 0U && metadata != 0U &&
            stack_range(metadata, UINT32_C(0x41C4)) &&
            group < 32U && size_class < 64U) {
            const uint32_t group_head =
                metadata + group * 0x204U + 0x144U;
            const uint32_t sentinel = group_head + size_class * 8U;
            if (stack_range(sentinel, 12U)) {
                const uint32_t node = MEM32(sentinel + 4U);
                if (node != sentinel &&
                    stack_range(node, 12U)) {
                    const uint32_t block_size = MEM32(node);
                    if (block_size >= aligned_size &&
                        stack_range(node, block_size)) {
                        const uint32_t remainder = block_size - aligned_size;
                        uint32_t remainder_class = UINT32_MAX;

                        if (remainder >= 16U) {
                            remainder_class = (remainder >> 4U) - 1U;
                            if (remainder_class > 63U)
                                remainder_class = 63U;
                        }

                        if (remainder_class != size_class) {
                            const uint32_t previous = MEM32(node + 4U);
                            const uint32_t next = MEM32(node + 8U);
                            if (stack_range(previous, 12U) &&
                                stack_range(next, 12U)) {
                                const int was_single = previous == next;
                                MEM32(next + 4U) = previous;
                                MEM32(previous + 8U) = next;

                                if (was_single) {
                                    const uint32_t bit =
                                        UINT32_C(0x80000000) >>
                                        ((size_class < 32U) ?
                                            size_class : size_class - 32U);
                                    const uint32_t bitmap =
                                        metadata + group * 4U +
                                        ((size_class < 32U) ? 0x44U : 0xC4U);
                                    MEM32(bitmap) &= ~bit;

                                    const uint32_t count_address =
                                        metadata + 4U + size_class;
                                    const uint8_t old_count =
                                        MEM8(count_address);
                                    const uint8_t new_count =
                                        (uint8_t)(old_count - 1U);
                                    MEM8(count_address) = new_count;
                                    if (new_count == 0U) {
                                        const uint32_t summary =
                                            region +
                                            ((size_class < 32U) ? 0U : 4U);
                                        MEM32(summary) &= ~bit;
                                    }
                                }

                                if (remainder != 0U &&
                                    remainder_class < 64U) {
                                    const uint32_t new_sentinel =
                                        group_head + remainder_class * 8U;
                                    const uint32_t new_previous =
                                        MEM32(new_sentinel + 4U);
                                    const uint32_t new_next =
                                        MEM32(new_sentinel + 8U);
                                    const int new_list_empty =
                                        new_previous == new_sentinel &&
                                        new_next == new_sentinel;
                                    if (stack_range(new_previous, 12U) &&
                                        stack_range(new_next, 12U)) {
                                        MEM32(node + 4U) = new_previous;
                                        MEM32(node + 8U) = new_sentinel;
                                        MEM32(new_previous + 8U) = node;
                                        MEM32(new_sentinel + 4U) = node;

                                        if (new_list_empty) {
                                            const uint32_t bit =
                                                UINT32_C(0x80000000) >>
                                                ((remainder_class < 32U) ?
                                                    remainder_class :
                                                    remainder_class - 32U);
                                            const uint32_t bitmap =
                                                metadata + group * 4U +
                                                ((remainder_class < 32U) ?
                                                    0x44U : 0xC4U);
                                            MEM32(bitmap) |= bit;

                                            const uint32_t count_address =
                                                metadata + 4U + remainder_class;
                                            const uint8_t old_count =
                                                MEM8(count_address);
                                            MEM8(count_address) =
                                                (uint8_t)(old_count + 1U);
                                            if (old_count == 0U) {
                                                const uint32_t summary =
                                                    region +
                                                    ((remainder_class < 32U) ?
                                                        0U : 4U);
                                                MEM32(summary) |= bit;
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        if (remainder != 0U) {
                            MEM32(node) = remainder;
                            MEM32(node + remainder - 4U) = remainder;
                        }

                        {
                            const uint64_t allocated_header64 =
                                (uint64_t)node + remainder;
                            if (allocated_header64 <= UINT32_MAX &&
                                aligned_size >= 4U &&
                                stack_range((uint32_t)allocated_header64,
                                            aligned_size)) {
                                const uint32_t allocated_header =
                                    (uint32_t)allocated_header64;
                                const uint32_t allocated_tag =
                                    aligned_size + 1U;
                                MEM32(allocated_header) = allocated_tag;
                                MEM32(allocated_header + aligned_size - 4U) =
                                    allocated_tag;

                                const uint32_t old_active_count =
                                    MEM32(group_head);
                                MEM32(group_head) = old_active_count + 1U;
                                if (old_active_count == 0U &&
                                    region == MEM32(UINT32_C(0x00919D70)) &&
                                    group == MEM32(UINT32_C(0x00919D68))) {
                                    MEM32(UINT32_C(0x00919D70)) = 0U;
                                }

                                MEM32(metadata) = group;
                                MEM32(UINT32_C(0x00919D6C)) = region;
                                g_ecx = size_class;
                                g_edx = allocated_header;
                                result = allocated_header + 4U;
                                _flag_a = result;
                                _flag_b = 0U;
                                _cf = 0U;
                                _flag_k = FK_TEST;
                            }
                        }
                    }
                }
            }
        }
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00418938: grow the region descriptor table and allocate a 1 MiB region. */
void sub_00418938(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t count_va = UINT32_C(0x00919D74);
    const uint32_t capacity_va = UINT32_C(0x00919D64);
    const uint32_t table_va = UINT32_C(0x00919D78);
    const uint32_t heap_va = UINT32_C(0x00919D7C);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x00418938));
    mach_enter();

    if (stack_range(entry_esp, 4U) &&
        stack_range(count_va, 4U) &&
        stack_range(capacity_va, 4U) &&
        stack_range(table_va, 4U) &&
        stack_range(heap_va, 4U)) {
        uint32_t count = MEM32(count_va);
        uint32_t capacity = MEM32(capacity_va);
        uint32_t table = MEM32(table_va);
        const uint32_t heap = MEM32(heap_va);

        if (count == capacity) {
            const uint64_t new_capacity = (uint64_t)capacity + 16U;
            const uint64_t new_bytes = new_capacity * 20U;
            if (new_capacity <= UINT32_MAX && new_bytes <= UINT32_MAX) {
                const uint32_t args[4] = {
                    heap, 0U, table, (uint32_t)new_bytes
                };
                const uint32_t target = MEM32(UINT32_C(0x0041D104));
                const uint32_t allocation =
                    target != 0U ? hle_call_guest(target, 4, args) : 0U;
                RECOMP_FLAGS_IN();

                _flag_a = allocation;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_CMP;
                if (allocation != 0U) {
                    capacity = (uint32_t)new_capacity;
                    table = allocation;
                    MEM32(capacity_va) = capacity;
                    MEM32(table_va) = table;
                }
            }
        }

        if (count < capacity || count != capacity) {
            const uint64_t record_va =
                (uint64_t)table + (uint64_t)count * 20U;
            if (table != 0U && record_va <= UINT32_MAX &&
                stack_range((uint32_t)record_va, 20U)) {
                const uint32_t record = (uint32_t)record_va;
                const uint32_t alloc_args[3] = {
                    heap, UINT32_C(0x08), UINT32_C(0x41C4)
                };
                const uint32_t alloc_target =
                    MEM32(UINT32_C(0x0041D108));
                const uint32_t metadata =
                    alloc_target != 0U ?
                        hle_call_guest(alloc_target, 3, alloc_args) : 0U;
                RECOMP_FLAGS_IN();

                MEM32(record + 0x10U) = metadata;
                _flag_a = metadata;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_CMP;

                if (metadata != 0U && stack_range(metadata, 4U)) {
                    const uint32_t reserve_args[4] = {
                        0U, UINT32_C(0x00100000),
                        UINT32_C(0x00002000), 4U
                    };
                    const uint32_t reserve_target =
                        MEM32(UINT32_C(0x0041D084));
                    const uint32_t backing =
                        reserve_target != 0U ?
                            hle_call_guest(reserve_target, 4, reserve_args) : 0U;
                    RECOMP_FLAGS_IN();

                    MEM32(record + 0x0CU) = backing;
                    _flag_a = backing;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_CMP;

                    if (backing != 0U) {
                        MEM32(record + 0x08U) = UINT32_MAX;
                        MEM32(record) = 0U;
                        MEM32(record + 4U) = 0U;
                        MEM32(count_va) = count + 1U;
                        MEM32(metadata) = UINT32_MAX;
                        result = record;
                        _flag_a = UINT32_MAX;
                        _flag_b = 0U;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    } else {
                        const uint32_t free_args[3] = {
                            heap, 0U, metadata
                        };
                        const uint32_t free_target =
                            MEM32(UINT32_C(0x0041D100));
                        if (free_target != 0U)
                            (void)hle_call_guest(free_target, 3, free_args);
                        RECOMP_FLAGS_IN();
                        _flag_a = 0U;
                        _flag_b = 0U;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                    }
                } else {
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                }
            } else {
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        } else {
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_00418933(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00418933));
    mach_enter();
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * sub_004189E9: initialize one 32 KiB segment of the region's small-block
 * allocator. The segment is divided into eight 4 KiB pages; their boundary
 * tags are linked into size-class bucket 63, and the region's class bitmaps
 * and segment counter are updated.
 */
void sub_004189E9(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t descriptor = stack_range(entry_esp, 8U) ?
                                MEM32(entry_esp + 4U) : 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = UINT32_MAX;

    RECOMP_ENTER(UINT32_C(0x004189E9));
    mach_enter();

    if (descriptor != 0U && stack_range(descriptor, 0x14U)) {
        const uint32_t metadata = MEM32(descriptor + 0x10U);
        const uint32_t region_base = MEM32(descriptor + 0x0CU);
        uint32_t size_code = MEM32(descriptor + 0x08U);
        uint32_t bucket = 0U;

        while ((int32_t)size_code >= 0 && bucket < 32U) {
            size_code <<= 1U;
            ++bucket;
        }

        if (bucket < 32U &&
            stack_range(metadata, UINT32_C(0x41C4))) {
            const uint64_t head64 = (uint64_t)metadata +
                                    (uint64_t)bucket * 0x204U + 0x144U;
            const uint64_t segment64 = (uint64_t)region_base +
                                       ((uint64_t)bucket << 15U);
            if (head64 <= UINT32_MAX && segment64 <= UINT32_MAX &&
                stack_range((uint32_t)head64, 0x200U) &&
                stack_range((uint32_t)segment64, 0x8000U)) {
                const uint32_t segment = (uint32_t)segment64;
                const uint32_t head = (uint32_t)head64;

                for (uint32_t i = 0U; i < 64U; ++i) {
                    const uint32_t sentinel = head + i * 8U;
                    MEM32(sentinel + 4U) = sentinel;
                    MEM32(sentinel + 8U) = sentinel;
                }

                const uint32_t alloc_args[4] = {
                    segment, UINT32_C(0x8000),
                    UINT32_C(0x1000), 4U
                };
                const uint32_t alloc_target =
                    MEM32(UINT32_C(0x0041D084));
                const uint32_t allocation =
                    alloc_target != 0U ?
                        hle_call_guest(alloc_target, 4, alloc_args) : 0U;
                RECOMP_FLAGS_IN();

                _flag_a = allocation;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
                if (allocation != 0U) {
                    for (uint32_t page = 0U; page < 8U; ++page) {
                        const uint32_t record = segment +
                                                page * 0x1000U + 0x10U;
                        MEM32(record - 8U) = UINT32_MAX;
                        MEM32(record + 0xFECU) = UINT32_MAX;
                        MEM32(record - 4U) = UINT32_C(0xFF0);
                        MEM32(record) = record + 0xFFCU;
                        MEM32(record + 4U) = record - 0x1004U;
                        MEM32(record + 0xFE8U) = UINT32_C(0xFF0);
                    }

                    {
                        const uint32_t tail = head + 0x1F8U;
                        const uint32_t first_node = segment + 0x0CU;
                        const uint32_t last_node = segment + 0x700CU;
                        MEM32(tail + 4U) = first_node;
                        MEM32(first_node + 8U) = tail;
                        MEM32(tail + 8U) = last_node;
                        MEM32(last_node + 4U) = tail;
                    }

                    MEM32(metadata + bucket * 4U + 0x44U) = 0U;
                    MEM32(metadata + bucket * 4U + 0xC4U) = 1U;

                    {
                        const uint8_t old_segment_count =
                            MEM8(metadata + 0x43U);
                        MEM8(metadata + 0x43U) =
                            (uint8_t)(old_segment_count + 1U);
                        if (old_segment_count == 0U)
                            MEM32(descriptor + 4U) |= 1U;
                    }

                    {
                        const uint32_t class_mask =
                            UINT32_C(0x80000000) >> bucket;
                        const uint32_t old_flags = MEM32(descriptor + 8U);
                        const uint32_t new_flags = old_flags & ~class_mask;
                        MEM32(descriptor + 8U) = new_flags;
                        _flag_a = old_flags;
                        _flag_b = ~class_mask;
                        _cf = 0U;
                        _flag_k = FK_TEST;
                        g_edx = ~class_mask;
                    }
                    result = bucket;
                    g_ecx = bucket;
                }
            } else {
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        } else {
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    if (result == UINT32_MAX) {
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static int spinwin_allocator_remove_free_node(uint32_t descriptor,
                                               uint32_t metadata,
                                               uint32_t group,
                                               uint32_t block,
                                               uint32_t block_size)
{
    if (block_size < 16U) return 0;
    uint32_t cls = (block_size >> 4U) - 1U;
    if (cls > 63U) cls = 63U;
    const uint32_t base = metadata + group * 0x204U + 0x144U;
    const uint32_t previous = MEM32(block + 4U);
    const uint32_t next = MEM32(block + 8U);
    if (!stack_range(base, 0x204U) ||
        !stack_range(previous, 12U) ||
        !stack_range(next, 12U)) return 0;
    if (previous == next) {
        const uint32_t bit = UINT32_C(0x80000000) >> (cls & 31U);
        MEM32(metadata + group * 4U + (cls < 32U ? 0x44U : 0xC4U)) &= ~bit;
        const uint32_t count_addr = metadata + 4U + cls;
        const uint8_t count = (uint8_t)(MEM8(count_addr) - 1U);
        MEM8(count_addr) = count;
        if (count == 0U)
            MEM32(descriptor + (cls < 32U ? 0U : 4U)) &= ~bit;
    }
    MEM32(next + 4U) = previous;
    MEM32(previous + 8U) = next;
    return 1;
}

static int spinwin_allocator_insert_free_node(uint32_t descriptor,
                                               uint32_t metadata,
                                               uint32_t group,
                                               uint32_t block,
                                               uint32_t size)
{
    if (size < 16U || !stack_range(block, size)) return 0;
    uint32_t cls = (size >> 4U) - 1U;
    if (cls > 63U) cls = 63U;
    const uint32_t base = metadata + group * 0x204U + 0x144U;
    const uint32_t sentinel = base + cls * 8U;
    if (!stack_range(base, 0x204U) || !stack_range(sentinel, 12U))
        return 0;
    const uint32_t first = MEM32(sentinel + 4U);
    if (!stack_range(first, 12U)) return 0;
    MEM32(block + 4U) = first;
    MEM32(block + 8U) = sentinel;
    MEM32(sentinel + 4U) = block;
    MEM32(first + 8U) = block;
    if (first == sentinel) {
        const uint32_t count_addr = metadata + 4U + cls;
        const uint8_t old_count = MEM8(count_addr);
        MEM8(count_addr) = (uint8_t)(old_count + 1U);
        if (old_count == 0U)
            MEM32(descriptor + (cls < 32U ? 0U : 4U)) |=
                UINT32_C(0x80000000) >> (cls & 31U);
    }
    MEM32(metadata + group * 4U + (cls < 32U ? 0x44U : 0xC4U)) |=
        UINT32_C(0x80000000) >> (cls & 31U);
    MEM32(block) = size;
    MEM32(block + size - 4U) = size;
    return 1;
}

/*
 * sub_00418304: release a small allocation, coalescing its free neighbours.
 * A segment is returned when its live-allocation count reaches zero; the
 * backing 1 MiB region and descriptor are released when all 32 segments are
 * unused. The boundary tags and size-class lists are the executable's native
 * layout, shared with the allocator and resize HLEs above.
 */
void sub_00418304(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00418304));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t descriptor = MEM32(entry_esp + 4U);
        const uint32_t payload = MEM32(entry_esp + 8U);

        if (stack_range(descriptor, 20U) && payload >= 4U &&
            stack_range(payload - 4U, 4U)) {
            const uint32_t region_base = MEM32(descriptor + 0x0CU);
            const uint32_t metadata = MEM32(descriptor + 0x10U);
            const uint32_t block_header = payload - 4U;
            const uint32_t allocated_tag = MEM32(block_header);
            const uint32_t block_size = allocated_tag - 1U;
            const uint64_t offset = (uint64_t)payload - (uint64_t)region_base;
            const uint64_t segment_base64 =
                (uint64_t)region_base + ((offset >> 15U) << 15U);
            const uint32_t group = (uint32_t)(offset >> 15U);

            if ((allocated_tag & 1U) != 0U && block_size >= 16U &&
                block_size <= 0x8000U && payload >= region_base &&
                offset < 0x00100000U && group < 32U &&
                segment_base64 <= UINT32_MAX &&
                stack_range(metadata, UINT32_C(0x41C4))) {
                const uint32_t segment_base = (uint32_t)segment_base64;
                const uint64_t segment_end64 =
                    segment_base64 + UINT32_C(0x8000);
                const uint64_t block_end64 =
                    (uint64_t)block_header + block_size;
                const uint32_t group_head =
                    metadata + group * 0x204U + 0x144U;
                int valid = segment_end64 <= UINT32_MAX &&
                            block_header >= segment_base &&
                            block_end64 <= segment_end64 &&
                            stack_range(block_header, block_size) &&
                            stack_range(group_head, 12U);

                if (valid) {
                    uint32_t free_header = block_header;
                    uint32_t merged_size = block_size;
                    uint32_t previous_footer = 0U;
                    uint32_t next_tag = 0U;
                    uint32_t previous_header = 0U;
                    uint32_t next_header = (uint32_t)block_end64;
                    uint32_t previous_size = 0U;
                    uint32_t next_size = 0U;
                    int merge_previous = 0;
                    int merge_next = 0;

                    if (block_header >= segment_base + 4U) {
                        previous_footer = MEM32(block_header - 4U);
                        if ((previous_footer & 1U) == 0U &&
                            previous_footer >= 16U &&
                            previous_footer <= block_header - segment_base) {
                            previous_size = previous_footer;
                            previous_header = block_header - previous_size;
                            merge_previous =
                                stack_range(previous_header, previous_size) &&
                                stack_range(previous_header + 4U, 8U) &&
                                stack_range(MEM32(previous_header + 4U), 12U) &&
                                stack_range(MEM32(previous_header + 8U), 12U);
                        }
                    }

                    if (block_end64 + 12U <= segment_end64) {
                        next_tag = MEM32(next_header);
                        if ((next_tag & 1U) == 0U && next_tag >= 16U &&
                            (uint64_t)next_header + next_tag <= segment_end64) {
                            next_size = next_tag;
                            merge_next =
                                stack_range(next_header, next_size) &&
                                stack_range(next_header + 4U, 8U) &&
                                stack_range(MEM32(next_header + 4U), 12U) &&
                                stack_range(MEM32(next_header + 8U), 12U);
                        }
                    }

                    if ((previous_footer != 0U &&
                         (previous_footer & 1U) == 0U && previous_footer >= 16U &&
                         !merge_previous) ||
                        ((next_tag & 1U) == 0U && next_tag >= 16U &&
                         !merge_next)) {
                        valid = 0;
                    }

                    if (valid) {
                        if (merge_previous) {
                            if (spinwin_allocator_remove_free_node(
                                    descriptor, metadata, group,
                                    previous_header, previous_size)) {
                                free_header = previous_header;
                                merged_size += previous_size;
                            } else {
                                valid = 0;
                            }
                        }

                        if (valid && merge_next) {
                            if (spinwin_allocator_remove_free_node(
                                    descriptor, metadata, group,
                                    next_header, next_size)) {
                                merged_size += next_size;
                            } else {
                                valid = 0;
                            }
                        }
                    }

                    if (valid && merged_size <= 0x8000U &&
                        stack_range(free_header, merged_size)) {
                        const uint32_t active_before = MEM32(group_head);
                        if (active_before != 0U) {
                            const uint32_t active_after = active_before - 1U;
                            MEM32(group_head) = active_after;

                            if (active_after != 0U) {
                                (void)spinwin_allocator_insert_free_node(
                                    descriptor, metadata, group,
                                    free_header, merged_size);
                            } else {
                                const uint32_t group_bit =
                                    UINT32_C(0x80000000) >> group;
                                const uint32_t virtual_free_target =
                                    stack_range(UINT32_C(0x0041D088), 4U)
                                        ? MEM32(UINT32_C(0x0041D088)) : 0U;
                                const uint32_t release_segment_args[3] = {
                                    segment_base, UINT32_C(0x8000),
                                    UINT32_C(0x4000)
                                };

                                if (virtual_free_target != 0U) {
                                    (void)hle_call_guest(
                                        virtual_free_target, 3,
                                        release_segment_args);
                                    RECOMP_FLAGS_IN();
                                }

                                MEM32(descriptor + 8U) |= group_bit;
                                MEM32(metadata + group * 4U + 0x44U) = 0U;
                                MEM32(metadata + group * 4U + 0xC4U) = 0U;

                                const uint8_t live_segments =
                                    MEM8(metadata + 0x43U);
                                const uint8_t remaining_segments =
                                    live_segments != 0U
                                        ? (uint8_t)(live_segments - 1U) : 0U;
                                MEM8(metadata + 0x43U) = remaining_segments;
                                if (remaining_segments == 0U)
                                    MEM32(descriptor + 4U) &= ~UINT32_C(1);

                                if (MEM32(descriptor + 8U) == UINT32_MAX) {
                                    const uint32_t region_release_args[3] = {
                                        region_base, 0U, UINT32_C(0x8000)
                                    };
                                    if (virtual_free_target != 0U) {
                                        (void)hle_call_guest(
                                            virtual_free_target, 3,
                                            region_release_args);
                                        RECOMP_FLAGS_IN();
                                    }

                                    const uint32_t heap =
                                        MEM32(UINT32_C(0x00919D7C));
                                    const uint32_t free_target =
                                        stack_range(UINT32_C(0x0041D100), 4U)
                                            ? MEM32(UINT32_C(0x0041D100)) : 0U;
                                    const uint32_t release_metadata_args[3] = {
                                        heap, 0U, metadata
                                    };
                                    if (free_target != 0U) {
                                        (void)hle_call_guest(
                                            free_target, 3,
                                            release_metadata_args);
                                        RECOMP_FLAGS_IN();
                                    }

                                    const uint32_t count_va =
                                        UINT32_C(0x00919D74);
                                    const uint32_t table_va =
                                        UINT32_C(0x00919D78);
                                    const uint32_t table = MEM32(table_va);
                                    const uint32_t count = MEM32(count_va);
                                    const uint32_t previous_active =
                                        MEM32(UINT32_C(0x00919D70));
                                    const uint64_t table_bytes =
                                        (uint64_t)count * 20U;
                                    const uint64_t table_end =
                                        (uint64_t)table + table_bytes;
                                    const uint64_t descriptor_offset =
                                        (uint64_t)descriptor - table;

                                    if (count != 0U && table != 0U &&
                                        table_end <= UINT32_MAX &&
                                        descriptor >= table &&
                                        descriptor_offset % 20U == 0U &&
                                        descriptor_offset / 20U < count &&
                                        stack_range(table, (uint32_t)table_bytes)) {
                                        const uint32_t index =
                                            (uint32_t)(descriptor_offset / 20U);
                                        const uint32_t move_bytes =
                                            (count - index - 1U) * 20U;
                                        if (move_bytes != 0U &&
                                            stack_range(descriptor + 20U,
                                                        move_bytes)) {
                                            memmove(hle_ptr(descriptor),
                                                    hle_ptr(descriptor + 20U),
                                                    (size_t)move_bytes);
                                        }
                                        MEM32(count_va) = count - 1U;

                                        uint32_t new_active = descriptor;
                                        if (descriptor > previous_active &&
                                            descriptor >= 20U)
                                            new_active = descriptor - 20U;
                                        MEM32(UINT32_C(0x00919D6C)) = table;
                                        MEM32(UINT32_C(0x00919D70)) =
                                            new_active;
                                    } else {
                                        MEM32(UINT32_C(0x00919D70)) =
                                            descriptor;
                                    }
                                } else {
                                    MEM32(UINT32_C(0x00919D70)) =
                                        descriptor;
                                }
                                MEM32(UINT32_C(0x00919D68)) = group;
                            }
                        }
                    }
                }
            }
        }
    }

    g_eax = 0U;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_00418AE4: resize an allocated block using its following boundary tag. */
void sub_00418AE4(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx, saved_esi = g_esi;
    const uint32_t saved_edi = g_edi, saved_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;

    RECOMP_ENTER(UINT32_C(0x00418AE4));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        const uint32_t descriptor = MEM32(entry_esp + 4U);
        const uint32_t payload = MEM32(entry_esp + 8U);
        const uint32_t requested = MEM32(entry_esp + 12U);
        if (stack_range(descriptor, 20U) && payload >= 4U &&
            stack_range(payload - 4U, 4U)) {
            const uint32_t base = MEM32(descriptor + 0x0CU);
            const uint32_t metadata = MEM32(descriptor + 0x10U);
            const uint32_t tag = MEM32(payload - 4U);
            const uint32_t old_size = tag - 1U;
            const uint64_t offset = (uint64_t)payload - (uint64_t)base;
            const uint64_t aligned64 =
                ((uint64_t)requested + 0x17U) & ~UINT64_C(0x0F);
            if ((tag & 1U) != 0U && old_size >= 16U &&
                payload >= base && offset < 0x100000U &&
                aligned64 >= 16U && aligned64 <= UINT32_MAX) {
                const uint32_t group = (uint32_t)(offset >> 15U);
                const uint32_t aligned = (uint32_t)aligned64;
                const uint64_t following64 =
                    (uint64_t)payload + old_size - 4U;
                if (group < 32U && stack_range(metadata, 0x41C4U) &&
                    following64 <= UINT32_MAX &&
                    stack_range((uint32_t)following64, 12U)) {
                    const uint32_t following = (uint32_t)following64;
                    const uint32_t following_tag = MEM32(following);
                    uint32_t remainder = 0U;
                    int valid = 1;

                    if (aligned > old_size) {
                        if ((following_tag & 1U) != 0U ||
                            (uint64_t)old_size + following_tag > UINT32_MAX ||
                            (uint64_t)old_size + following_tag < aligned) {
                            valid = 0;
                        } else {
                            remainder = old_size + following_tag - aligned;
                            if (!spinwin_allocator_remove_free_node(
                                    descriptor, metadata, group,
                                    following, following_tag))
                                valid = 0;
                        }
                    } else if (aligned < old_size) {
                        remainder = old_size - aligned;
                        if ((following_tag & 1U) == 0U && following_tag >= 16U) {
                            const uint64_t merged =
                                (uint64_t)remainder + following_tag;
                            if (merged > UINT32_MAX ||
                                !spinwin_allocator_remove_free_node(
                                    descriptor, metadata, group,
                                    following, following_tag))
                                valid = 0;
                            else
                                remainder = (uint32_t)merged;
                        }
                    }

                    if (valid && remainder != 0U) {
                        const uint64_t free64 =
                            (uint64_t)payload + aligned - 4U;
                        if (free64 > UINT32_MAX ||
                            !spinwin_allocator_insert_free_node(
                                descriptor, metadata, group,
                                (uint32_t)free64, remainder))
                            valid = 0;
                    }

                    if (valid) {
                        const uint64_t footer64 =
                            (uint64_t)payload + aligned - 8U;
                        if (footer64 <= UINT32_MAX &&
                            stack_range((uint32_t)footer64, 4U)) {
                            const uint32_t new_tag = aligned + 1U;
                            MEM32(payload - 4U) = new_tag;
                            MEM32((uint32_t)footer64) = new_tag;
                            result = 1U;
                            _flag_a = aligned;
                            _flag_b = old_size;
                            _cf = (uint32_t)(aligned < old_size);
                            _flag_k = FK_CMP;
                            g_ecx = aligned;
                            g_edx = group;
                        }
                    }
                }
            }
        }
    }

    if (result == 0U) {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    g_ebx = saved_ebx; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_00418ADF(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    RECOMP_ENTER(UINT32_C(0x00418ADF));
    mach_enter();
    spinwin_crt_restore_saved_frame(entry_esp, frame_ebp);
    mach_leave();
    RECOMP_FLAGS_OUT();
}



/* sub_0041AF94: invoke the CRT cleanup coordinator once with status -3. */
void sub_0041AF94(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = g_eax;

    RECOMP_ENTER(UINT32_C(0x0041AF94));
    mach_enter();

    if (stack_range(UINT32_C(0x00919D84), 4U)) {
        const uint32_t initialized = MEM32(UINT32_C(0x00919D84));

        /* CMP [0x919D84], 0 is the final flag-setting instruction unless
         * the nested cleanup coordinator replaces those flags. */
        _flag_a = initialized;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;

        if (initialized == 0U) {
            const uint32_t status = UINT32_C(0xFFFFFFFD);
            result = hle_call_guest(UINT32_C(0x0041ABD0), 1, &status);
            RECOMP_FLAGS_IN();
            g_ecx = status; /* POP ECX after the coordinator returns. */
            MEM32(UINT32_C(0x00919D84)) = 1U;
        }
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* sub_0041B237: exception filter success leaf (PUSH 1; POP EAX; RET). */
void sub_0041B237(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B237));
    mach_enter();
    g_eax = 1U;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/*
 * Shared SEH epilogue for the locale character-type conversion block.
 * B273 enters at XOR EAX,EAX; B242 and B23B reach the same tail after
 * their conversion/empty-buffer decisions.
 */
static int spinwin_locale_character_type_restore_frame(uint32_t frame_ebp,
                                                         uint32_t result,
                                                         uint32_t flag_a,
                                                         uint32_t flag_b,
                                                         uint32_t flag_cf,
                                                         uint32_t flag_k)
{
    if (frame_ebp < 0x34U ||
        !stack_range(frame_ebp - 0x34U, 0x3CU) ||
        !stack_range(g_fs_base, 4U)) {
        return 0;
    }

    const uint32_t previous_fs = MEM32(frame_ebp - 0x10U);
    const uint32_t restored_edi = MEM32(frame_ebp - 0x34U);
    const uint32_t restored_esi = MEM32(frame_ebp - 0x30U);
    const uint32_t restored_ebx = MEM32(frame_ebp - 0x2CU);
    const uint32_t caller_ebp = MEM32(frame_ebp);

    /* B275: LEA ESP,[EBP-34h], unlink FS:[0], and restore the frame. */
    g_eax = result;
    g_esp = frame_ebp - 0x34U;
    g_ecx = previous_fs;
    MEM32(g_fs_base) = previous_fs;
    g_edi = restored_edi;
    g_esi = restored_esi;
    g_ebx = restored_ebx;
    g_ebp = caller_ebp;
    g_esp = frame_ebp + 8U;
    g_flag_a = flag_a;
    g_flag_b = flag_b;
    g_flag_cf = flag_cf;
    g_flag_k = flag_k;
    return 1;
}

static void spinwin_locale_character_type_epilogue(uint32_t frame_ebp,
                                                    uint32_t result,
                                                    uint32_t flag_a,
                                                    uint32_t flag_b,
                                                    uint32_t flag_cf,
                                                    uint32_t flag_k)
{
    if (!spinwin_locale_character_type_restore_frame(
            frame_ebp, result, flag_a, flag_b, flag_cf, flag_k)) {
        /* Keep the existing safe failure result for invalid parent frames. */
        g_eax = 0U;
        g_flag_a = 0U;
        g_flag_b = 0U;
        g_flag_cf = 0U;
        g_flag_k = FK_TEST;
    }
}

/*
 * Shared continuation for the locale character-type helper (0x0041B242).
 * This block consumes the active B13E frame: ESI is the converted UTF-16
 * source, EBX is the expected zero value, and the local at EBP-20 is the
 * allocated character capacity.
 */
static void spinwin_locale_character_type_finish(void)
{
    const uint32_t frame_ebp = g_ebp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    if (frame_ebp >= 0x34U &&
        stack_range(frame_ebp - 0x34U, 0x3CU) &&
        stack_range(frame_ebp + 8U, 0x14U) &&
        stack_range(g_fs_base, 4U)) {
        const uint32_t type = MEM32(frame_ebp + 8U);
        const uint32_t source = MEM32(frame_ebp + 0x0CU);
        const uint32_t source_count = MEM32(frame_ebp + 0x10U);
        const uint32_t output = MEM32(frame_ebp + 0x14U);
        const uint32_t codepage = MEM32(frame_ebp + 0x18U);
        const uint32_t wide_capacity = MEM32(frame_ebp - 0x20U);

        /* OR [EBP-4],-1; CMP ESI,EBX. */
        MEM32(frame_ebp - 4U) = UINT32_MAX;
        _flag_a = g_esi;
        _flag_b = g_ebx;
        _cf = (uint32_t)(g_esi < g_ebx);
        _flag_k = FK_CMP;

        if (g_esi == g_ebx) {
            /* B273: XOR EAX,EAX. */
            result = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            const uint32_t convert_args[6] = {
                codepage, 1U, source, source_count, g_esi, wide_capacity
            };
            result = spinwin_call_import_slot(
                SPINWIN_MULTI_BYTE_TO_WIDE_IAT, 6, convert_args);
            RECOMP_FLAGS_IN();

            /* CMP EAX,EBX; a failed conversion joins B273. */
            _flag_a = result;
            _flag_b = g_ebx;
            _cf = (uint32_t)(result < g_ebx);
            _flag_k = FK_CMP;
            if (result == g_ebx) {
                result = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            } else {
                const uint32_t classify_args[4] = {
                    type, g_esi, result, output
                };
                result = spinwin_call_import_slot(
                    SPINWIN_GET_STRING_TYPE_W_IAT, 4, classify_args);
                RECOMP_FLAGS_IN();
            }
        }

        spinwin_locale_character_type_epilogue(
            frame_ebp, result, _flag_a, _flag_b, _cf, _flag_k);
    } else {
        g_eax = 0U;
        g_flag_a = 0U;
        g_flag_b = 0U;
        g_flag_cf = 0U;
        g_flag_k = FK_TEST;
    }
}

/*
 * sub_0041B23B: restore the probed temporary ESP and enter B242.
 * MOV ESP,[EBP-18h]; XOR EBX,EBX; XOR ESI,ESI.
 */
void sub_0041B23B(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B23B));
    mach_enter();

    if (frame_ebp >= 0x34U &&
        stack_range(frame_ebp - 0x34U, 0x3CU)) {
        g_esp = MEM32(frame_ebp - 0x18U);
        g_ebx = 0U;
        g_esi = 0U;
        spinwin_locale_character_type_finish();
    } else {
        g_eax = 0U;
        g_esp = entry_esp + 4U;
        g_flag_a = 0U;
        g_flag_b = 0U;
        g_flag_cf = 0U;
        g_flag_k = FK_TEST;
    }

    _flag_a = g_flag_a;
    _flag_b = g_flag_b;
    _cf = g_flag_cf;
    _flag_k = g_flag_k;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B242: finish UTF-16 conversion and classify the wide string. */
void sub_0041B242(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B242));
    mach_enter();

    spinwin_locale_character_type_finish();

    _flag_a = g_flag_a;
    _flag_b = g_flag_b;
    _cf = g_flag_cf;
    _flag_k = g_flag_k;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B273: zero-result branch into the shared locale SEH epilogue. */
void sub_0041B273(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B273));
    mach_enter();

    /* XOR EAX,EAX sets the zero-result TEST flags before B275 restores the frame. */
    spinwin_locale_character_type_epilogue(
        g_ebp, 0U, 0U, 0U, 0U, FK_TEST);

    _flag_a = g_flag_a;
    _flag_b = g_flag_b;
    _cf = g_flag_cf;
    _flag_k = g_flag_k;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B275: standalone entry to the shared SEH frame epilogue. */
void sub_0041B275(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B275));
    mach_enter();

    /* LEA/MOV/POP/LEAVE/RET do not alter EAX or the incoming flags. */
    _flag_a = g_flag_a;
    _flag_b = g_flag_b;
    _cf = g_flag_cf;
    _flag_k = g_flag_k;
    (void)spinwin_locale_character_type_restore_frame(
        g_ebp, g_eax, _flag_a, _flag_b, _cf, _flag_k);

    _flag_a = g_flag_a;
    _flag_b = g_flag_b;
    _cf = g_flag_cf;
    _flag_k = g_flag_k;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* Restore the 0x38-byte frame used by the B39B/B417 exception path. */
static int spinwin_exception_filter_restore_frame(uint32_t frame_ebp,
                                                   uint32_t result)
{
    if (frame_ebp < 0x38U ||
        !stack_range(frame_ebp - 0x38U, 0x40U) ||
        !stack_range(g_fs_base, 4U)) {
        return 0;
    }

    const uint32_t previous_fs = MEM32(frame_ebp - 0x10U);
    const uint32_t restored_edi = MEM32(frame_ebp - 0x38U);
    const uint32_t restored_esi = MEM32(frame_ebp - 0x34U);
    const uint32_t restored_ebx = MEM32(frame_ebp - 0x30U);
    const uint32_t caller_ebp = MEM32(frame_ebp);

    g_eax = result;
    g_esp = frame_ebp - 0x38U;
    g_ecx = previous_fs;
    MEM32(g_fs_base) = previous_fs;
    g_edi = restored_edi;
    g_esi = restored_esi;
    g_ebx = restored_ebx;
    g_ebp = caller_ebp;
    g_esp = frame_ebp + 8U;
    return 1;
}

/* sub_0041B39B: initialized exception-filter cleanup entry. */
void sub_0041B39B(void)
{
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B39B));
    mach_enter();

    if (frame_ebp >= 0x38U &&
        stack_range(frame_ebp - 0x38U, 0x40U) &&
        stack_range(g_fs_base, 4U)) {
        /* MOV ESP,[EBP-18h]; XOR EDI,EDI; MOV [EBP-24h],EDI. */
        g_esp = MEM32(frame_ebp - 0x18U);
        g_edi = 0U;
        MEM32(frame_ebp - 0x24U) = g_edi;

        /* OR [EBP-4],-1; MOV EBX,[EBP-1Ch]. */
        MEM32(frame_ebp - 4U) |= UINT32_MAX;
        g_ebx = MEM32(frame_ebp - 0x1CU);

        /* CMP [EBP-24h],EDI is equal; B415 then XORs EAX to zero. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        (void)spinwin_exception_filter_restore_frame(frame_ebp, g_eax);
    } else {
        /* Invalid guest frames are rejected without dereferencing them. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041B3AA: shared exception-filter conversion continuation.
 *
 * The frame is inherited from the enclosing CRT handler. It first converts
 * the caller's multibyte input to UTF-16, asks LCMapStringW for the mapped
 * length, then either writes directly to the caller's wide output or maps
 * through a temporary wide buffer and converts back to multibyte.
 */
void sub_0041B3AA(void)
{
    const uint32_t frame_ebp = g_ebp;
    uint32_t result = 0U, wide_result = 0U, mapped_result = 0U;
    uint32_t wide_source = 0U, output_capacity = 0U;
    uint32_t temp_top = 0U, temp_buffer = 0U, allocation = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int success = 0;

    RECOMP_ENTER(UINT32_C(0x0041B3AA));
    mach_enter();

    /* Validate the inherited SEH frame and all seven DWORD arguments. */
    if (frame_ebp >= 0x38U &&
        stack_range(frame_ebp - 0x38U, 0x60U) &&
        stack_range(g_fs_base, 4U)) {
        wide_source = MEM32(frame_ebp - 0x24U);

        /* CMP [EBP-24h],EDI; a NULL wide buffer takes the common failure tail. */
        _flag_a = wide_source;
        _flag_b = g_edi;
        _cf = (uint32_t)(wide_source < g_edi);
        _flag_k = FK_CMP;

        if (wide_source != g_edi) {
            const uint32_t convert_args[6] = {
                MEM32(frame_ebp + 0x20U), 1U,
                MEM32(frame_ebp + 0x10U), MEM32(frame_ebp + 0x14U),
                wide_source, g_ebx
            };
            wide_result = spinwin_call_import_slot(
                SPINWIN_MULTI_BYTE_TO_WIDE_IAT, 6, convert_args);
            RECOMP_FLAGS_IN();

            _flag_a = wide_result;
            _flag_b = wide_result;
            _cf = 0U;
            _flag_k = FK_TEST;

            if (wide_result != 0U) {
                const uint32_t query_args[6] = {
                    MEM32(frame_ebp + 8U), MEM32(frame_ebp + 0x0CU),
                    wide_source, g_ebx, g_edi, g_edi
                };
                const uint32_t required = spinwin_call_import_slot(
                    SPINWIN_LC_MAP_STRING_W_IAT, 6, query_args);
                RECOMP_FLAGS_IN();

                g_esi = required;
                MEM32(frame_ebp - 0x28U) = required;

                _flag_a = required;
                _flag_b = g_edi;
                _cf = (uint32_t)(required < g_edi);
                _flag_k = FK_CMP;

                if (required != g_edi) {
                    const uint32_t options =
                        (uint32_t)MEM8(frame_ebp + 0x0DU) << 24U;
                    _flag_a = options;
                    _flag_b = UINT32_C(4) << 24U;
                    _cf = 0U;
                    _flag_k = FK_NARROW(FK_TEST, 24);

                    if ((MEM8(frame_ebp + 0x0DU) & 4U) != 0U) {
                        output_capacity = MEM32(frame_ebp + 0x1CU);
                        _flag_a = output_capacity;
                        _flag_b = g_edi;
                        _cf = (uint32_t)(output_capacity < g_edi);
                        _flag_k = FK_CMP;

                        if (output_capacity == g_edi) {
                            /* A zero-capacity query returns the required count. */
                            result = required;
                            success = 1;
                        } else {
                            _flag_a = required;
                            _flag_b = output_capacity;
                            _cf = (uint32_t)(required < output_capacity);
                            _flag_k = FK_CMP;

                            if ((int32_t)required <= (int32_t)output_capacity) {
                                const uint32_t map_args[6] = {
                                    MEM32(frame_ebp + 8U),
                                    MEM32(frame_ebp + 0x0CU),
                                    wide_source, g_ebx,
                                    MEM32(frame_ebp + 0x18U),
                                    output_capacity
                                };
                                mapped_result = spinwin_call_import_slot(
                                    SPINWIN_LC_MAP_STRING_W_IAT, 6, map_args);
                                RECOMP_FLAGS_IN();

                                _flag_a = mapped_result;
                                _flag_b = mapped_result;
                                _cf = 0U;
                                _flag_k = FK_TEST;

                                if (mapped_result != 0U) {
                                    result = required;
                                    success = 1;
                                }
                            }
                        }
                    } else {
                        /*
                         * B429: allocate an aligned UTF-16 destination, map
                         * into it, then call WideCharToMultiByte. The source
                         * count is the inherited [EBP-1Ch] local.
                         */
                        MEM32(frame_ebp - 4U) = 1U;
                        allocation = (required * 2U + 3U) & ~UINT32_C(3);
                        temp_top = g_esp;
                        temp_buffer = spinwin_locale_stack_alloc(
                            &temp_top, allocation);

                        if (temp_buffer != 0U) {
                            MEM32(frame_ebp - 0x18U) = temp_top;
                            g_ebx = temp_buffer;
                            MEM32(frame_ebp - 0x20U) = g_ebx;
                            MEM32(frame_ebp - 4U) |= UINT32_MAX;

                            _flag_a = g_ebx;
                            _flag_b = g_edi;
                            _cf = (uint32_t)(g_ebx < g_edi);
                            _flag_k = FK_CMP;

                            if (g_ebx != g_edi) {
                                const uint32_t map_args[6] = {
                                    MEM32(frame_ebp + 8U),
                                    MEM32(frame_ebp + 0x0CU),
                                    wide_source,
                                    MEM32(frame_ebp - 0x1CU),
                                    g_ebx, required
                                };
                                mapped_result = spinwin_call_import_slot(
                                    SPINWIN_LC_MAP_STRING_W_IAT, 6, map_args);
                                RECOMP_FLAGS_IN();

                                _flag_a = mapped_result;
                                _flag_b = mapped_result;
                                _cf = 0U;
                                _flag_k = FK_TEST;

                                if (mapped_result != 0U) {
                                    output_capacity =
                                        MEM32(frame_ebp + 0x1CU);
                                    const uint32_t output_pointer =
                                        output_capacity == g_edi
                                            ? 0U
                                            : MEM32(frame_ebp + 0x18U);
                                    const uint32_t output_count =
                                        output_capacity == g_edi
                                            ? 0U
                                            : output_capacity;
                                    const uint32_t to_multibyte_args[8] = {
                                        MEM32(frame_ebp + 0x20U),
                                        UINT32_C(0x220), g_ebx, required,
                                        output_pointer, output_count,
                                        g_edi, g_edi
                                    };
                                    result = spinwin_call_import_slot(
                                        SPINWIN_WIDE_TO_MULTI_BYTE_IAT,
                                        8, to_multibyte_args);
                                    RECOMP_FLAGS_IN();
                                    g_esi = result;

                                    _flag_a = result;
                                    _flag_b = g_edi;
                                    _cf = (uint32_t)(result < g_edi);
                                    _flag_k = FK_CMP;
                                    if (result != g_edi)
                                        success = 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (!success) {
        /* Every native failure edge converges on XOR EAX,EAX at B415. */
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    if (frame_ebp >= 0x38U &&
        stack_range(frame_ebp - 0x38U, 0x60U) &&
        stack_range(g_fs_base, 4U)) {
        (void)spinwin_exception_filter_restore_frame(frame_ebp, result);
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/* sub_0041B415: zero-result SEH failure return. */
void sub_0041B415(void)
{
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B415));
    mach_enter();

    /* XOR EAX,EAX supplies the failure result and the lazy zero flags. */
    g_eax = 0U;
    _flag_a = 0U;
    _flag_b = 0U;
    _cf = 0U;
    _flag_k = FK_TEST;

    /*
     * B417 is the shared SEH epilogue: unlink FS:[0], restore EDI/ESI/EBX,
     * LEAVE and RET. Reuse the same frame validator used by B39B/B3AA.
     */
    if (frame_ebp >= 0x38U &&
        stack_range(frame_ebp - 0x38U, 0x40U) &&
        stack_range(g_fs_base, 4U)) {
        (void)spinwin_exception_filter_restore_frame(frame_ebp, 0U);
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/* sub_0041B417: shared SEH frame epilogue; preserves EAX and flags. */
void sub_0041B417(void)
{
    const uint32_t frame_ebp = g_ebp;
    const uint32_t result = g_eax;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B417));
    mach_enter();

    /*
     * LEA/MOV/POP/LEAVE/RET do not modify arithmetic flags. The shared
     * validator ensures the complete saved-register/return frame and FS head
     * are readable before unlinking the active exception registration.
     */
    if (frame_ebp >= 0x38U &&
        stack_range(frame_ebp - 0x38U, 0x40U) &&
        stack_range(g_fs_base, 4U)) {
        (void)spinwin_exception_filter_restore_frame(frame_ebp, result);
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}


/* Validate the full inherited locale/SEH frame used by B429..B4A4. */
static int spinwin_exception_filter_locale_frame_valid(uint32_t frame_ebp)
{
    return frame_ebp >= 0x38U &&
           stack_range(frame_ebp - 0x38U, 0x60U) &&
           stack_range(g_fs_base, 4U);
}

/* Invoke the final WideCharToMultiByte stage shared by B429/B45D/B48A. */
static uint32_t spinwin_exception_filter_wide_to_mb(
    uint32_t frame_ebp, uint32_t wide_source, uint32_t wide_count,
    uint32_t output, uint32_t output_capacity,
    uint32_t default_char, uint32_t used_default_char)
{
    const uint32_t arguments[8] = {
        MEM32(frame_ebp + 0x20U), UINT32_C(0x220),
        wide_source, wide_count, output, output_capacity,
        default_char, used_default_char
    };
    return spinwin_call_import_slot(
        SPINWIN_WIDE_TO_MULTI_BYTE_IAT, 8, arguments);
}

/* sub_0041B429: temporary-wide-buffer exception cleanup continuation. */
void sub_0041B429(void)
{
    const uint32_t frame_ebp = g_ebp;
    const uint32_t wide_count = g_esi;
    const uint32_t zero = g_edi;
    uint32_t allocation = 0U, temp_top = 0U, temp_buffer = 0U;
    uint32_t mapped = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int success = 0;

    RECOMP_ENTER(UINT32_C(0x0041B429));
    mach_enter();

    if (spinwin_exception_filter_locale_frame_valid(frame_ebp)) {
        MEM32(frame_ebp - 4U) = 1U;
        allocation = (wide_count * 2U + 3U) & ~UINT32_C(3);
        temp_top = g_esp;
        if (allocation == 0U)
            temp_buffer = temp_top;
        else
            temp_buffer = spinwin_locale_stack_alloc(&temp_top, allocation);

        if (temp_buffer != 0U) {
            MEM32(frame_ebp - 0x18U) = temp_top;
            g_ebx = temp_buffer;
            MEM32(frame_ebp - 0x20U) = temp_buffer;
            MEM32(frame_ebp - 4U) |= UINT32_MAX;

            _flag_a = temp_buffer;
            _flag_b = zero;
            _cf = (uint32_t)(temp_buffer < zero);
            _flag_k = FK_CMP;

            if (temp_buffer != zero) {
                const uint32_t map_args[6] = {
                    MEM32(frame_ebp + 8U), MEM32(frame_ebp + 0x0CU),
                    MEM32(frame_ebp - 0x24U),
                    MEM32(frame_ebp - 0x1CU),
                    temp_buffer, wide_count
                };
                mapped = spinwin_call_import_slot(
                    SPINWIN_LC_MAP_STRING_W_IAT, 6, map_args);
                RECOMP_FLAGS_IN();

                _flag_a = mapped;
                _flag_b = mapped;
                _cf = 0U;
                _flag_k = FK_TEST;

                if (mapped != 0U) {
                    const uint32_t capacity = MEM32(frame_ebp + 0x1CU);
                    const uint32_t output = capacity == zero
                        ? zero : MEM32(frame_ebp + 0x18U);
                    const uint32_t output_count = capacity == zero
                        ? zero : capacity;
                    result = spinwin_exception_filter_wide_to_mb(
                        frame_ebp, temp_buffer, wide_count,
                        output, output_count, zero, zero);
                    RECOMP_FLAGS_IN();

                    g_esi = result;
                    _flag_a = result;
                    _flag_b = zero;
                    _cf = (uint32_t)(result < zero);
                    _flag_k = FK_CMP;
                    if (result != zero)
                        success = 1;
                }
            }
        }
    }

    if (!success) {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    if (spinwin_exception_filter_locale_frame_valid(frame_ebp))
        (void)spinwin_exception_filter_restore_frame(frame_ebp, result);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B44F: alternate cleanup entry whose zeroed comparison fails fast. */
void sub_0041B44F(void)
{
    const uint32_t frame_ebp = g_ebp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B44F));
    mach_enter();

    if (spinwin_exception_filter_locale_frame_valid(frame_ebp)) {
        g_esp = MEM32(frame_ebp - 0x18U);
        g_edi = 0U;
        g_ebx = 0U;
        MEM32(frame_ebp - 4U) |= UINT32_MAX;
        g_esi = MEM32(frame_ebp - 0x28U);

        /* CMP EBX,EDI is equal, so execution immediately reaches B415. */
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        (void)spinwin_exception_filter_restore_frame(frame_ebp, 0U);
    } else {
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B45D: shared mapping and multibyte-output continuation. */
void sub_0041B45D(void)
{
    const uint32_t frame_ebp = g_ebp;
    const uint32_t wide_buffer = g_ebx;
    const uint32_t wide_count = g_esi;
    const uint32_t zero = g_edi;
    uint32_t mapped = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int success = 0;

    RECOMP_ENTER(UINT32_C(0x0041B45D));
    mach_enter();

    if (spinwin_exception_filter_locale_frame_valid(frame_ebp)) {
        _flag_a = wide_buffer;
        _flag_b = zero;
        _cf = (uint32_t)(wide_buffer < zero);
        _flag_k = FK_CMP;

        if (wide_buffer != zero) {
            const uint32_t map_args[6] = {
                MEM32(frame_ebp + 8U), MEM32(frame_ebp + 0x0CU),
                MEM32(frame_ebp - 0x24U), MEM32(frame_ebp - 0x1CU),
                wide_buffer, wide_count
            };
            mapped = spinwin_call_import_slot(
                SPINWIN_LC_MAP_STRING_W_IAT, 6, map_args);
            RECOMP_FLAGS_IN();

            _flag_a = mapped;
            _flag_b = mapped;
            _cf = 0U;
            _flag_k = FK_TEST;

            if (mapped != 0U) {
                const uint32_t capacity = MEM32(frame_ebp + 0x1CU);
                const uint32_t output = capacity == zero
                    ? zero : MEM32(frame_ebp + 0x18U);
                const uint32_t output_count = capacity == zero
                    ? zero : capacity;
                result = spinwin_exception_filter_wide_to_mb(
                    frame_ebp, wide_buffer, wide_count,
                    output, output_count, zero, zero);
                RECOMP_FLAGS_IN();

                g_esi = result;
                _flag_a = result;
                _flag_b = zero;
                _cf = (uint32_t)(result < zero);
                _flag_k = FK_CMP;
                if (result != zero)
                    success = 1;
            }
        }
    }

    if (!success) {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    if (spinwin_exception_filter_locale_frame_valid(frame_ebp))
        (void)spinwin_exception_filter_restore_frame(frame_ebp, result);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B48A: WideCharToMultiByte tail with four arguments already stacked. */
void sub_0041B48A(void)
{
    const uint32_t frame_ebp = g_ebp;
    const uint32_t entry_esp = g_esp;
    const uint32_t wide_buffer = g_ebx;
    const uint32_t wide_count = g_esi;
    const uint32_t zero = g_edi;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int success = 0;
    int frame_valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041B48A));
    mach_enter();

    frame_valid = spinwin_exception_filter_locale_frame_valid(frame_ebp);
    if (frame_valid && stack_range(entry_esp, 16U)) {
        result = spinwin_exception_filter_wide_to_mb(
            frame_ebp, wide_buffer, wide_count,
            MEM32(entry_esp), MEM32(entry_esp + 4U),
            MEM32(entry_esp + 8U), MEM32(entry_esp + 12U));
        RECOMP_FLAGS_IN();

        g_esi = result;
        _flag_a = result;
        _flag_b = zero;
        _cf = (uint32_t)(result < zero);
        _flag_k = FK_CMP;
        if (result != zero)
            success = 1;
    }

    if (!success) {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }
    g_eax = result;
    if (frame_valid)
        (void)spinwin_exception_filter_restore_frame(frame_ebp, result);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B4A4: success tail returning the incoming ESI through B417. */
void sub_0041B4A4(void)
{
    const uint32_t frame_ebp = g_ebp;
    const uint32_t result = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B4A4));
    mach_enter();

    g_eax = result;
    if (spinwin_exception_filter_locale_frame_valid(frame_ebp))
        (void)spinwin_exception_filter_restore_frame(frame_ebp, result);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* sub_0041B397: second exception filter success leaf (PUSH 1; POP EAX; RET). */
void sub_0041B397(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0041B397));
    mach_enter();
    g_eax = 1U;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00414F66: validate, commit/flush, and reposition a CRT stream.
 *
 * Arguments are (stream, offset, origin). Origin 1 commits the stream and
 * adds the committed-byte count to the offset before seeking from the start.
 * Origin 2 seeks from end; origin 0 keeps the caller's current-relative
 * offset. The native helper always flushes after an accepted request.
 */

/*
 * sub_00414D74: fread-style buffered stream input.
 *
 * Arguments are (buffer, element_size, element_count, stream). The native
 * routine consumes any buffered prefix, then uses aligned descriptor reads
 * for larger requests and the stream's character reader for the tail.
 */
void sub_00414D74(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t caller_ebp = g_ebp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t destination = 0U;
    uint32_t element_size = 0U;
    uint32_t element_count = 0U;
    uint32_t stream = 0U;
    uint32_t total = 0U;
    uint32_t remaining = 0U;
    uint32_t buffer_size = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414D74));
    mach_enter();

    if (entry_esp >= 20U && stack_range(entry_esp, 20U) &&
        stack_range(entry_esp - 20U, 20U)) {
        const uint32_t frame_ebp = entry_esp - 4U;
        int stop_reading = 0;
        destination = MEM32(entry_esp + 4U);
        element_size = MEM32(entry_esp + 8U);
        element_count = MEM32(entry_esp + 12U);
        stream = MEM32(entry_esp + 16U);
        total = element_size * element_count;
        remaining = total;

        /* Match PUSH EBP; MOV EBP,ESP; PUSH ECX/EBX/ESI/EDI. */
        g_ebp = frame_ebp;
        g_esp = entry_esp - 20U;
        g_ebx = destination;
        g_esi = stream;
        g_edi = total;
        g_ecx = total;
        MEM32(frame_ebp - 4U) = total;

        if (total == 0U) {
            /* XOR EAX,EAX; the native zero-length path does not inspect FILE. */
            result = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else if (stack_range(stream, 0x1CU) &&
                   stack_range(destination, total)) {
            uint32_t stream_flags = MEM32(stream + 0x0CU);
            buffer_size = (stream_flags & UINT32_C(0x10C)) != 0U
                ? MEM32(stream + 0x18U) : UINT32_C(0x1000);

            /*
             * A live input buffer is consumed before any descriptor read.
             * The original uses memmove, advances the cursor, and reduces
             * both the FILE byte count and this call's remaining byte count.
             */
            if ((stream_flags & UINT32_C(0x10C)) != 0U &&
                MEM32(stream + 4U) != 0U) {
                const uint32_t available = MEM32(stream + 4U);
                const uint32_t cursor = MEM32(stream);
                const uint32_t copied = remaining < available
                    ? remaining : available;

                if (!stack_range(cursor, copied) ||
                    !stack_range(destination, copied)) {
                    MEM32(stream + 0x0CU) |= UINT32_C(0x20);
                    stop_reading = 1;
                } else {
                    if (copied != 0U) {
                        memmove(hle_ptr(destination), hle_ptr(cursor),
                                (size_t)copied);
                    }
                    remaining -= copied;
                    MEM32(stream + 4U) = available - copied;
                    MEM32(stream) = cursor + copied;
                    destination += copied;
                    g_ebx = destination;
                    g_edi = total;
                }
            }

            while (remaining != 0U && !stop_reading) {
                uint32_t read_count;

                g_ecx = remaining;
                if (remaining >= buffer_size) {
                    uint32_t bulk_count = remaining;
                    if (buffer_size != 0U)
                        bulk_count -= remaining % buffer_size;

                    const uint32_t read_args[3] = {
                        MEM32(stream + 0x10U), destination, bulk_count
                    };
                    read_count = hle_call_guest(
                        UINT32_C(0x00417972), 3, read_args);
                    RECOMP_FLAGS_IN();

                    if (read_count == 0U) {
                        MEM32(stream + 0x0CU) |= UINT32_C(0x10);
                        break;
                    }
                    if (read_count == UINT32_MAX) {
                        MEM32(stream + 0x0CU) |= UINT32_C(0x20);
                        break;
                    }
                    if (read_count > bulk_count ||
                        read_count > remaining ||
                        !stack_range(destination, read_count)) {
                        MEM32(stream + 0x0CU) |= UINT32_C(0x20);
                        break;
                    }

                    remaining -= read_count;
                    destination += read_count;
                    g_ebx = destination;
                } else {
                    const uint32_t character_args[1] = {stream};
                    const uint32_t character = hle_call_guest(
                        UINT32_C(0x00417899), 1, character_args);
                    RECOMP_FLAGS_IN();

                    if (character == 0U) {
                        MEM32(stream + 0x0CU) |= UINT32_C(0x10);
                        break;
                    }
                    if (character == UINT32_MAX) {
                        /*
                         * The character-reader HLE publishes EOF/error in
                         * the FILE flags. Preserve that distinction even
                         * though both paths use its -1 return sentinel.
                         */
                        stream_flags = MEM32(stream + 0x0CU);
                        if ((stream_flags & UINT32_C(0x10)) == 0U)
                            MEM32(stream + 0x0CU) =
                                stream_flags | UINT32_C(0x20);
                        break;
                    }
                    if (!stack_range(destination, 1U)) {
                        MEM32(stream + 0x0CU) |= UINT32_C(0x20);
                        break;
                    }

                    MEM8(destination) = (uint8_t)character;
                    ++destination;
                    --remaining;
                    g_ebx = destination;
                    /* The native loop reloads its buffer-size local here. */
                    buffer_size = MEM32(stream + 0x18U);
                }
            }

            if (remaining == 0U) {
                /* All bytes were read: return the original element count. */
                result = element_count;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_CMP;
            } else {
                const uint32_t bytes_read = total - remaining;
                result = element_size != 0U
                    ? bytes_read / element_size : 0U;
                g_edx = element_size != 0U
                    ? bytes_read % element_size : 0U;

                /* The shared native exit preserves SUB's final flags. */
                _flag_a = total;
                _flag_b = remaining;
                _cf = (uint32_t)(total < remaining);
                _flag_k = FK_CMP;
            }
        } else {
            result = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        result = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = caller_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


void sub_00414F66(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t stream = 0U;
    uint32_t offset = 0U;
    uint32_t origin = 0U;
    uint32_t stream_flags = 0U;
    uint32_t result = UINT32_MAX;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x00414F66));
    mach_enter();

    if (stack_range(entry_esp, 16U)) {
        stream = MEM32(entry_esp + 4U);
        offset = MEM32(entry_esp + 8U);
        origin = MEM32(entry_esp + 12U);

        if (stack_range(stream, 0x1CU)) {
            stream_flags = MEM32(stream + 0x0CU);

            /* The original test is TEST AL,83h, not a generic FILE* check. */
            if ((stream_flags & UINT32_C(0x83)) != 0U && origin <= 2U) {
                stream_flags &= ~UINT32_C(0x10);
                MEM32(stream + 0x0CU) = stream_flags;

                if (origin == 1U) {
                    const uint32_t commit_args[1] = {stream};
                    const uint32_t committed = hle_call_guest(
                        SPINWIN_STREAM_COMMIT_HELPER, 1, commit_args);
                    RECOMP_FLAGS_IN();

                    offset += committed;
                    MEM32(entry_esp + 8U) = offset;
                    origin = 0U;
                }

                {
                    const uint32_t flush_args[1] = {stream};
                    (void)hle_call_guest(
                        SPINWIN_STREAM_CLOSE_HELPER, 1, flush_args);
                    RECOMP_FLAGS_IN();
                }

                stream_flags = MEM32(stream + 0x0CU);
                if ((stream_flags & UINT32_C(0x80)) != 0U) {
                    stream_flags &= ~UINT32_C(0x03);
                    MEM32(stream + 0x0CU) = stream_flags;
                } else if ((stream_flags & UINT32_C(0x09)) ==
                               UINT32_C(0x09) &&
                           (stream_flags & UINT32_C(0x400)) == 0U) {
                    MEM32(stream + 0x18U) = UINT32_C(0x200);
                }

                {
                    const uint32_t seek_args[3] = {
                        MEM32(stream + 0x10U), offset, origin
                    };
                    const uint32_t seek_result = hle_call_guest(
                        SPINWIN_STREAM_SEEK_HELPER, 3, seek_args);
                    RECOMP_FLAGS_IN();

                    /* CMP EAX,-1 / SETNE CL / DEC ECX / MOV EAX,ECX. */
                    const uint32_t succeeded =
                        seek_result != UINT32_MAX ? 1U : 0U;
                    g_ecx = succeeded != 0U ? 0U : UINT32_MAX;
                    result = g_ecx;
                    _flag_a = succeeded;
                    _flag_b = 1U;
                    /* DEC preserves CF from the preceding unsigned CMP. */
                    _cf = succeeded;
                    _flag_k = FK_DEC;
                }
                valid = 1;
            }
        }
    }

    if (!valid) {
        MEM32(SPINWIN_STREAM_ERROR_GLOBAL) = UINT32_C(0x16);
        result = UINT32_MAX;
        /* OR EAX,-1 leaves all bits set; the harness models its
           logical result through the same zero/sign/parity flag path as TEST. */
        _flag_a = UINT32_MAX;
        _flag_b = UINT32_MAX;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/* sub_00414FF2: forward the caller's size and current stream to 0x00415004. */
void sub_00414FF2(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00414FF2));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        const uint32_t current_stream =
            MEM32(UINT32_C(0x0091885C));
        const uint32_t arguments[2] = {
            MEM32(entry_esp + 4U), current_stream
        };
        result = hle_call_guest(UINT32_C(0x00415004), 2, arguments);
        RECOMP_FLAGS_IN();

        /* The original POP ECX / POP ECX leaves the global stream in ECX. */
        g_ecx = current_stream;
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00415004: acquire a bounded heap buffer, reclaiming capacity if needed.
 *
 * The second argument is the retry/reclamation context. A null context
 * suppresses reclamation. The size ceiling is the native unsigned
 * 0xFFFFFFE0 guard; a successful reclaim restarts the aligned allocator.
 */
void sub_00415004(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415004));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t requested = MEM32(entry_esp + 4U);
        const uint32_t reclaim_context = MEM32(entry_esp + 8U);

        if (requested <= UINT32_C(0xFFFFFFE0)) {
            for (;;) {
                const uint32_t allocation_args[1] = {requested};
                result = hle_call_guest(
                    UINT32_C(0x00415030), 1, allocation_args);
                RECOMP_FLAGS_IN();

                /* POP ECX consumes the temporary size argument after CALL. */
                g_ecx = requested;
                if (result != 0U) {
                    _flag_a = result;
                    _flag_b = result;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    break;
                }

                if (reclaim_context == 0U) {
                    /* CMP [ESP+8],EAX is equal here because EAX is zero. */
                    _flag_a = reclaim_context;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_CMP;
                    break;
                }

                {
                    const uint32_t reclaim_args[1] = {requested};
                    const uint32_t reclaimed = hle_call_guest(
                        UINT32_C(0x00418244), 1, reclaim_args);
                    RECOMP_FLAGS_IN();
                    g_ecx = requested;

                    if (reclaimed != 0U)
                        continue;
                }

                /* Failed reclamation falls through to XOR EAX,EAX. */
                result = 0U;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
                break;
            }
        } else {
            /* The unsigned JA guard returns through XOR EAX,EAX. */
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_00415066: allocate and initialize a size-product heap block.
 *
 * The raw 32-bit product is retained for the registry lookup and zeroing;
 * the HeapAlloc size is rounded to sixteen bytes (with zero promoted to one
 * before rounding). A failed allocation can trigger one runtime reclamation
 * callback and retry while the current-stream global is nonzero.
 */
void sub_00415066(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t product = 0U, allocation_size = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x00415066));
    mach_enter();

    if (stack_range(entry_esp, 12U)) {
        const uint32_t count = MEM32(entry_esp + 4U);
        const uint32_t element_size = MEM32(entry_esp + 8U);
        product = (uint32_t)((uint64_t)count * (uint64_t)element_size);
        allocation_size = product;
        valid = 1;
    }

    if (valid) {
        if (allocation_size <= UINT32_C(0xFFFFFFE0)) {
            if (allocation_size == 0U)
                allocation_size = 1U;
            allocation_size =
                (allocation_size + UINT32_C(0x0F)) & UINT32_C(0xFFFFFFF0);
        }

        for (;;) {
            /* XOR EDI,EDI; CMP ESI,0FFFFFFE0h. */
            g_edi = 0U;
            _flag_a = allocation_size;
            _flag_b = UINT32_C(0xFFFFFFE0);
            _cf = allocation_size < UINT32_C(0xFFFFFFE0);
            _flag_k = FK_CMP;

            if (allocation_size <= UINT32_C(0xFFFFFFE0)) {
                if (product <= MEM32(UINT32_C(0x00424E84))) {
                    const uint32_t lookup_args[1] = {product};
                    const uint32_t cached_block = hle_call_guest(
                        UINT32_C(0x0041862F), 1, lookup_args);
                    RECOMP_FLAGS_IN();

                    /* The native POP ECX consumes the lookup size argument. */
                    g_ecx = product;
                    g_edi = cached_block;
                    _flag_a = cached_block;
                    _flag_b = cached_block;
                    _cf = 0U;
                    _flag_k = FK_TEST;

                    if (cached_block != 0U) {
                        const uint32_t zero_args[3] = {
                            cached_block, 0U, product
                        };
                        (void)hle_call_guest(
                            UINT32_C(0x00418DE0), 3, zero_args);
                        RECOMP_FLAGS_IN();

                        /* ADD ESP,0Ch follows the cdecl memset-style helper. */
                        _flag_a = entry_esp - UINT32_C(0x18);
                        _flag_b = UINT32_C(0x0C);
                        _cf = (_flag_a + _flag_b) < _flag_a;
                        _flag_k = FK_ADD;
                        result = cached_block;
                        break;
                    }
                }

                {
                    const uint32_t heap_args[3] = {
                        MEM32(UINT32_C(0x00919D7C)),
                        8U,
                        allocation_size
                    };
                    const uint32_t allocated = hle_call_guest(
                        MEM32(UINT32_C(0x0041D108)), 3, heap_args);
                    RECOMP_FLAGS_IN();

                    g_edi = allocated;
                    _flag_a = allocated;
                    _flag_b = allocated;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    if (allocated != 0U) {
                        result = allocated;
                        break;
                    }
                }
            }

            /* A failed allocation (or oversized request) can reclaim/retry
               only while the executable's current-stream global is nonzero. */
            {
                const uint32_t current_stream =
                    MEM32(UINT32_C(0x0091885C));
                _flag_a = current_stream;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_CMP;
                if (current_stream == 0U) {
                    result = 0U;
                    break;
                }
            }

            {
                const uint32_t reclaim_args[1] = {allocation_size};
                const uint32_t reclaimed = hle_call_guest(
                    UINT32_C(0x00418244), 1, reclaim_args);
                RECOMP_FLAGS_IN();

                /* Native POP ECX leaves the aligned request size in ECX. */
                g_ecx = allocation_size;
                _flag_a = reclaimed;
                _flag_b = reclaimed;
                _cf = 0U;
                _flag_k = FK_TEST;

                if (reclaimed == 0U) {
                    /* XOR EAX,EAX on the failed-reclamation exit. */
                    result = 0U;
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    break;
                }
            }
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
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
 * sub_00415232: acquire a stream conversion buffer, convert text, then release.
 *
 * The third converter argument is the address of the caller's third argument
 * slot, not the value stored in that slot. The result from sub_00415A97 is
 * retained across the release helper and returned to the caller.
 */
void sub_00415232(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = entry_esp - 4U;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t stream = 0U, input = 0U;
    uint32_t buffer_context = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00415232));
    mach_enter();

    if (entry_esp >= 0x24U && stack_range(entry_esp, 16U) &&
        stack_range(entry_esp - 0x24U, 0x24U)) {
        stream = MEM32(entry_esp + 4U);
        input = MEM32(entry_esp + 8U);
        g_ebp = frame_ebp;

        /* PUSH stream; CALL sub_00418E38. */
        g_esp = entry_esp - 0x10U;
        {
            const uint32_t acquire_args[1] = {stream};
            buffer_context = hle_call_guest(
                UINT32_C(0x00418E38), 1, acquire_args);
            RECOMP_FLAGS_IN();
        }
        g_esi = buffer_context;

        /* PUSH &arg2, PUSH arg1, PUSH arg0; CALL sub_00415A97. */
        g_esp = entry_esp - 0x1CU;
        {
            const uint32_t convert_args[3] = {
                stream, input, entry_esp + 12U
            };
            result = hle_call_guest(
                UINT32_C(0x00415A97), 3, convert_args);
            RECOMP_FLAGS_IN();
        }
        g_edi = result;

        /* PUSH stream, PUSH buffer_context; CALL sub_00418EC5. */
        g_esp = entry_esp - 0x24U;
        {
            const uint32_t release_args[2] = {
                buffer_context, stream
            };
            (void)hle_call_guest(
                UINT32_C(0x00418EC5), 2, release_args);
            RECOMP_FLAGS_IN();
        }

        /* ADD ESP,18h removes all six pushed arguments. */
        _flag_a = entry_esp - UINT32_C(0x24);
        _flag_b = UINT32_C(0x18);
        _cf = (_flag_a + _flag_b) < _flag_a;
        _flag_k = FK_ADD;
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = result;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_004154DC: select the decimal descriptor parser and publish its output.
 *
 * Nonzero mode parses into the wrapper's eight-byte local record and copies
 * both DWORDs to the caller's output. Zero mode passes the address of the
 * caller's end-pointer slot to the alternate parser and copies the updated
 * end pointer to the output's first DWORD.
 */
void sub_004154DC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t frame_ebp = entry_esp - 4U;
    const uint32_t local_record = frame_ebp - 8U;
    const uint32_t saved_ebp = g_ebp;
    uint32_t output = 0U;
    uint32_t mode = 0U;
    uint32_t input = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004154DC));
    mach_enter();

    if (entry_esp >= 0x14U && stack_range(entry_esp, 16U) &&
        stack_range(entry_esp - 0x14U, 0x14U)) {
        mode = MEM32(entry_esp + 4U);
        output = MEM32(entry_esp + 8U);
        input = MEM32(entry_esp + 12U);
        g_ebp = frame_ebp;
        g_esp = entry_esp - 0x0CU;

        if (mode != 0U) {
            const uint32_t parse_args[2] = {local_record, input};
            g_esp = entry_esp - 0x14U;
            (void)hle_call_guest(
                UINT32_C(0x00419F68), 2, parse_args);
            RECOMP_FLAGS_IN();

            /* POP ECX / POP ECX removes the local-record and input pushes. */
            g_esp = entry_esp - 0x0CU;
            if (stack_range(output, 8U) &&
                stack_range(local_record, 8U)) {
                const uint32_t low = MEM32(local_record);
                const uint32_t high = MEM32(local_record + 4U);
                MEM32(output) = low;
                MEM32(output + 4U) = high;
                g_ecx = high;
            }
        } else {
            const uint32_t parse_args[2] = {entry_esp + 12U, input};
            g_esp = entry_esp - 0x14U;
            (void)hle_call_guest(
                UINT32_C(0x00419F95), 2, parse_args);
            RECOMP_FLAGS_IN();

            /* The alternate parser writes its updated end pointer in arg2. */
            g_esp = entry_esp - 0x0CU;
            if (stack_range(output, 4U) &&
                stack_range(entry_esp + 12U, 4U)) {
                const uint32_t end_pointer = MEM32(entry_esp + 12U);
                MEM32(output) = end_pointer;
                g_ecx = end_pointer;
            }
        }
    } else {
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = output;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041541C: insert the active locale's decimal separator into a numeric
 * string. The native routine first case-folds byte zero; an initial 'e'
 * selects the beginning of the buffer, otherwise it skips byte zero and
 * advances over locale-classified decimal digits. The suffix, including its
 * terminator, is shifted one byte right to make room for the separator.
 */
void sub_0041541C(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t buffer = 0U;
    uint32_t insertion = 0U;
    uint32_t eax_value = g_eax;
    uint32_t ecx_value = g_ecx;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041541C));
    mach_enter();

    if (stack_range(entry_esp, 8U)) {
        buffer = MEM32(entry_esp + 4U);
        if (stack_range(buffer, 1U) &&
            stack_range(UINT32_C(0x00424FB0), 4U) &&
            stack_range(UINT32_C(0x00424FB4), 1U) &&
            stack_range(UINT32_C(0x00424FBC), 4U)) {
            const int32_t first_character =
                (int32_t)(int8_t)MEM8(buffer);
            const uint32_t lowercase_args[1] = {
                (uint32_t)first_character
            };
            const uint32_t lowercase = hle_call_guest(
                UINT32_C(0x00419B0B), 1, lowercase_args);
            RECOMP_FLAGS_IN();

            eax_value = lowercase;
            ecx_value = (uint32_t)first_character; /* POP ECX after the call. */
            _flag_a = lowercase;
            _flag_b = (uint32_t)'e';
            _cf = (uint32_t)(lowercase < (uint32_t)'e');
            _flag_k = FK_CMP;

            if (lowercase == (uint32_t)'e') {
                insertion = buffer;
                valid = 1;
            } else if ((uint64_t)buffer + 1U <= UINT32_MAX) {
                uint32_t cursor = buffer + 1U;
                const uint32_t max_char_size =
                    MEM32(UINT32_C(0x00424FB0));
                const uint32_t ctype_table =
                    MEM32(UINT32_C(0x00424FBC));

                g_esi = cursor;
                while (stack_range(cursor, 1U)) {
                    const int32_t character =
                        (int32_t)(int8_t)MEM8(cursor);
                    uint32_t class_flags = 0U;

                    if (max_char_size > 1U) {
                        const uint32_t class_args[2] = {
                            (uint32_t)character, 4U
                        };
                        class_flags = hle_call_guest(
                            UINT32_C(0x00419A96), 2, class_args);
                        RECOMP_FLAGS_IN();
                        ecx_value = 4U; /* The two native POP ECX operations. */
                    } else {
                        const int64_t class_address =
                            (int64_t)(uint64_t)ctype_table +
                            (int64_t)character * 2;
                        ecx_value = ctype_table;
                        if (ctype_table != 0U &&
                            class_address >= 0 &&
                            class_address <= (int64_t)UINT32_MAX &&
                            stack_range((uint32_t)class_address, 1U)) {
                            class_flags =
                                (uint32_t)(MEM8((uint32_t)class_address) & 4U);
                        }
                    }

                    eax_value = class_flags;
                    _flag_a = class_flags;
                    _flag_b = class_flags;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                    if (class_flags == 0U) {
                        break;
                    }

                    if (cursor == UINT32_MAX) {
                        break;
                    }
                    ++cursor;
                    g_esi = cursor;
                }

                insertion = cursor;
                valid = stack_range(insertion, 1U);
            }

            if (valid) {
                const uint8_t separator = MEM8(UINT32_C(0x00424FB4));
                uint32_t terminator = insertion;
                int found_terminator = 0;

                /* The original loop also writes the shifted NUL one byte
                 * beyond its old location, so reserve that byte explicitly. */
                for (uint32_t scanned = 0U;
                     scanned < UINT32_C(0x100000);
                     ++scanned) {
                    if (!stack_range(terminator, 1U)) {
                        break;
                    }
                    if (MEM8(terminator) == 0U) {
                        found_terminator =
                            terminator != UINT32_MAX &&
                            stack_range(terminator + 1U, 1U);
                        break;
                    }
                    if (terminator == UINT32_MAX) {
                        break;
                    }
                    ++terminator;
                }

                if (found_terminator) {
                    const uint8_t byte_after_old_nul =
                        MEM8(terminator + 1U);
                    uint32_t position = terminator;

                    for (;;) {
                        MEM8(position + 1U) = MEM8(position);
                        if (position == insertion) {
                            break;
                        }
                        --position;
                    }
                    MEM8(insertion) = separator;

                    eax_value = (eax_value & UINT32_C(0xFFFFFF00)) |
                                (uint32_t)byte_after_old_nul;
                    ecx_value &= UINT32_C(0xFFFFFF00);
                    _flag_a = 0U;
                    _flag_b = 0U;
                    _cf = 0U;
                    _flag_k = FK_TEST;
                }
            }
        }
    }

    g_eax = eax_value;
    g_ecx = ecx_value;
    g_esi = saved_esi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


/*
 * sub_0041551A: render a CRT scientific-format value into the caller's buffer.
 *
 * With the CRT recursion flag clear, convert the binary64 argument into the
 * active decimal record and round precision+1 significant digits. With the
 * flag set, reuse the record in 0x009187F0 and insert the locale separator
 * into the already-built digit string. Both paths append the executable's
 * "e+000" template, optionally capitalize E, and encode scale-1 as a signed
 * three-digit exponent.
 */
void sub_0041551A(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const uint32_t saved_ebp = g_ebp;
    uint32_t number_pointer = 0U;
    uint32_t output = 0U;
    uint32_t record = 0U;
    uint32_t digit_string = 0U;
    uint32_t precision = 0U;
    uint32_t uppercase = 0U;
    uint32_t state = 0U;
    uint32_t cursor = 0U;
    uint32_t format_destination = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int negative = 0;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041551A));
    mach_enter();

    if (stack_range(entry_esp, 20U) &&
        stack_range(UINT32_C(0x009187F4), 1U) &&
        stack_range(UINT32_C(0x00424FB4), 1U)) {
        number_pointer = MEM32(entry_esp + 4U);
        output = MEM32(entry_esp + 8U);
        precision = MEM32(entry_esp + 12U);
        uppercase = MEM32(entry_esp + 16U);
        state = MEM8(UINT32_C(0x009187F4));

        if ((int32_t)precision >= 0 &&
            precision <= UINT32_C(0x10000) &&
            stack_range(output, 1U)) {
            if (state == 0U &&
                stack_range(number_pointer, sizeof(double))) {
                const uint32_t number[2] = {
                    MEM32(number_pointer), MEM32(number_pointer + 4U)
                };
                /* The native caller loads the pointed-to QWORD and passes it
                 * by value to the CRT decimal conversion helper. */
                record = hle_call_guest(
                    UINT32_C(0x0041A137), 2, number);
                RECOMP_FLAGS_IN();
            } else if (state != 0U &&
                       stack_range(UINT32_C(0x009187F0), 4U)) {
                record = MEM32(UINT32_C(0x009187F0));
            }

            if (record != 0U && stack_range(record, 16U)) {
                negative = MEM32(record) == (uint32_t)'-';
                digit_string = MEM32(record + 0x0CU);

                if (stack_range(digit_string, 1U)) {
                    if (state == 0U) {
                        const uint64_t destination64 =
                            (uint64_t)output +
                            (negative ? 1U : 0U) +
                            (precision != 0U ? 1U : 0U);
                        const uint32_t count = precision + 1U;

                        if (destination64 <= UINT32_MAX &&
                            stack_range((uint32_t)destination64,
                                        count + 2U)) {
                            const uint32_t convert_args[3] = {
                                (uint32_t)destination64, count, record
                            };
                            const uint32_t converted = hle_call_guest(
                                UINT32_C(0x0041A0C0), 3, convert_args);
                            RECOMP_FLAGS_IN();
                            valid = converted == (uint32_t)destination64;
                            g_ebx = precision;
                            g_esi = record;
                            g_edx = record;
                        }
                    } else {
                        valid = 1;
                        if (precision != 0U) {
                            const uint64_t prefix64 =
                                (uint64_t)output + (negative ? 1U : 0U);
                            if (prefix64 > UINT32_MAX ||
                                !stack_range((uint32_t)prefix64, 1U)) {
                                valid = 0;
                            } else {
                                const uint32_t prefix = (uint32_t)prefix64;
                                uint32_t length = 0U;
                                while (length < UINT32_C(0x10000) &&
                                       prefix <= UINT32_MAX - length &&
                                       stack_range(prefix + length, 1U) &&
                                       MEM8(prefix + length) != 0U) {
                                    ++length;
                                }
                                if (length == UINT32_C(0x10000) ||
                                    !stack_range(prefix, length + 1U) ||
                                    !stack_range(prefix + 1U, length + 1U)) {
                                    valid = 0;
                                } else {
                                    memmove(hle_ptr(prefix + 1U),
                                            hle_ptr(prefix),
                                            (size_t)length + 1U);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (valid) {
        cursor = output;
        if (negative) {
            MEM8(cursor) = (uint8_t)'-';
            ++cursor;
        }

        if (precision != 0U) {
            const uint64_t first_digit64 = (uint64_t)cursor + 1U;
            if (first_digit64 > UINT32_MAX ||
                !stack_range(cursor, 2U) ||
                !stack_range((uint32_t)first_digit64, 1U)) {
                valid = 0;
            } else {
                const uint8_t first_digit = MEM8((uint32_t)first_digit64);
                MEM8(cursor) = first_digit;
                MEM8((uint32_t)first_digit64) =
                    MEM8(UINT32_C(0x00424FB4));
                cursor = (uint32_t)first_digit64;
            }
        }

        if (valid) {
            const uint64_t format_destination64 =
                (uint64_t)cursor +
                (state == 0U ? 1U : 0U) +
                (uint64_t)precision;
            if (format_destination64 > UINT32_MAX ||
                !stack_range((uint32_t)format_destination64, 6U)) {
                valid = 0;
            } else {
                format_destination = (uint32_t)format_destination64;
                const uint32_t copy_args[2] = {
                    format_destination, UINT32_C(0x0041D4B0)
                };
                const uint32_t copied = hle_call_guest(
                    UINT32_C(0x00419FD0), 2, copy_args);
                RECOMP_FLAGS_IN();
                valid = copied == format_destination;
            }
        }
    }

    if (valid) {
        _flag_a = uppercase;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_CMP;

        if (uppercase != 0U)
            MEM8(format_destination) = (uint8_t)'E';

        cursor = format_destination + 1U;
        _flag_a = (uint32_t)MEM8(digit_string) << 24U;
        _flag_b = (uint32_t)'0' << 24U;
        _cf = (uint32_t)(MEM8(digit_string) < (uint8_t)'0');
        _flag_k = FK_NARROW(FK_CMP, 24);

        if (MEM8(digit_string) != (uint8_t)'0') {
            uint32_t exponent = MEM32(record + 4U) - 1U;
            if ((int32_t)exponent < 0) {
                MEM8(cursor) = (uint8_t)'-';
                exponent = 0U - exponent;
            }
            ++cursor;

            if (exponent >= 100U) {
                const uint32_t hundreds = exponent / 100U;
                const uint8_t old_digit = MEM8(cursor);
                MEM8(cursor) = (uint8_t)(old_digit + (uint8_t)hundreds);
                _flag_a = (uint32_t)old_digit << 24U;
                _flag_b = (hundreds & 0xFFU) << 24U;
                _cf = (uint32_t)((uint32_t)old_digit + hundreds > 0xFFU);
                _flag_k = FK_NARROW(FK_ADD, 24);
                exponent %= 100U;
            }
            ++cursor;

            if (exponent >= 10U) {
                const uint32_t tens = exponent / 10U;
                const uint8_t old_digit = MEM8(cursor);
                MEM8(cursor) = (uint8_t)(old_digit + (uint8_t)tens);
                _flag_a = (uint32_t)old_digit << 24U;
                _flag_b = (tens & 0xFFU) << 24U;
                _cf = (uint32_t)((uint32_t)old_digit + tens > 0xFFU);
                _flag_k = FK_NARROW(FK_ADD, 24);
                exponent %= 10U;
            }

            {
                const uint8_t old_digit = MEM8(cursor + 1U);
                MEM8(cursor + 1U) =
                    (uint8_t)(old_digit + (uint8_t)exponent);
                _flag_a = (uint32_t)old_digit << 24U;
                _flag_b = (exponent & 0xFFU) << 24U;
                _cf = (uint32_t)((uint32_t)old_digit + exponent > 0xFFU);
                _flag_k = FK_NARROW(FK_ADD, 24);
            }
            g_ecx = cursor;
        } else {
            g_ecx = cursor;
        }
    } else {
        output = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = output;
    g_ebx = saved_ebx;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
/* Shift a bounded guest C string right, retaining its NUL terminator. */
static int spinwin_shift_output_string(uint32_t address, uint32_t amount)
{
    uint32_t length = 0U;
    uint64_t destination;

    if (amount == 0U)
        return stack_range(address, 1U);
    if (!stack_range(address, 1U))
        return 0;

    while (length < UINT32_C(0x10000) &&
           address <= UINT32_MAX - length &&
           stack_range(address + length, 1U) &&
           MEM8(address + length) != 0U) {
        ++length;
    }
    if (length == UINT32_C(0x10000) ||
        address > UINT32_MAX - length)
        return 0;

    destination = (uint64_t)address + (uint64_t)amount;
    if (destination > UINT32_MAX ||
        !stack_range(address, length + 1U) ||
        !stack_range((uint32_t)destination, length + 1U))
        return 0;

    memmove(hle_ptr((uint32_t)destination), hle_ptr(address),
            (size_t)length + 1U);
    return 1;
}


/*
 * sub_0041561E: CRT fixed-point formatter.
 *
 * Convert the pointed-to binary64 value into a decimal record, round
 * (scale + precision) significant digits, and arrange the resulting string
 * around the decimal separator. Values whose decimal scale is nonpositive
 * receive a leading zero; negative scales also receive zero padding between
 * the separator and the significant digits. The recursive path reuses the
 * shared decimal record at 0x009187F0.
 */
/*
 * sub_004156FC: prepare the shared decimal record for CRT %g-style output.
 * The rounded decimal exponent selects fixed notation for [-4, precision)
 * and scientific notation otherwise. The wrapper owns the recursion flag
 * while the selected formatter consumes the prebuilt digit string.
 */
void sub_004156FC(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t number_pointer = 0U;
    uint32_t output = 0U;
    uint32_t precision = 0U;
    uint32_t option = 0U;
    uint32_t record = 0U;
    uint32_t digit_destination = 0U;
    uint32_t initial_exponent = 0U;
    uint32_t exponent = 0U;
    uint32_t end = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int negative = 0;
    int rounded_scale_up = 0;
    int scientific = 0;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x004156FC));
    mach_enter();

    if (stack_range(entry_esp, 20U) &&
        stack_range(UINT32_C(0x009187F0), 4U) &&
        stack_range(UINT32_C(0x009187F8), 5U)) {
        number_pointer = MEM32(entry_esp + 4U);
        output = MEM32(entry_esp + 8U);
        precision = MEM32(entry_esp + 12U);
        option = MEM32(entry_esp + 16U);

        if ((int32_t)precision >= 0 &&
            precision <= UINT32_C(0x10000) &&
            stack_range(number_pointer, sizeof(double)) &&
            precision <= UINT32_MAX - 8U &&
            stack_range(output, precision + 8U)) {
            const uint32_t number[2] = {
                MEM32(number_pointer), MEM32(number_pointer + 4U)
            };
            record = hle_call_guest(
                UINT32_C(0x0041A137), 2, number);
            RECOMP_FLAGS_IN();

            if (record != 0U && stack_range(record, 16U)) {
                MEM32(UINT32_C(0x009187F0)) = record;
                initial_exponent = MEM32(record + 4U) - 1U;
                MEM32(UINT32_C(0x009187F8)) = initial_exponent;
                negative = MEM32(record) == (uint32_t)'-';
                digit_destination = output + (negative ? 1U : 0U);

                if (digit_destination >= output &&
                    precision <= UINT32_MAX - 2U &&
                    stack_range(digit_destination, precision + 2U)) {
                    const uint32_t round_args[3] = {
                        digit_destination, precision, record
                    };
                    const uint32_t rounded = hle_call_guest(
                        UINT32_C(0x0041A0C0), 3, round_args);
                    RECOMP_FLAGS_IN();
                    valid = rounded == digit_destination;
                }

                if (valid) {
                    exponent = MEM32(record + 4U) - 1U;
                    rounded_scale_up =
                        (int32_t)initial_exponent < (int32_t)exponent;
                    MEM8(UINT32_C(0x009187FC)) =
                        (uint8_t)(rounded_scale_up != 0);
                    MEM32(UINT32_C(0x009187F8)) = exponent;
                    g_ebx = precision;
                    g_edi = number_pointer;
                    g_esi = digit_destination;
                    g_ecx = (uint32_t)(rounded_scale_up != 0);

                    _flag_a = exponent;
                    _flag_b = (uint32_t)-4;
                    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
                    _flag_k = FK_CMP;
                    scientific = (int32_t)exponent < -4;
                    if (!scientific) {
                        _flag_a = exponent;
                        _flag_b = precision;
                        _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
                        _flag_k = FK_CMP;
                        scientific = (int32_t)exponent >=
                                     (int32_t)precision;
                    }

                    if (!scientific && rounded_scale_up) {
                        end = digit_destination;
                        while (end - digit_destination <
                                   UINT32_C(0x10000) &&
                               stack_range(end, 1U) &&
                               MEM8(end) != 0U)
                            ++end;
                        if (end == digit_destination ||
                            end - digit_destination >= UINT32_C(0x10000) ||
                            !stack_range(end, 1U)) {
                            valid = 0;
                        } else {
                            /* The native AND with AL=0 removes the last digit. */
                            MEM8(end - 1U) = 0U;
                        }
                    }
                }
            }
        }
    }

    if (valid) {
        if (scientific) {
            const uint32_t format_args[4] = {
                number_pointer, output, precision, option
            };
            g_eax = hle_call_guest(
                UINT32_C(0x00415797), 4, format_args);
            RECOMP_FLAGS_IN();
        } else {
            const uint32_t format_args[3] = {
                number_pointer, output, precision
            };
            g_eax = hle_call_guest(
                UINT32_C(0x004157BE), 3, format_args);
            RECOMP_FLAGS_IN();
        }
    } else {
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_0041561E(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t number_pointer = 0U;
    uint32_t output = 0U;
    uint32_t precision = 0U;
    uint32_t record = 0U;
    uint32_t scale = 0U;
    uint32_t digit_start = 0U;
    uint32_t padding = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int state = 0;
    int negative = 0;
    int valid = 0;

    RECOMP_ENTER(UINT32_C(0x0041561E));
    mach_enter();

    if (stack_range(entry_esp, 16U) &&
        stack_range(UINT32_C(0x009187F0), 8U) &&
        stack_range(UINT32_C(0x00424FB4), 1U)) {
        number_pointer = MEM32(entry_esp + 4U);
        output = MEM32(entry_esp + 8U);
        precision = MEM32(entry_esp + 12U);
        state = MEM8(UINT32_C(0x009187F4));

        if ((int32_t)precision >= 0 &&
            precision <= UINT32_C(0x10000) &&
            stack_range(output, 2U)) {
            if (state == 0) {
                if (stack_range(number_pointer, sizeof(double))) {
                    const uint32_t number[2] = {
                        MEM32(number_pointer), MEM32(number_pointer + 4U)
                    };
                    record = hle_call_guest(
                        UINT32_C(0x0041A137), 2, number);
                    RECOMP_FLAGS_IN();
                }
            } else {
                record = MEM32(UINT32_C(0x009187F0));
            }

            if (record != 0U && stack_range(record, 16U)) {
                negative = MEM32(record) == (uint32_t)'-';
                scale = MEM32(record + 4U);
                digit_start = output + (negative ? 1U : 0U);
                valid = digit_start >= output &&
                        stack_range(digit_start, 1U);

                if (valid && state == 0) {
                    const uint32_t digit_count = scale + precision;
                    const uint32_t convert_args[3] = {
                        digit_start, digit_count, record
                    };
                    if (stack_range(digit_start, 2U)) {
                        const uint32_t converted = hle_call_guest(
                            UINT32_C(0x0041A0C0), 3, convert_args);
                        RECOMP_FLAGS_IN();
                        valid = converted == digit_start;
                        /* Rounding can increment the descriptor's scale. */
                        scale = MEM32(record + 4U);
                    } else {
                        valid = 0;
                    }
                } else if (valid && state != 0 &&
                           MEM32(UINT32_C(0x009187F8)) == precision) {
                    const uint64_t last_digit =
                        (uint64_t)digit_start + precision;
                    if (last_digit <= UINT32_MAX &&
                        stack_range((uint32_t)last_digit, 2U)) {
                        MEM8((uint32_t)last_digit) = (uint8_t)'0';
                        MEM8((uint32_t)last_digit + 1U) = 0U;
                    } else {
                        valid = 0;
                    }
                }
            }
        }
    }

    if (valid) {
        uint32_t cursor = output;
        if (negative) {
            MEM8(cursor) = (uint8_t)'-';
            ++cursor;
        }

        /* Move to the integer/fraction boundary. The scale is signed. */
        if ((int32_t)scale > 0) {
            const uint64_t boundary = (uint64_t)cursor + scale;
            if (boundary > UINT32_MAX ||
                !stack_range((uint32_t)boundary, 1U)) {
                valid = 0;
            } else {
                cursor = (uint32_t)boundary;
            }
        } else {
            if (!spinwin_shift_output_string(cursor, 1U) ||
                !stack_range(cursor, 2U)) {
                valid = 0;
            } else {
                MEM8(cursor) = (uint8_t)'0';
                ++cursor;
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        }

        /* A nonpositive precision returns the integer form unchanged. */
        _flag_a = precision;
        _flag_b = precision;
        _cf = 0U;
        _flag_k = FK_TEST;
        if (valid && (int32_t)precision > 0) {
            if (!spinwin_shift_output_string(cursor, 1U) ||
                !stack_range(cursor, 1U)) {
                valid = 0;
            } else {
                MEM8(cursor) = MEM8(UINT32_C(0x00424FB4));
                ++cursor;
                _flag_a = scale;
                _flag_b = scale;
                _cf = 0U;
                _flag_k = FK_TEST;

                if ((int32_t)scale < 0) {
                    const uint32_t magnitude = 0U - scale;
                    padding = magnitude;
                    if (state == 0 && precision < magnitude)
                        padding = precision;

                    if (!spinwin_shift_output_string(cursor, padding) ||
                        (padding != 0U &&
                         !stack_range(cursor, padding))) {
                        valid = 0;
                    } else if (padding != 0U) {
                        memset(hle_ptr(cursor), (int)'0',
                               (size_t)padding);
                        _flag_a = entry_esp - 20U;
                        _flag_b = 20U;
                        _cf = 0U;
                        _flag_k = FK_ADD;
                    }
                }
            }
        }
    }

    if (!valid) {
        output = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_eax = output;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}


