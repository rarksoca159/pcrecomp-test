#include "win32hle.h"
#include "spinwin_rgb555_dither.h"
#include <stdint.h>

static int guest_pixel_buffer_range_565(uint32_t address, uint32_t pitch,
                                        uint32_t width, uint32_t height,
                                        uint32_t bytes_per_pixel)
{
    uint64_t last_row_pixels, total_bytes;
    if (address == 0U || pitch < width || width == 0U || height == 0U)
        return 0;
    last_row_pixels = (uint64_t)(height - 1U) * pitch + width;
    if (last_row_pixels > UINT32_MAX / bytes_per_pixel) return 0;
    total_bytes = last_row_pixels * bytes_per_pixel;
    if ((uint64_t)address + total_bytes > (uint64_t)UINT32_MAX + 1U)
        return 0;
    return hle_vm_accessible(address, (uint32_t)total_bytes);
}

void sub_00410CB0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t destination = 0U, destination_pitch = 0U;
    uint32_t source = 0U, source_pitch = 0U;
    uint32_t width = 0U, height = 0U, result = 0U;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x00410CB0));
    mach_enter();
    if (entry_esp <= UINT32_MAX - 0x1CU &&
        hle_vm_accessible(entry_esp, 0x1CU)) {
        destination = MEM32(entry_esp + 0x04U);
        destination_pitch = MEM32(entry_esp + 0x08U);
        source = MEM32(entry_esp + 0x0CU);
        source_pitch = MEM32(entry_esp + 0x10U);
        width = MEM32(entry_esp + 0x14U);
        height = MEM32(entry_esp + 0x18U);
        if ((int32_t)width > 0 && (int32_t)height > 0 &&
            guest_pixel_buffer_range_565(destination, destination_pitch,
                                         width, height, 2U) &&
            guest_pixel_buffer_range_565(source, source_pitch,
                                         width, height, 3U)) {
            SpinWinRgb555Dither input;
            input.destination = (uint8_t *)hle_ptr(destination);
            input.destination_pitch = destination_pitch;
            input.source_rgb = (const uint8_t *)hle_ptr(source);
            input.source_pitch = source_pitch;
            input.width = width;
            input.height = height;
            result = (uint32_t)spinwin_rgb565_dither(&input);
        }
    }
    g_eax = result;
    mach_leave();
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    _flag_a = entry_esp - 0x18U;
    _flag_b = 0x18U;
    _cf = (uint32_t)((_flag_a + 0x18U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
