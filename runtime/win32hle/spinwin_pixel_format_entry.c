/*
 * Live replacement for SpinWin.exe sub_00410200.
 * The pure arithmetic is shared with the pixel-format selftest.
 */
#include "win32hle.h"
#include "spinwin_pixel_format.h"

#include <stdint.h>

void sub_00410200(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t red = 0U;
    uint32_t green = 0U;
    uint32_t blue = 0U;
    uint32_t format = 0U;
    uint32_t packed = 0U;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_TEST;
    int have_arguments = 0;

    RECOMP_ENTER(UINT32_C(0x00410200));
    mach_enter();

    if (entry_esp <= UINT32_MAX - 20U &&
        hle_vm_accessible(entry_esp, 20U)) {
        red = MEM32(entry_esp + 4U);
        green = MEM32(entry_esp + 8U);
        blue = MEM32(entry_esp + 12U);
        format = MEM32(entry_esp + 16U);
        have_arguments = 1;
    }

    if (have_arguments && format == 32U) {
        /* The table permits index 24, but its byte is 0x90. The indirect
         * jump reads 0xF824078A from 0x004104B8: this is not a color mode. */
        g_eax = 24U;
        g_ecx = UINT32_C(0x90);
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
        mach_leave();
        RECOMP_FLAGS_OUT();
        RECOMP_ITAIL(UINT32_C(0xF824078A));
        return;
    }

    if (have_arguments) {
        packed = spinwin_pixel_format_pack_rgb(red, green, blue, format);
        g_eax = packed;

        if (format >= 8U && format <= 32U) {
            /* The format dispatch starts with XOR ECX,ECX. */
            g_ecx = 0U;

            if (format == 15U || format == 16U) {
                const uint32_t green_mask = format == 15U ?
                    UINT32_C(0xF8) : UINT32_C(0xFC);
                const uint32_t red_part =
                    (red & UINT32_C(0xFFFFFFF8)) << 5;
                const uint32_t green_part =
                    (green & UINT32_C(0xFFFFFF00)) | (green & green_mask);

                g_edx = red_part + green_part;
                g_ecx = (uint32_t)((int32_t)blue >> 3);
                _cf = (blue >> 2) & 1U;
                _flag_a = recomp_flags_pack(g_ecx, _cf, 0, 0);
                _flag_b = 0U;
                _flag_k = FK_EFLAGS;
            } else if (format == 24U) {
                const uint32_t pre_blue = ((red << 8) + green) << 8;
                g_ecx = blue;
                _flag_a = pre_blue;
                _flag_b = blue;
                _cf = (uint32_t)((pre_blue + blue) < pre_blue);
                _flag_k = FK_ADD;
            } else {
                /* Format 8 uses table slot zero; every other unsupported
                 * in-range selector lands on default slot four in ECX. */
                g_ecx = format == 8U ? 0U : 4U;
                /* The default target XORs EAX, leaving those ECX values. */
                _flag_a = 0U;
                _flag_b = 0U;
                _cf = 0U;
                _flag_k = FK_TEST;
            }
        } else {
            /* Out-of-range formats branch directly to XOR EAX,EAX before
             * ECX is cleared, so EDX/ECX retain their incoming values. */
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    mach_leave();

    /* The PE uses plain RET; its four cdecl arguments belong to the caller. */
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
