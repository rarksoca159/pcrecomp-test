/*
 * Spin & Win sub_0040F160 — polls one WinMM joystick and maps its axes and
 * three button bits to the game's seven-bit directional/button mask.
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_JOY_GET_POS_IAT UINT32_C(0x0041D1B8)

static uint32_t spinwin_joystick_call_api(
    uint32_t function,
    const uint32_t args[2],
    uint32_t *flag_k,
    uint32_t *flag_a,
    uint32_t *flag_b,
    uint32_t *flag_cf)
{
    uint32_t result;

    g_flag_k = *flag_k;
    g_flag_a = *flag_a;
    g_flag_b = *flag_b;
    g_flag_cf = *flag_cf;
    result = hle_call_guest(function, 2, args);
    *flag_k = g_flag_k;
    *flag_a = g_flag_a;
    *flag_b = g_flag_b;
    *flag_cf = g_flag_cf;
    return result;
}

void sub_0040F160(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    uint32_t result = 0U;
    uint32_t scratch_mark;

    RECOMP_ENTER(UINT32_C(0x0040F160));
    mach_enter();

    scratch_mark = hle_scratch_mark();
    if (entry_esp <= UINT32_MAX - 4U &&
        hle_vm_accessible(entry_esp + 4U, 4U)) {
        const uint32_t joystick_id =
            MEM32(entry_esp + 4U) != 0U ? 1U : 0U;
        const uint32_t joy_info = hle_scratch(16U);
        const uint32_t joy_get_pos = MEM32(SPINWIN_JOY_GET_POS_IAT);

        if (joy_info != 0U && hle_vm_accessible(joy_info, 16U) &&
            joy_get_pos != 0U) {
            const uint32_t args[2] = { joystick_id, joy_info };

            MEM32(joy_info) = 0U;
            MEM32(joy_info + 4U) = 0U;
            MEM32(joy_info + 8U) = 0U;
            MEM32(joy_info + 12U) = 0U;

            if (spinwin_joystick_call_api(joy_get_pos, args,
                    &_flag_k, &_flag_a, &_flag_b, &_cf) == 0U) {
                const uint32_t x = MEM32(joy_info);
                const uint32_t y = MEM32(joy_info + 4U);
                const uint32_t buttons = MEM32(joy_info + 12U);

                if (x < UINT32_C(0x36B0))
                    result |= UINT32_C(0x01);
                if (x > UINT32_C(0xC350))
                    result |= UINT32_C(0x02);
                if (y < UINT32_C(0x36B0))
                    result |= UINT32_C(0x04);
                if (y > UINT32_C(0xC350))
                    result |= UINT32_C(0x08);
                if ((buttons & UINT32_C(0x01)) != 0U)
                    result |= UINT32_C(0x10);
                if ((buttons & UINT32_C(0x02)) != 0U)
                    result |= UINT32_C(0x20);
                if ((buttons & UINT32_C(0x04)) != 0U)
                    result |= UINT32_C(0x40);
            }
        }
    }
    hle_scratch_release(scratch_mark);

    g_eax = result;
    g_esi = saved_esi;
    mach_leave();

    /* The lifted routine returns with ADD ESP,0x10 immediately before RET. */
    _flag_a = entry_esp - UINT32_C(0x10);
    _flag_b = UINT32_C(0x10);
    _cf = (_flag_a + UINT32_C(0x10)) < _flag_a ? 1U : 0U;
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
