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
#define VA_STRING_DUP     UINT32_C(0x004101F0)
#define VA_STREAM_WRITE   UINT32_C(0x00414E5C)
#define VA_STREAM_SEEK    UINT32_C(0x00414F66)
#define VA_RESOURCE_CONTEXT_OP UINT32_C(0x00414FF2)
#define VA_RESOURCE_ONE_ARG    UINT32_C(0x00415066)
#define VA_RESOURCE_TWO_ARGS   UINT32_C(0x004150E3)
#define VA_RESOURCE_POINTER_OP UINT32_C(0x00415203)
#define VA_STRING_DUPLICATE    UINT32_C(0x0041C4DC)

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


/*
 * The five following entries are the typed/string readers immediately after
 * 0040FBF0. They deliberately call the original fread-like and string-copy
 * helpers instead of reimplementing their file-descriptor semantics.
 */

static void reader_push_x87_float(float value)
{
#ifdef RECOMP_X87_RING
    fp_push_ring((double)value, 0);
#else
    fp_push_impl(g_st, &g_fp_top, (double)value);
#endif
}

static uint32_t reader_read_stream_bytes(
    uint32_t stream, uint32_t destination, uint32_t byte_count)
{
    const uint32_t args[4] = { destination, byte_count, 1U, stream };
    return reader_call_guest(VA_STREAM_READ, 4, args);
}

static int reader_read_raw_dword(
    uint32_t *position_out, uint32_t *address_out, uint32_t *value_out)
{
    uint32_t position, base, address, next;

    if (!hle_vm_accessible(STREAM_READ_POS, 4U) ||
        !hle_vm_accessible(STREAM_BUFFER, 4U))
        return 0;

    position = MEM32(STREAM_READ_POS);
    base = MEM32(STREAM_BUFFER);
    if (base == 0U || base > UINT32_MAX - position)
        return 0;

    address = base + position;
    if (!hle_vm_accessible(address, 4U))
        return 0;

    *value_out = MEM32(address);
    next = spinwin_resource_advance_position(position, 4U);
    MEM32(STREAM_READ_POS) = next;

    if (position_out) *position_out = position;
    if (address_out) *address_out = address;
    return 1;
}

/* Read one byte through the raw-buffer cursor; AL is loaded from the buffer. */
static int reader_read_raw_byte(uint8_t *byte_out, uint32_t *eax_out)
{
    uint32_t position, base, address, next;
    uint8_t byte;

    if (!hle_vm_accessible(STREAM_READ_POS, 4U) ||
        !hle_vm_accessible(STREAM_BUFFER, 4U))
        return 0;

    position = MEM32(STREAM_READ_POS);
    base = MEM32(STREAM_BUFFER);
    if (base == 0U || base > UINT32_MAX - position)
        return 0;

    address = base + position;
    if (!hle_vm_accessible(address, 1U))
        return 0;

    byte = MEM8(address);
    next = spinwin_resource_advance_position(position, 1U);
    MEM32(STREAM_READ_POS) = next;

    if (byte_out) *byte_out = byte;
    /* The native code reloads EAX with the buffer base before each MOV AL. */
    if (eax_out) *eax_out = spinwin_resource_string_byte_result(base, byte);
    return 1;
}

/*
 * The generic-stream string readers use a one-byte fread into a temporary
 * guest-stack byte, then copy AL to the destination.
 */
static int reader_read_stream_byte(
    uint32_t stream, uint32_t temporary, uint8_t *byte_out,
    uint32_t *eax_out)
{
    uint32_t read_result;

    if (!hle_vm_accessible(temporary, 1U))
        return 0;

    read_result = reader_read_stream_bytes(stream, temporary, 1U);
    if (byte_out) *byte_out = MEM8(temporary);
    if (eax_out)
        *eax_out = spinwin_resource_string_byte_result(
            read_result, MEM8(temporary));
    return 1;
}

