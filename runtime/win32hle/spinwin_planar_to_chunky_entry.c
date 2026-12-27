/*
 * Live replacement for SpinWin.exe sub_00411110.
 * The PE calls sub_004101A0 for the original guest-heap destination, then
 * turns the supplied planar bytes into chunky palette-index pixels.
 */
#include "win32hle.h"
#include "spinwin_planar_to_chunky.h"

#include <stdint.h>

#define SPINWIN_PLANAR_ALLOCATOR UINT32_C(0x004101A0)

static int guest_range(uint32_t address, size_t size)
{
    if (address == 0U || size == 0U || size > UINT32_MAX ||
        (uint64_t)address + (uint64_t)size > (uint64_t)UINT32_MAX + 1U)
        return 0;
    return hle_vm_accessible(address, (uint32_t)size);
}

void sub_00411110(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t source = 0U;
    uint32_t plane_count = 0U;
    uint32_t width = 0U;
    uint32_t height = 0U;
    uint32_t destination = 0U;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00411110));
    mach_enter();

    /* The PE uses arguments 2, 3, 5 and 6; args 1 and 4 are ignored. */
    if (entry_esp <= UINT32_MAX - 0x1CU &&
        hle_vm_accessible(entry_esp, 0x1CU)) {
        source = MEM32(entry_esp + 0x08U);
        plane_count = MEM32(entry_esp + 0x0CU);
        width = MEM32(entry_esp + 0x14U);
        height = MEM32(entry_esp + 0x18U);

        size_t source_size = 0U;
        size_t destination_size = 0U;
        size_t bytes_per_pixel = 0U;

        if (source != 0U && (int32_t)width > 0 &&
            (int32_t)height > 0 && (int32_t)plane_count > 0 &&
            spinwin_planar_to_chunky_sizes(
                width, height, plane_count, &source_size,
                &destination_size, &bytes_per_pixel) &&
            guest_range(source, source_size) &&
            destination_size <= UINT32_MAX) {
            const uint32_t allocation_size = (uint32_t)destination_size;
            destination = hle_call_guest(
                SPINWIN_PLANAR_ALLOCATOR, 1, &allocation_size);

            if (guest_range(destination, destination_size)) {
                (void)spinwin_planar_to_chunky(
                    (uint8_t *)hle_ptr(destination), destination_size,
                    (const uint8_t *)hle_ptr(source), source_size,
                    width, height, plane_count);
            } else {
                destination = 0U;
            }
        }
    }

    g_eax = destination;
    mach_leave();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;

    /* The original epilogue is POP EDI/ESI/EBP/EBX; ADD ESP, 0x50; RET. */
    _flag_a = entry_esp - 0x50U;
    _flag_b = 0x50U;
    _cf = (uint32_t)((_flag_a + 0x50U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
