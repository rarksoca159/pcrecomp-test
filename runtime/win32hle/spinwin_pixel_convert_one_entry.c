/*
 * Live replacement for SpinWin.exe sub_004110D0.
 *
 * The original cdecl wrapper converts the pixel value stored in argument 1
 * from source_bpp to destination_bpp by asking sub_004102B0 to process a
 * 1x1 image. The source pointer is the address of that stack argument.
 */
#include "win32hle.h"
#include "spinwin_pixel_convert.h"

#include <stdint.h>

#define SPINWIN_SINGLE_PIXEL_PALETTE_BYTES UINT32_C(768)

static uint32_t single_pixel_bytes(uint32_t bpp)
{
    switch (bpp) {
    case 8U: return 1U;
    case 15U:
    case 16U: return 2U;
    case 24U: return 3U;
    case 32U: return 4U;
    default: return 0U;
    }
}

void sub_004110D0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t destination_bpp = 0U;
    uint32_t source_bpp = 0U;
    uint32_t palette = 0U;
    uint32_t result = 0U;
    uint8_t converted[4] = {0U, 0U, 0U, 0U};
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;

    RECOMP_ENTER(UINT32_C(0x004110D0));
    mach_enter();

    /*
     * Stack at entry: [return][destination_bpp][pixel][source_bpp][palette].
     * The original routine passes &pixel as a one-pixel RGB/indexed source
     * buffer and uses a zeroed local dword as the destination.
     */
    if (entry_esp <= UINT32_MAX - 20U &&
        hle_vm_accessible(entry_esp, 20U)) {
        destination_bpp = MEM32(entry_esp + 4U);
        source_bpp = MEM32(entry_esp + 12U);
        palette = MEM32(entry_esp + 16U);

        const uint32_t source_bytes = single_pixel_bytes(source_bpp);
        const int palette_ready =
            source_bpp != 8U || destination_bpp == 8U ||
            (palette != 0U && hle_vm_accessible(
                palette, SPINWIN_SINGLE_PIXEL_PALETTE_BYTES));

        if (source_bytes != 0U && palette_ready &&
            hle_vm_accessible(entry_esp + 8U, source_bytes)) {
            SpinWinPixelConvert conversion;
            conversion.destination = converted;
            conversion.destination_bpp = destination_bpp;
            conversion.destination_pitch = 1U;
            conversion.source = (const uint8_t *)hle_ptr(entry_esp + 8U);
            conversion.source_bpp = source_bpp;
            conversion.source_pitch = 1U;
            conversion.width = 1U;
            conversion.height = 1U;
            conversion.palette_rgb = palette != 0U ?
                (const uint8_t *)hle_ptr(palette) : NULL;

            (void)spinwin_pixel_convert(&conversion);
        }
    }

    result = (uint32_t)converted[0] |
             ((uint32_t)converted[1] << 8) |
             ((uint32_t)converted[2] << 16) |
             ((uint32_t)converted[3] << 24);
    g_eax = result;
    mach_leave();

    /* The original epilogue is ADD ESP, 0x2C; RET (cdecl). */
    _flag_a = entry_esp - 0x2CU;
    _flag_b = 0x2CU;
    _cf = (uint32_t)((_flag_a + 0x2CU) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