/* 0040FC50: read a 32-bit integer; format 1 reverses bytes on file streams. */
void sub_0040FC50(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t value = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FC50));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        uint32_t position = 0U, address = 0U;
        if (reader_read_raw_dword(&position, &address, &value)) {
            g_eax = value;
            g_ecx = address;
            _flag_a = position;
            _flag_b = 4U;
            _cf = (uint32_t)(spinwin_resource_advance_position(position, 4U) < position);
            _flag_k = FK_ADD;
        } else {
            g_eax = 0U;
        }
    } else {
        const uint32_t destination = entry_esp + 4U;
        uint32_t format = 0U;

        if (entry_esp <= UINT32_MAX - 4U &&
            hle_vm_accessible(destination, 4U))
            (void)reader_read_stream_bytes(stream, destination, 4U);

        if (hle_vm_accessible(STREAM_MODE, 4U))
            format = MEM32(STREAM_MODE);
        value = hle_vm_accessible(destination, 4U) ? MEM32(destination) : 0U;

        if (format == 1U) {
            const uint32_t last_byte = (value >> 24) & 0xFFU;
            g_eax = spinwin_resource_dword_after_byte_order(value, 1);
            _flag_a = g_eax - last_byte;
            _flag_b = last_byte;
            _cf = (uint32_t)(g_eax < _flag_a);
            _flag_k = FK_ADD;
        } else {
            g_eax = value;
            _flag_a = format;
            _flag_b = 1U;
            _cf = (uint32_t)(format < 1U);
            _flag_k = FK_CMP;
        }
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FCC0: read a 32-bit IEEE float and push it onto the guest x87 stack. */
void sub_0040FCC0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t bits = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FCC0));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        uint32_t position = 0U, address = 0U;
        if (reader_read_raw_dword(&position, &address, &bits)) {
            g_eax = position;
            g_ecx = address;
            _flag_a = position;
            _flag_b = 4U;
            _cf = (uint32_t)(spinwin_resource_advance_position(position, 4U) < position);
            _flag_k = FK_ADD;
        } else {
            g_eax = 0U;
        }
    } else {
        const uint32_t destination = entry_esp + 4U;
        if (entry_esp <= UINT32_MAX - 4U &&
            hle_vm_accessible(destination, 4U))
            g_eax = reader_read_stream_bytes(stream, destination, 4U);
        if (hle_vm_accessible(destination, 4U))
            bits = MEM32(destination);

        /* The lifted path leaves EAX as fread's item-count result. */
        _flag_a = entry_esp - 0x10U;
        _flag_b = 0x10U;
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    }

    {
        union {
            uint32_t bits;
            float value;
        } converted;
        converted.bits = bits;
        reader_push_x87_float(converted.value);
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FD00: read a 32-bit integer without applying the format-1 byte order. */
void sub_0040FD00(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t value = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FD00));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        uint32_t position = 0U, address = 0U;
        if (reader_read_raw_dword(&position, &address, &value)) {
            g_eax = value;
            g_ecx = address;
            _flag_a = position;
            _flag_b = 4U;
            _cf = (uint32_t)(spinwin_resource_advance_position(position, 4U) < position);
            _flag_k = FK_ADD;
        } else {
            g_eax = 0U;
        }
    } else {
        const uint32_t destination = entry_esp + 4U;
        if (entry_esp <= UINT32_MAX - 4U &&
            hle_vm_accessible(destination, 4U))
            (void)reader_read_stream_bytes(stream, destination, 4U);
        g_eax = hle_vm_accessible(destination, 4U) ? MEM32(destination) : 0U;

        _flag_a = entry_esp - 0x10U;
        _flag_b = 0x10U;
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * 0040FD40: consume a NUL-terminated string and pass it to 004101F0.
 * The original allocates a 0x204-byte frame. The raw path uses a 0x200-byte
 * local buffer; the generic path uses a 0x100-byte local buffer and a nearby
 * one-byte fread temporary. The string-copy helper's allocated pointer is
 * returned in EAX by this wrapper.
 */
void sub_0040FD40(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const int raw_stream = (stream == RAW_STREAM_TAG);
    const uint32_t buffer_size = raw_stream ? 0x200U : 0x100U;
    const uint32_t buffer = entry_esp - (raw_stream ? 0x200U : 0x100U);
    const uint32_t temporary = entry_esp - 0x201U;
    uint32_t length = 0U;
    uint32_t helper_result = 0U;
    uint8_t byte = 0U;
    uint32_t read_eax = 0U;
    int terminated = 0;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FD40));
    mach_enter();

    g_edi = stream;

    if (entry_esp >= 0x201U &&
        hle_vm_accessible(buffer, buffer_size) &&
        (raw_stream || hle_vm_accessible(temporary, 1U))) {
        while (length < buffer_size) {
            const int ok = raw_stream
                ? reader_read_raw_byte(&byte, &read_eax)
                : reader_read_stream_byte(stream, temporary, &byte, &read_eax);
            if (!ok)
                break;

            MEM8(buffer + length) = byte;
            ++length;
            if (byte == 0U) {
                terminated = 1;
                break;
            }
        }
    }

    if (terminated) {
        const uint32_t args[1] = { buffer };
        helper_result = reader_call_guest(VA_STRING_DUP, 1, args);
    }

    g_eax = helper_result;
    g_esi = saved_esi;
    g_edi = saved_edi;

    /* Native epilogue: POP EDI, POP ESI, ADD ESP, 0x204, RET. */
    _flag_a = entry_esp - 0x204U;
    _flag_b = 0x204U;
    _cf = (uint32_t)(entry_esp < _flag_a);
    _flag_k = FK_ADD;
    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/*
 * 0040FE00: copy a NUL-terminated string from a stream to caller storage.
 * There is no length parameter in the original ABI; the one-megabyte guard
 * only prevents a corrupt unterminated resource from trapping the HLE loop.
 */
