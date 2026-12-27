/*
 * Spin & Win sub_0040FB60 / FB80 / FBB0 / FBF0.
 *
 * The immediately preceding 0040FAED block is the WinMain frame/update
 * continuation and is already represented by spinwin_run_message_loop() in
 * spinwin_window_entry.c.  It is not a second standalone ABI routine.
 *
 * FB60 opens a file using a path and mode string, while recording the reader
 * format flag.  FB80 releases either the active raw stream (the 0x00101010
 * sentinel) or an ordinary stream descriptor.  FBB0 extends the shared read
 * buffer when fewer than eight spare bytes remain.  FBF0 reads a 16-bit
 * quantity from either the raw buffer or a generic stream descriptor.
 */
#include "win32hle.h"
#include "spinwin_resource_reader_entry.h"

#include <stdint.h>

#define STREAM_MODE       UINT32_C(0x008ED57C)
#define STREAM_HANDLE     UINT32_C(0x008ED578)
#define STREAM_READ_POS   UINT32_C(0x008ED594)
#define STREAM_BUFFER     UINT32_C(0x008ED574)
#define STREAM_CAPACITY   UINT32_C(0x008ED598)
#define RAW_STREAM_TAG    UINT32_C(0x00101010)

#define VA_STREAM_OPEN    UINT32_C(0x004147CB)
#define VA_STREAM_RELEASE UINT32_C(0x00414755)
#define VA_BUFFER_GROW    UINT32_C(0x004101C0)
#define VA_STREAM_CLOSE   UINT32_C(0x004101E0)
#define VA_STREAM_READ    UINT32_C(0x00414D74)

static uint32_t reader_stack_argument(uint32_t entry_esp, uint32_t index)
{
    const uint32_t offset = 4U + index * 4U;
    if (entry_esp > UINT32_MAX - offset ||
        !hle_vm_accessible(entry_esp + offset, 4U))
        return 0U;
    return MEM32(entry_esp + offset);
}

static uint32_t reader_call_guest(
    uint32_t target, int argc, const uint32_t *argv)
{
    return target ? hle_call_guest(target, argc, argv) : 0U;
}

/* 0040FB60: open (path, mode), remembering the third argument as stream mode. */
void sub_0040FB60(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t path = 0U, mode = 0U, format = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FB60));
    mach_enter();

    path = reader_stack_argument(entry_esp, 0U);
    mode = reader_stack_argument(entry_esp, 1U);
    format = reader_stack_argument(entry_esp, 2U);

    g_ecx = mode;
    g_edx = path;
    if (hle_vm_accessible(STREAM_MODE, 4U))
        MEM32(STREAM_MODE) = format;

    {
        const uint32_t args[2] = { path, mode };
        g_eax = reader_call_guest(VA_STREAM_OPEN, 2, args);
    }

    /* The original caller removes two pushed arguments after this routine. */
    _flag_a = entry_esp - 8U;
    _flag_b = 8U;
    _cf = (uint32_t)((_flag_a + 8U) < _flag_a);
    _flag_k = FK_ADD;
    if (entry_esp <= UINT32_MAX - 4U) g_esp = entry_esp + 4U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FB80: dispose a generic descriptor, or close the active raw stream. */
