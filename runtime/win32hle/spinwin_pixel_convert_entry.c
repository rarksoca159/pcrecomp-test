/*
 * Live replacement for SpinWin.exe sub_004102B0.
 * The guest wrapper preserves the ten-argument cdecl contract; the portable
 * pixel engine is shared with the standalone conversion tests.
 */
#include "win32hle.h"
#include "spinwin_pixel_convert.h"

#include <stdint.h>

#define SPINWIN_PIXEL_CONVERT_DITHER_555 UINT32_C(0x00410890)
#define SPINWIN_PIXEL_CONVERT_DITHER_565 UINT32_C(0x00410CB0)
#define SPINWIN_PIXEL_PALETTE_BYTES UINT32_C(768)

static int guest_image_range(
    uint32_t address, uint32_t pitch, uint32_t width, uint32_t height,
    uint32_t bpp, uint32_t *byte_count)
{
    const uint64_t bytes_per_pixel = ((uint64_t)bpp + 7U) / 8U;
    const uint64_t last_row_pixels =
        (uint64_t)(height - 1U) * pitch + width;
    const uint64_t total = last_row_pixels * bytes_per_pixel;

    if (address == 0U || pitch < width || total == 0U ||
        total > UINT32_MAX ||
        (uint64_t)address + total > (uint64_t)UINT32_MAX + 1U)
        return 0;

    if (!hle_vm_accessible(address, (uint32_t)total)) return 0;
    *byte_count = (uint32_t)total;
    return 1;
}

static int conversion_pair_supported(uint32_t source_bpp,
                                     uint32_t destination_bpp)
{
    if (source_bpp == destination_bpp) {
        return source_bpp == 8U || source_bpp == 15U ||
               source_bpp == 16U || source_bpp == 24U ||
               source_bpp == 32U;
    }

    switch (source_bpp) {
    case 8U:
        return destination_bpp == 15U || destination_bpp == 16U ||
               destination_bpp == 24U || destination_bpp == 32U;
    case 15U:
        return destination_bpp == 16U || destination_bpp == 24U ||
               destination_bpp == 32U;
    case 16U:
        return destination_bpp == 15U || destination_bpp == 24U ||
               destination_bpp == 32U;
    case 24U:
        return destination_bpp == 15U || destination_bpp == 16U ||
               destination_bpp == 32U;
    case 32U:
        return destination_bpp == 24U;
    default:
        return 0;
    }
}

void sub_004102B0(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_ebp = g_ebp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t destination = 0U;
    uint32_t destination_bpp = 0U;
    uint32_t destination_pitch = 0U;
    uint32_t source = 0U;
    uint32_t source_bpp = 0U;
    uint32_t source_pitch = 0U;
    uint32_t width = 0U;
    uint32_t height = 0U;
    uint32_t palette = 0U;
    uint32_t special = 0U;
    uint32_t destination_bytes = 0U;
    uint32_t source_bytes = 0U;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004102B0));
    mach_enter();

    if (entry_esp <= UINT32_MAX - 0x2CU &&
        hle_vm_accessible(entry_esp, 0x2CU)) {
        destination = MEM32(entry_esp + 0x04U);
        destination_bpp = MEM32(entry_esp + 0x08U);
        destination_pitch = MEM32(entry_esp + 0x0CU);
        source = MEM32(entry_esp + 0x10U);
        source_bpp = MEM32(entry_esp + 0x14U);
        source_pitch = MEM32(entry_esp + 0x18U);
        width = MEM32(entry_esp + 0x1CU);
        height = MEM32(entry_esp + 0x20U);
        palette = MEM32(entry_esp + 0x24U);
        special = MEM32(entry_esp + 0x28U);
    }

    /* Signed JLE checks in the PE reject empty or negative dimensions. */
    if ((int32_t)width > 0 && (int32_t)height > 0 &&
        conversion_pair_supported(source_bpp, destination_bpp) &&
        guest_image_range(destination, destination_pitch, width, height,
                          destination_bpp, &destination_bytes) &&
        guest_image_range(source, source_pitch, width, height,
                          source_bpp, &source_bytes) &&
        ((source_bpp != 8U || destination_bpp == 8U) ||
         (palette != 0U && hle_vm_accessible(
              palette, SPINWIN_PIXEL_PALETTE_BYTES)))) {
        if (special != 0U && source_bpp == 24U &&
            (destination_bpp == 15U || destination_bpp == 16U)) {
            const uint32_t args[6] = {
                destination, destination_pitch, source,
                source_pitch, width, height
            };
            const uint32_t target = destination_bpp == 15U ?
                SPINWIN_PIXEL_CONVERT_DITHER_555 :
                SPINWIN_PIXEL_CONVERT_DITHER_565;
            g_eax = hle_call_guest(target, 6, args);
        } else {
            SpinWinPixelConvert conversion;
            conversion.destination = (uint8_t *)hle_ptr(destination);
            conversion.destination_bpp = destination_bpp;
            conversion.destination_pitch = destination_pitch;
            conversion.source = (const uint8_t *)hle_ptr(source);
            conversion.source_bpp = source_bpp;
            conversion.source_pitch = source_pitch;
            conversion.width = width;
            conversion.height = height;
            conversion.palette_rgb = palette != 0U ?
                (const uint8_t *)hle_ptr(palette) : NULL;
            (void)spinwin_pixel_convert(&conversion);
        }
    }

    (void)destination_bytes;
    (void)source_bytes;
    mach_leave();

    /* The native epilogue restores EBX/EBP/ESI/EDI, then ADD ESP, 0x0C
     * computes the flags before the plain RET. */
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    _flag_a = entry_esp - 0x0CU;
    _flag_b = 0x0CU;
    _cf = (uint32_t)((_flag_a + 0x0CU) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
