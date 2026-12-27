/* Live replacement for SpinWin.exe sub_0040EB80.
 *
 * Measures a string using a temporary, DPI-scaled GDI font on the active
 * DirectDraw backbuffer DC. The function returns SIZE.cx and does not draw.
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_MEASURE_BACKBUFFER       UINT32_C(0x008ECE80)
#define SPINWIN_MEASURE_GET_DC_OFFSET    UINT32_C(0x44)
#define SPINWIN_MEASURE_RELEASE_OFFSET   UINT32_C(0x68)
#define SPINWIN_MEASURE_LOGPIXELSY       UINT32_C(90)
#define SPINWIN_MEASURE_POINTS_PER_INCH  UINT32_C(72)
#define SPINWIN_MEASURE_WEIGHT           UINT32_C(400)
#define SPINWIN_MEASURE_QUALITY          UINT32_C(3)
#define SPINWIN_MEASURE_PITCH_FAMILY     UINT32_C(2)
#define SPINWIN_MEASURE_TEXT_LIMIT       UINT32_C(0x00100000)

static uint32_t spinwin_measure_api(const char *name, int nargs,
                                   const uint32_t *args)
{
    const uint32_t va = hle_resolve(name);
    return va ? hle_call_guest(va, nargs, args) : 0U;
}

static uint32_t spinwin_measure_length(uint32_t text_va)
{
    uint32_t length;

    if (text_va == 0U) return 0U;
    for (length = 0U; length < SPINWIN_MEASURE_TEXT_LIMIT; ++length) {
        if (text_va > UINT32_MAX - length ||
            !hle_vm_accessible(text_va + length, 1U))
            return 0U;
        if (MEM8(text_va + length) == 0U) return length;
    }
    return 0U;
}

void sub_0040EB80(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t width = 0U;
    uint32_t hdc = 0U;
    uint32_t backbuffer = 0U;
    uint32_t get_dc = 0U, release_dc = 0U;
    uint32_t scratch_mark = 0U, hdc_out = 0U, size_out = 0U;

    RECOMP_ENTER(UINT32_C(0x0040EB80));
    mach_enter();

    if (hle_vm_accessible(entry_esp, 16U) &&
        hle_vm_accessible(SPINWIN_MEASURE_BACKBUFFER, 4U)) {
        const uint32_t text_va = MEM32(entry_esp + 4U);
        const uint32_t face_va = MEM32(entry_esp + 8U);
        const uint32_t point_size = MEM32(entry_esp + 12U);
        const uint32_t text_length = spinwin_measure_length(text_va);

        backbuffer = MEM32(SPINWIN_MEASURE_BACKBUFFER);
        if (backbuffer != 0U && hle_vm_accessible(backbuffer, 4U)) {
            const uint32_t vtable = MEM32(backbuffer);
            if (vtable != 0U &&
                hle_vm_accessible(vtable,
                                  SPINWIN_MEASURE_RELEASE_OFFSET + 4U)) {
                get_dc = MEM32(vtable + SPINWIN_MEASURE_GET_DC_OFFSET);
                release_dc = MEM32(vtable + SPINWIN_MEASURE_RELEASE_OFFSET);
            }
        }

        if (get_dc != 0U && release_dc != 0U) {
            scratch_mark = hle_scratch_mark();
            hdc_out = hle_scratch(4U);
            size_out = hle_scratch(8U);

            if (hdc_out != 0U && size_out != 0U) {
                const uint32_t get_dc_args[2] = { backbuffer, hdc_out };

                (void)hle_call_guest(get_dc, 2, get_dc_args);
                hdc = MEM32(hdc_out);
                if (hdc != 0U) {
                    uint32_t dpi = 0U, scaled_height = 0U;
                    uint32_t font = 0U, old_font = 0U;

                    {
                        const uint32_t args[2] = {
                            hdc, SPINWIN_MEASURE_LOGPIXELSY
                        };
                        dpi = spinwin_measure_api("GetDeviceCaps", 2, args);
                    }
                    {
                        const uint32_t args[3] = {
                            point_size, dpi, SPINWIN_MEASURE_POINTS_PER_INCH
                        };
                        scaled_height = spinwin_measure_api("MulDiv", 3, args);
                    }
                    {
                        const uint32_t args[14] = {
                            0U - scaled_height, 0U, 0U, 0U,
                            SPINWIN_MEASURE_WEIGHT, 0U, 0U, 0U, 0U,
                            6U, 0U, SPINWIN_MEASURE_QUALITY,
                            SPINWIN_MEASURE_PITCH_FAMILY, face_va
                        };
                        font = spinwin_measure_api("CreateFontA", 14, args);
                    }
                    {
                        const uint32_t args[2] = { hdc, font };
                        old_font = spinwin_measure_api("SelectObject", 2, args);
                    }
                    {
                        const uint32_t args[4] = {
                            hdc, text_va, text_length, size_out
                        };
                        (void)spinwin_measure_api(
                            "GetTextExtentPoint32A", 4, args);
                        width = MEM32(size_out);
                    }
                    {
                        const uint32_t args[2] = { hdc, old_font };
                        (void)spinwin_measure_api("SelectObject", 2, args);
                    }
                    {
                        const uint32_t args[1] = { font };
                        (void)spinwin_measure_api("DeleteObject", 1, args);
                    }

                    {
                        const uint32_t args[2] = { backbuffer, hdc };
                        (void)hle_call_guest(release_dc, 2, args);
                    }
                }
            }
            hle_scratch_release(scratch_mark);
        }
    }

    mach_leave();

    /* The original epilogue adds 0xC to ESP, then returns (cdecl). */
    _flag_a = entry_esp - UINT32_C(12);
    _flag_b = UINT32_C(12);
    _cf = (uint32_t)(entry_esp < _flag_a);
    _flag_k = FK_ADD;

    g_eax = width;
    g_edx = hdc;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