void sub_0040FB80(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t descriptor = reader_stack_argument(entry_esp, 0U);
    uint32_t _cf = 0U, _flag_a = descriptor, _flag_b = RAW_STREAM_TAG;
    uint32_t _flag_k = FK_CMP;

    RECOMP_ENTER(UINT32_C(0x0040FB80));
    mach_enter();

    if (descriptor == RAW_STREAM_TAG) {
        uint32_t handle = 0U;
        if (hle_vm_accessible(STREAM_HANDLE, 4U))
            handle = MEM32(STREAM_HANDLE);

        g_eax = handle;
        if (handle != 0U) {
            const uint32_t args[1] = { handle };
            g_eax = reader_call_guest(VA_STREAM_CLOSE, 1, args);
            if (hle_vm_accessible(STREAM_HANDLE, 4U))
                MEM32(STREAM_HANDLE) = 0U;

            /* The original ends this branch with AND [STREAM_HANDLE], 0. */
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        } else {
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        const uint32_t args[1] = { descriptor };
        g_eax = reader_call_guest(VA_STREAM_RELEASE, 1, args);

        /* sub_00414755 finishes by clearing the descriptor's flags field. */
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    if (entry_esp <= UINT32_MAX - 4U) g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * 0040FBB0: reserve extra backing storage for a read.  The eight-byte margin
 * is intentional; when crossed, the requested size plus 0x4000 is added to
 * the current capacity before the grow helper is called.
 */
void sub_0040FBB0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t requested = reader_stack_argument(entry_esp, 0U);
    const uint32_t saved_esi = g_esi;
    uint32_t offset = 0U, capacity = 0U, end = 0U, limit = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FBB0));
    mach_enter();

    if (hle_vm_accessible(STREAM_READ_POS, 4U))
        offset = MEM32(STREAM_READ_POS);
    if (hle_vm_accessible(STREAM_CAPACITY, 4U))
        capacity = MEM32(STREAM_CAPACITY);

    end = offset + requested;
    limit = capacity - 8U;
    g_eax = requested;
    g_ecx = capacity;
    g_edx = end;

    if (spinwin_resource_buffer_needs_growth(offset, requested, capacity)) {
        const uint32_t new_capacity =
            spinwin_resource_buffer_next_capacity(capacity, requested);
        const uint32_t old_handle =
            hle_vm_accessible(STREAM_HANDLE, 4U) ? MEM32(STREAM_HANDLE) : 0U;
        const uint32_t args[2] = { old_handle, new_capacity };

        if (hle_vm_accessible(STREAM_CAPACITY, 4U))
            MEM32(STREAM_CAPACITY) = new_capacity;

        g_eax = reader_call_guest(VA_BUFFER_GROW, 2, args);
        if (hle_vm_accessible(STREAM_HANDLE, 4U))
            MEM32(STREAM_HANDLE) = g_eax;

        _flag_a = entry_esp - 8U;
        _flag_b = 8U;
        _cf = (uint32_t)((_flag_a + 8U) < _flag_a);
        _flag_k = FK_ADD;
    } else {
        /* Preserve the original signed JLE comparison operands. */
        _flag_a = end;
        _flag_b = limit;
        _cf = (uint32_t)(end < limit);
        _flag_k = FK_CMP;
    }

    g_esi = saved_esi;
    if (entry_esp <= UINT32_MAX - 4U) g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FBF0: read one 16-bit value from the raw buffer or a stream descriptor. */
void sub_0040FBF0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FBF0));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        const uint32_t offset =
            hle_vm_accessible(STREAM_READ_POS, 4U) ? MEM32(STREAM_READ_POS) : 0U;
        const uint32_t base =
            hle_vm_accessible(STREAM_BUFFER, 4U) ? MEM32(STREAM_BUFFER) : 0U;
        const uint32_t next = offset + 2U;
        uint16_t word = 0U;

        if (base != 0U && base <= UINT32_MAX - offset &&
            hle_vm_accessible(base + offset, 2U))
            word = MEM16(base + offset);

        if (hle_vm_accessible(STREAM_READ_POS, 4U))
            MEM32(STREAM_READ_POS) = next;

        /* MOV AX, [ECX] replaces only EAX's low 16 bits. */
        g_eax = spinwin_resource_raw_word_result(next, word);
        g_ecx = base + offset;
        _flag_a = offset;
        _flag_b = 2U;
        _cf = (uint32_t)(next < offset);
        _flag_k = FK_ADD;
    } else {
        if (entry_esp <= UINT32_MAX - 4U &&
            hle_vm_accessible(entry_esp + 4U, 4U)) {
            const uint32_t args[4] = {
                entry_esp + 4U, 2U, 1U, stream
            };
            (void)reader_call_guest(VA_STREAM_READ, 4, args);
        }

        /* The read helper writes its two-byte result into the argument slot. */
        {
            const uint32_t value =
                entry_esp <= UINT32_MAX - 4U &&
                hle_vm_accessible(entry_esp + 4U, 4U)
                    ? MEM32(entry_esp + 4U) : 0U;
            const uint32_t format =
                hle_vm_accessible(STREAM_MODE, 4U) ? MEM32(STREAM_MODE) : 0U;

            g_eax = value;
            if (format == 1U) {
                const uint32_t high_byte = (value >> 8) & 0xFFU;
                const uint32_t shifted = value << 8;
                g_ecx = high_byte;
                g_eax = spinwin_resource_word_after_byte_order(value, 1);

                _flag_a = shifted;
                _flag_b = high_byte;
                _cf = (uint32_t)(g_eax < shifted);
                _flag_k = FK_ADD;
            } else {
                _flag_a = format;
                _flag_b = 1U;
                _cf = (uint32_t)(format < 1U);
                _flag_k = FK_CMP;
            }
        }
    }

    if (entry_esp <= UINT32_MAX - 4U) g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* Keep the arithmetic independently testable without a guest VM. */
int spinwin_resource_buffer_needs_growth(
    uint32_t read_offset, uint32_t requested_bytes, uint32_t capacity)
{
    const uint32_t requested_end = read_offset + requested_bytes;
    const uint32_t last_safe_position = capacity - 8U;
    return (int32_t)requested_end > (int32_t)last_safe_position;
}

uint32_t spinwin_resource_buffer_next_capacity(
    uint32_t capacity, uint32_t requested_bytes)
{
    return capacity + requested_bytes + UINT32_C(0x4000);
}

uint32_t spinwin_resource_word_after_byte_order(
    uint32_t value, int swap_bytes)
{
    if (!swap_bytes) return value;
    return (value << 8) + ((value >> 8) & 0xFFU);
}

uint32_t spinwin_resource_raw_word_result(
    uint32_t position_after_read, uint16_t word)
{
    return (position_after_read & UINT32_C(0xFFFF0000)) | (uint32_t)word;
}