void sub_0040FE00(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    const uint32_t destination = reader_stack_argument(entry_esp, 1U);
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    const int raw_stream = (stream == RAW_STREAM_TAG);
    const uint32_t temporary = entry_esp + 4U;
    uint32_t output = destination;
    uint32_t read_eax = 0U;
    uint32_t copied = 0U;
    uint8_t byte = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FE00));
    mach_enter();

    g_edi = stream;
    g_ecx = destination;

    while (copied < UINT32_C(0x00100000) &&
           hle_vm_accessible(output, 1U)) {
        const int ok = raw_stream
            ? reader_read_raw_byte(&byte, &read_eax)
            : reader_read_stream_byte(stream, temporary, &byte, &read_eax);
        if (!ok)
            break;

        MEM8(output) = byte;
        ++output;
        ++copied;
        g_eax = read_eax;
        g_esi = output;

        _flag_a = (uint32_t)byte << 24;
        _flag_b = _flag_a;
        _cf = 0U;
        _flag_k = FK_NARROW(FK_TEST, 24);
        if (byte == 0U)
            break;
    }

    g_esi = saved_esi;
    g_edi = saved_edi;
    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* New pure helpers used by the typed and string readers above. */
uint32_t spinwin_resource_dword_after_byte_order(
    uint32_t value, int reverse_bytes)
{
    if (!reverse_bytes) return value;
    return ((value & UINT32_C(0x000000FF)) << 24) |
           ((value & UINT32_C(0x0000FF00)) << 8)  |
           ((value & UINT32_C(0x00FF0000)) >> 8)  |
           ((value & UINT32_C(0xFF000000)) >> 24);
}

uint32_t spinwin_resource_advance_position(
    uint32_t position, uint32_t byte_count)
{
    return position + byte_count;
}

uint32_t spinwin_resource_string_byte_result(
    uint32_t eax_before, uint8_t byte)
{
    return (eax_before & UINT32_C(0xFFFFFF00)) | (uint32_t)byte;
}


/*
 * Byte/block readers and dword writers (0040FE90–00410010).
 */

static void reader_ensure_raw_capacity(uint32_t requested)
{
    uint32_t offset = 0U;
    uint32_t capacity = 0U;

    if (hle_vm_accessible(STREAM_READ_POS, 4U))
        offset = MEM32(STREAM_READ_POS);
    if (hle_vm_accessible(STREAM_CAPACITY, 4U))
        capacity = MEM32(STREAM_CAPACITY);

    if (spinwin_resource_buffer_needs_growth(offset, requested, capacity)) {
        const uint32_t new_capacity =
            spinwin_resource_buffer_next_capacity(capacity, requested);
        const uint32_t old_handle =
            hle_vm_accessible(STREAM_HANDLE, 4U) ? MEM32(STREAM_HANDLE) : 0U;
        const uint32_t args[2] = { old_handle, new_capacity };
        uint32_t new_handle;

        if (hle_vm_accessible(STREAM_CAPACITY, 4U))
            MEM32(STREAM_CAPACITY) = new_capacity;
        new_handle = reader_call_guest(VA_BUFFER_GROW, 2, args);
        if (hle_vm_accessible(STREAM_HANDLE, 4U))
            MEM32(STREAM_HANDLE) = new_handle;
        g_eax = new_handle;
    }
}

