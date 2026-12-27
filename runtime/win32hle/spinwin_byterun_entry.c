/*
 * Live replacement for SpinWin.exe sub_004113C0.
 *
 * The PE passes (destination, compressed source, output byte count). Its
 * decoder has no compressed-input-length argument, so guest bytes are checked
 * one at a time against the live guest mapping as packets are consumed.
 */
#include "win32hle.h"
#include "spinwin_byterun.h"

#include <stdint.h>

#define SPINWIN_BYTERUN_FINAL_PACKET_GUARD 128U

typedef struct SpinWinGuestByteSource {
    uint32_t address;
} SpinWinGuestByteSource;

static int spinwin_guest_read_byte(void *context,
                                   size_t offset,
                                   uint8_t *value)
{
    const SpinWinGuestByteSource *source =
        (const SpinWinGuestByteSource *)context;
    uint32_t address;

    if (source == NULL || value == NULL || offset > UINT32_MAX ||
        source->address > UINT32_MAX - (uint32_t)offset) {
        return 0;
    }
    address = source->address + (uint32_t)offset;
    if (!hle_vm_accessible(address, 1U)) {
        return 0;
    }

    *value = *(const uint8_t *)hle_ptr(address);
    return 1;
}

static int spinwin_guest_range(uint32_t address, size_t size)
{
    if (address == 0U || size == 0U || size > UINT32_MAX ||
        (uint64_t)address + (uint64_t)size > UINT64_C(0x100000000)) {
        return 0;
    }
    return hle_vm_accessible(address, (uint32_t)size);
}

void sub_004113C0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t destination = 0U;
    uint32_t source = 0U;
    uint32_t output_size = 0U;
    size_t source_consumed = 0U;
    uint32_t result = 0U;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004113C0));
    mach_enter();

    if ((uint64_t)entry_esp + 16U <= UINT64_C(0x100000000) &&
        hle_vm_accessible(entry_esp, 16U)) {
        destination = MEM32(entry_esp + 4U);
        source = MEM32(entry_esp + 8U);
        output_size = MEM32(entry_esp + 12U);

        if (output_size == 0U) {
            /* The original returns zero without reading the source. */
            result = 0U;
        } else if (output_size <= UINT32_MAX -
                                      SPINWIN_BYTERUN_FINAL_PACKET_GUARD) {
            const size_t destination_capacity =
                (size_t)output_size + SPINWIN_BYTERUN_FINAL_PACKET_GUARD;

            if (spinwin_guest_range(destination, destination_capacity)) {
                const SpinWinGuestByteSource guest_source = {source};

                (void)spinwin_byterun_decode(
                    (uint8_t *)hle_ptr(destination),
                    destination_capacity, output_size,
                    spinwin_guest_read_byte, (void *)&guest_source,
                    &source_consumed);
            }
        }
    }

    if (source_consumed <= UINT32_MAX) {
        result = (uint32_t)source_consumed;
    }
    g_eax = result;
    mach_leave();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;

    /* The PE returns with SUB EAX, EBP; POP EDI; POP EBP; RET. */
    _flag_a = source + result;
    _flag_b = source;
    _cf = (uint32_t)(_flag_a < _flag_b);
    _flag_k = FK_CMP;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
