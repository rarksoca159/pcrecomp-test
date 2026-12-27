/* Live replacement for SpinWin.exe sub_0040EAA0.
 *
 * Draws a caller-supplied string onto the active DirectDraw backbuffer with
 * a DPI-scaled GDI font, then restores/deletes that temporary font and
 * releases the surface DC.
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_BACKBUFFER_GLOBAL        UINT32_C(0x008ECE80)
#define SPINWIN_GET_DC_VTABLE_OFFSET     UINT32_C(0x44)
#define SPINWIN_RELEASE_DC_VTABLE_OFFSET UINT32_C(0x68)
#define SPINWIN_LOGPIXELSY               UINT32_C(90)
#define SPINWIN_POINTS_PER_INCH          UINT32_C(72)
#define SPINWIN_FONT_WEIGHT              UINT32_C(400)
#define SPINWIN_FONT_QUALITY             UINT32_C(3)
#define SPINWIN_FONT_PITCH_FAMILY        UINT32_C(2)
#define SPINWIN_TEXT_COLOR               UINT32_C(0x00FFFFFF)
#define SPINWIN_TEXT_LIMIT               UINT32_C(0x00100000)

static uint32_t spinwin_text_api(const char *name, int nargs,
                                 const uint32_t *args)
{
    const uint32_t va = hle_resolve(name);
    return va ? hle_call_guest(va, nargs, args) : 0U;
}

static uint32_t spinwin_text_length(uint32_t text_va)
{
    uint32_t length;
    if (text_va == 0U) return 0U;
    for (length = 0U; length < SPINWIN_TEXT_LIMIT; ++length) {
        if (text_va > UINT32_MAX - length ||
            !hle_vm_accessible(text_va + length, 1U))
            return 0U;
        if (MEM8(text_va + length) == 0U) return length;
    }
    return 0U;
}

void sub_0040EAA0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;
    uint32_t hdc = 0U;
    uint32_t backbuffer = 0U;
    uint32_t vtable = 0U;
    uint32_t get_dc = 0U, release_dc = 0U;
    uint32_t font = 0U, old_font = 0U;
    uint32_t scratch_mark = 0U, hdc_out = 0U;

    RECOMP_ENTER(UINT32_C(0x0040EAA0));
    mach_enter();

    if (hle_vm_accessible(entry_esp, 24U) &&
        hle_vm_accessible(SPINWIN_BACKBUFFER_GLOBAL, 4U)) {
        const uint32_t text_va = MEM32(entry_esp + 4U);
        const uint32_t x = MEM32(entry_esp + 8U);
        const uint32_t y = MEM32(entry_esp + 12U);
        const uint32_t face_va = MEM32(entry_esp + 16U);
        const uint32_t point_size = MEM32(entry_esp + 20U);

        backbuffer = MEM32(SPINWIN_BACKBUFFER_GLOBAL);
        if (backbuffer != 0U && hle_vm_accessible(backbuffer, 4U)) {
            vtable = MEM32(backbuffer);
            if (vtable != 0U &&
                hle_vm_accessible(vtable,
                                  SPINWIN_RELEASE_DC_VTABLE_OFFSET + 4U)) {
                get_dc = MEM32(vtable + SPINWIN_GET_DC_VTABLE_OFFSET);
                release_dc = MEM32(vtable + SPINWIN_RELEASE_DC_VTABLE_OFFSET);
            }
        }

        if (get_dc != 0U && release_dc != 0U) {
            uint32_t dpi = 0U, scaled_height = 0U;
            const uint32_t text_length = spinwin_text_length(text_va);
            uint32_t get_dc_args[2];

            scratch_mark = hle_scratch_mark();
            hdc_out = hle_scratch(4U);
            get_dc_args[0] = backbuffer;
            get_dc_args[1] = hdc_out;
            (void)hle_call_guest(get_dc, 2, get_dc_args);
            hdc = MEM32(hdc_out);

            {
                const uint32_t args[2] = { hdc, 1U };
                (void)spinwin_text_api("SetBkMode", 2, args);
            }
            {
                const uint32_t args[2] = { hdc, SPINWIN_TEXT_COLOR };
                (void)spinwin_text_api("SetTextColor", 2, args);
            }
            {
                const uint32_t args[2] = { hdc, SPINWIN_LOGPIXELSY };
                dpi = spinwin_text_api("GetDeviceCaps", 2, args);
            }
            {
                const uint32_t args[3] = {
                    point_size, dpi, SPINWIN_POINTS_PER_INCH
                };
                scaled_height = spinwin_text_api("MulDiv", 3, args);
            }

            {
                const uint32_t font_args[14] = {
                    0U - scaled_height, 0U, 0U, 0U,
                    SPINWIN_FONT_WEIGHT, 0U, 0U, 0U, 0U,
                    6U, 0U, SPINWIN_FONT_QUALITY,
                    SPINWIN_FONT_PITCH_FAMILY, face_va
                };
                font = spinwin_text_api("CreateFontA", 14, font_args);
            }
            {
                const uint32_t args[2] = { hdc, font };
                old_font = spinwin_text_api("SelectObject", 2, args);
            }
            {
                const uint32_t args[5] = {
                    hdc, x, y, text_va, text_length
                };
                (void)spinwin_text_api("TextOutA", 5, args);
            }
            {
                const uint32_t args[2] = { hdc, old_font };
                (void)spinwin_text_api("SelectObject", 2, args);
            }
            {
                const uint32_t args[1] = { font };
                (void)spinwin_text_api("DeleteObject", 1, args);
            }

            g_edx = hdc;
            {
                const uint32_t args[2] = { backbuffer, hdc };
                result = hle_call_guest(release_dc, 2, args);
            }
            hle_scratch_release(scratch_mark);
        }
    }

    mach_leave();

    g_eax = result;
    g_edx = hdc;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