static uint32_t reader_write_raw_dword(uint32_t value)
{
    uint32_t position, base, address, next;

    reader_ensure_raw_capacity(4U);
    position = hle_vm_accessible(STREAM_READ_POS, 4U)
        ? MEM32(STREAM_READ_POS) : 0U;
    base = hle_vm_accessible(STREAM_HANDLE, 4U)
        ? MEM32(STREAM_HANDLE) : 0U;

    if (base == 0U || base > UINT32_MAX - position)
        return position;

    address = base + position;
    if (!hle_vm_accessible(address, 4U))
        return position;

    next = spinwin_resource_advance_position(position, 4U);
    MEM32(address) = value;
    if (hle_vm_accessible(STREAM_READ_POS, 4U))
        MEM32(STREAM_READ_POS) = next;

    g_ecx = address;
    g_edx = value;
    g_eax = next;
    return next;
}

/* 0040FE90: read count bytes into destination. */
void sub_0040FE90(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    const uint32_t destination = reader_stack_argument(entry_esp, 1U);
    const uint32_t count = reader_stack_argument(entry_esp, 2U);
    const uint32_t saved_esi = g_esi;
    uint32_t copied = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FE90));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        if (count == 0U) {
            /* The native zero-count branch returns with EAX still equal to tag. */
            g_eax = stream;
        } else {
            uint32_t base = hle_vm_accessible(STREAM_BUFFER, 4U)
                ? MEM32(STREAM_BUFFER) : 0U;
            uint32_t position = hle_vm_accessible(STREAM_READ_POS, 4U)
                ? MEM32(STREAM_READ_POS) : 0U;
            uint32_t output = destination;

            while (copied < count &&
                   base <= UINT32_MAX - position &&
                   hle_vm_accessible(base + position, 1U) &&
                   output <= UINT32_MAX - copied &&
                   hle_vm_accessible(output, 1U)) {
                const uint8_t byte = MEM8(base + position);
                MEM8(output) = byte;
                ++output;
                ++position;
                ++copied;
                g_eax = output;
                g_ecx = count - copied;
                g_edx = base;
                _flag_a = position - 1U;
                _flag_b = 1U;
                _cf = (uint32_t)(position == 0U);
                _flag_k = FK_INC;
            }

            if (hle_vm_accessible(STREAM_READ_POS, 4U))
                MEM32(STREAM_READ_POS) = position;
            g_eax = output;
            g_esi = saved_esi;
        }
    } else {
        g_eax = reader_read_stream_bytes(stream, destination, count);
        _flag_a = entry_esp - 0x10U;
        _flag_b = 0x10U;
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    }

    g_esi = saved_esi;
    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FEF0: read one byte, preserving EAX's upper 24 bits. */
void sub_0040FEF0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t value = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FEF0));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        const uint32_t position =
            hle_vm_accessible(STREAM_READ_POS, 4U) ? MEM32(STREAM_READ_POS) : 0U;
        const uint32_t base =
            hle_vm_accessible(STREAM_BUFFER, 4U) ? MEM32(STREAM_BUFFER) : 0U;
        uint8_t byte = 0U;

        if (base != 0U && base <= UINT32_MAX - position &&
            hle_vm_accessible(base + position, 1U))
            byte = MEM8(base + position);

        value = spinwin_resource_advance_position(position, 1U);
        if (hle_vm_accessible(STREAM_READ_POS, 4U))
            MEM32(STREAM_READ_POS) = value;
        g_ecx = base + position;
        _flag_a = position;
        _flag_b = 1U;
        _cf = (uint32_t)(value < position);
        _flag_k = FK_INC;
        g_eax = spinwin_resource_string_byte_result(value, byte);
    } else {
        const uint32_t destination = entry_esp + 4U;
        const uint32_t read_result =
            reader_read_stream_bytes(stream, destination, 1U);
        const uint8_t byte = hle_vm_accessible(destination, 1U)
            ? MEM8(destination) : 0U;
        g_eax = spinwin_resource_string_byte_result(read_result, byte);
        _flag_a = entry_esp - 0x10U;
        _flag_b = 0x10U;
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FF30: read a word; format 1 swaps the two bytes for generic streams. */
void sub_0040FF30(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t value = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FF30));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        const uint32_t position =
            hle_vm_accessible(STREAM_READ_POS, 4U) ? MEM32(STREAM_READ_POS) : 0U;
        const uint32_t base =
            hle_vm_accessible(STREAM_BUFFER, 4U) ? MEM32(STREAM_BUFFER) : 0U;
        uint16_t word = 0U;
        const uint32_t next = spinwin_resource_advance_position(position, 2U);

        if (base != 0U && base <= UINT32_MAX - position &&
            hle_vm_accessible(base + position, 2U))
            word = MEM16(base + position);
        if (hle_vm_accessible(STREAM_READ_POS, 4U))
            MEM32(STREAM_READ_POS) = next;

        g_ecx = base + position;
        g_eax = spinwin_resource_raw_word_result(next, word);
        _flag_a = position;
        _flag_b = 2U;
        _cf = (uint32_t)(next < position);
        _flag_k = FK_ADD;
    } else {
        const uint32_t destination = entry_esp + 4U;
        const uint32_t read_result =
            reader_read_stream_bytes(stream, destination, 2U);
        (void)read_result;
        value = hle_vm_accessible(destination, 4U) ? MEM32(destination) : 0U;

        if (hle_vm_accessible(STREAM_MODE, 4U) &&
            MEM32(STREAM_MODE) == 1U)
            g_eax = spinwin_resource_stream_word_result(value, 1);
        else
            g_eax = value;

        _flag_a = entry_esp - 0x10U;
        _flag_b = 0x10U;
        _cf = (uint32_t)(entry_esp < _flag_a);
        _flag_k = FK_ADD;
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 0040FF90: write a dword; format 1 reverses generic-stream byte order. */
void sub_0040FF90(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    const uint32_t value = reader_stack_argument(entry_esp, 1U);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x0040FF90));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        const uint32_t position =
            hle_vm_accessible(STREAM_READ_POS, 4U) ? MEM32(STREAM_READ_POS) : 0U;
        (void)reader_write_raw_dword(value);
        _flag_a = position;
        _flag_b = 4U;
        _cf = (uint32_t)(spinwin_resource_advance_position(position, 4U) < position);
        _flag_k = FK_ADD;
    } else {
        uint32_t output_value = value;
        const uint32_t format =
            hle_vm_accessible(STREAM_MODE, 4U) ? MEM32(STREAM_MODE) : 0U;

        if (format == 1U) {
            output_value = spinwin_resource_dword_after_byte_order(value, 1);
            if (hle_vm_accessible(entry_esp + 8U, 4U))
                MEM32(entry_esp + 8U) = output_value;
            _flag_a = output_value;
            _flag_b = value;
            _cf = 0U;
            _flag_k = FK_CMP;
        }
        {
            const uint32_t args[4] = { entry_esp + 8U, 4U, 1U, stream };
            g_eax = reader_call_guest(VA_STREAM_WRITE, 4, args);
        }
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 00410010: write a dword without applying the format-1 byte reversal. */
void sub_00410010(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    const uint32_t value = reader_stack_argument(entry_esp, 1U);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00410010));
    mach_enter();

    if (stream == RAW_STREAM_TAG) {
        const uint32_t position =
            hle_vm_accessible(STREAM_READ_POS, 4U) ? MEM32(STREAM_READ_POS) : 0U;
        (void)reader_write_raw_dword(value);
        _flag_a = position;
        _flag_b = 4U;
        _cf = (uint32_t)(spinwin_resource_advance_position(position, 4U) < position);
        _flag_k = FK_ADD;
    } else {
        const uint32_t args[4] = { entry_esp + 8U, 4U, 1U, stream };
        g_eax = reader_call_guest(VA_STREAM_WRITE, 4, args);
    }

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* Pure arithmetic helpers shared by the HLE entries and their selftests. */
uint32_t spinwin_resource_stream_word_result(uint32_t value, int swap_bytes)
{
    if (!swap_bytes) return value;
    return ((value & UINT32_C(0x000000FF)) << 8) |
           ((value & UINT32_C(0x0000FF00)) >> 8);
}


/*
 * NUL-terminated string writer and relative cursor skips (00410060–00410170).
 */

/* 00410060: write a NUL-terminated string, including its final zero byte. */
void sub_00410060(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t source = reader_stack_argument(entry_esp, 1U);
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t written = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    int terminated = 0;

    RECOMP_ENTER(UINT32_C(0x00410060));
    mach_enter();

    g_edi = stream;
    g_esi = source;

    if (stream == RAW_STREAM_TAG) {
        uint32_t handle = hle_vm_accessible(STREAM_HANDLE, 4U)
            ? MEM32(STREAM_HANDLE) : 0U;
        uint32_t position = hle_vm_accessible(STREAM_READ_POS, 4U)
            ? MEM32(STREAM_READ_POS) : 0U;

        while (written < UINT32_C(0x00100000) &&
               hle_vm_accessible(source, 1U)) {
            const uint8_t byte = MEM8(source);
            uint32_t address;

            if (handle == 0U || handle > UINT32_MAX - position)
                break;
            address = handle + position;
            if (!hle_vm_accessible(address, 1U))
                break;

            if (byte == 0U) {
                MEM8(address) = 0U;
                position = spinwin_resource_advance_position(position, 1U);
                if (hle_vm_accessible(STREAM_READ_POS, 4U))
                    MEM32(STREAM_READ_POS) = position;
                ++written;
                terminated = 1;
                g_eax = position;
                _flag_a = position - 1U;
                _flag_b = 1U;
                _flag_k = FK_INC;
                break;
            }

            MEM8(address) = byte;
            position = spinwin_resource_advance_position(position, 1U);
            if (hle_vm_accessible(STREAM_READ_POS, 4U))
                MEM32(STREAM_READ_POS) = position;
            ++source;
            ++written;
            g_esi = source;
            g_ecx = position;
            g_edx = handle;
        }

        if (!terminated) {
            /* Do not synthesize a terminator if source or destination faults. */
            g_eax = position;
        }
    } else {
        while (written < UINT32_C(0x00100000) &&
               hle_vm_accessible(source, 1U)) {
            const uint8_t byte = MEM8(source);
            const uint32_t args[4] = { source, 1U, 1U, stream };

            /* The native wrapper calls fwrite once for each byte, then once
             * more for the terminating zero. */
            g_eax = reader_call_guest(VA_STREAM_WRITE, 4, args);
            ++written;
            ++source;
            g_esi = source;
            if (byte == 0U) {
                terminated = 1;
                break;
            }
        }
        if (written != 0U) {
            /* Final fwrite is followed by ADD ESP, 0x10 in the lifted code. */
            _flag_a = entry_esp - 0x10U;
            _flag_b = 0x10U;
            _cf = (uint32_t)((_flag_a + 0x10U) < _flag_a);
            _flag_k = FK_ADD;
        }
    }

    (void)terminated;
    g_esi = saved_esi;
    g_edi = saved_edi;
    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* Shared implementation for the four relative-skip wrappers below. */
static void reader_skip_relative(
    uint32_t stream, uint32_t byte_count, uint32_t entry_esp,
    uint32_t *flag_a, uint32_t *flag_b, uint32_t *carry, uint32_t *flag_kind)
{
    if (stream == RAW_STREAM_TAG) {
        const uint32_t position =
            hle_vm_accessible(STREAM_READ_POS, 4U)
                ? MEM32(STREAM_READ_POS) : 0U;
        const uint32_t next =
            spinwin_resource_advance_position(position, byte_count);

        if (hle_vm_accessible(STREAM_READ_POS, 4U))
            MEM32(STREAM_READ_POS) = next;

        /* The raw path changes only the global cursor; EAX remains stream. */
        g_eax = stream;
        *flag_a = position;
        *flag_b = byte_count;
        if (byte_count == 1U) {
            /* INC preserves the incoming carry flag. */
            *flag_kind = FK_INC;
        } else {
            *carry = (uint32_t)(next < position);
            *flag_kind = FK_ADD;
        }
    } else {
        /* 00414F66 is the original stream seek/position helper.
         * Its third argument is 1 (relative to the current position). */
        const uint32_t args[3] = { stream, byte_count, 1U };
        const uint32_t before_cleanup = entry_esp - 0x0CU;
        g_eax = reader_call_guest(VA_STREAM_SEEK, 3, args);

        /* The native wrapper's final instruction is ADD ESP, 0xC. */
        *flag_a = before_cleanup;
        *flag_b = 0x0CU;
        *carry = (uint32_t)((before_cleanup + 0x0CU) < before_cleanup);
        *flag_kind = FK_ADD;
    }
}

/* 004100F0: skip one byte. */
void sub_004100F0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004100F0));
    mach_enter();

    reader_skip_relative(stream, 1U, entry_esp, &_flag_a, &_flag_b, &_cf, &_flag_k);

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 00410110: skip two bytes. */
void sub_00410110(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00410110));
    mach_enter();

    reader_skip_relative(stream, 2U, entry_esp, &_flag_a, &_flag_b, &_cf, &_flag_k);

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 00410140: skip four bytes. */
void sub_00410140(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00410140));
    mach_enter();

    reader_skip_relative(stream, 4U, entry_esp, &_flag_a, &_flag_b, &_cf, &_flag_k);

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 00410170: skip the caller-supplied number of bytes. */
void sub_00410170(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t stream = reader_stack_argument(entry_esp, 0U);
    const uint32_t byte_count = reader_stack_argument(entry_esp, 1U);
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00410170));
    mach_enter();

    reader_skip_relative(stream, byte_count, entry_esp, &_flag_a, &_flag_b, &_cf, &_flag_k);

    if (entry_esp <= UINT32_MAX - 4U)
        g_esp = entry_esp + 4U;
    mach_leave();
    RECOMP_FLAGS_OUT();
}


/*
 * Thin resource-manager and string-allocation entry points. Their PE bodies
 * are wrapper calls; the helper algorithms remain in the original lifted
 * helper routines and are invoked with the same cdecl argument order.
 */

/* 004101A0: call the resource operation with its global manager context. */
void sub_004101A0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t resource = reader_stack_argument(entry_esp, 0U);
    const uint32_t args[1] = { resource };
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004101A0));
    mach_enter();

    g_eax = reader_call_guest(VA_RESOURCE_CONTEXT_OP, 1, args);

    /* The lifted wrapper removes its one internal stack argument. */
    _flag_a = entry_esp - 4U;
    _flag_b = 4U;
    _cf = (uint32_t)((_flag_a + 4U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = spinwin_resource_cdecl_return_stack(entry_esp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 004101B0: invoke the manager helper with (resource, 1). */
void sub_004101B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t resource = reader_stack_argument(entry_esp, 0U);
    const uint32_t args[2] = { resource, 1U };
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004101B0));
    mach_enter();

    g_eax = reader_call_guest(VA_RESOURCE_ONE_ARG, 2, args);

    /* The original wrapper performs ADD ESP, 8 before RET. */
    _flag_a = entry_esp - 8U;
    _flag_b = 8U;
    _cf = (uint32_t)((_flag_a + 8U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = spinwin_resource_cdecl_return_stack(entry_esp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 004101C0: forward (first_argument, second_argument) unchanged. */
void sub_004101C0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t first = reader_stack_argument(entry_esp, 0U);
    const uint32_t second = reader_stack_argument(entry_esp, 1U);
    const uint32_t args[2] = { first, second };
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004101C0));
    mach_enter();

    g_eax = reader_call_guest(VA_RESOURCE_TWO_ARGS, 2, args);

    _flag_a = entry_esp - 8U;
    _flag_b = 8U;
    _cf = (uint32_t)((_flag_a + 8U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = spinwin_resource_cdecl_return_stack(entry_esp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 004101E0: forward the pointer and restore it into ECX after the call. */
void sub_004101E0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t resource = reader_stack_argument(entry_esp, 0U);
    const uint32_t args[1] = { resource };
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004101E0));
    mach_enter();

    g_eax = reader_call_guest(VA_RESOURCE_POINTER_OP, 1, args);
    RECOMP_FLAGS_IN();

    /* Native epilogue POP ECX restores the pushed resource pointer. */
    g_ecx = resource;
    g_esp = spinwin_resource_cdecl_return_stack(entry_esp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* 004101F0: duplicate a string through the original allocator/copy helper. */
void sub_004101F0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t string = reader_stack_argument(entry_esp, 0U);
    const uint32_t args[1] = { string };
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004101F0));
    mach_enter();

    g_eax = reader_call_guest(VA_STRING_DUPLICATE, 1, args);

    _flag_a = entry_esp - 4U;
    _flag_b = 4U;
    _cf = (uint32_t)((_flag_a + 4U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = spinwin_resource_cdecl_return_stack(entry_esp);

    mach_leave();
    RECOMP_FLAGS_OUT();
}

/* Cdecl RET consumes only the return address; arguments remain caller-owned. */
uint32_t spinwin_resource_cdecl_return_stack(uint32_t entry_esp)
{
    return entry_esp + 4U;
}
