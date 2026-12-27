/* Live replacement for SpinWin.exe sub_0040ED90.
 *
 * Converts the system cursor to client coordinates, records its displacement
 * from the client midpoint, then moves it back to that midpoint on screen.
 */
#include "win32hle.h"

#include <stdint.h>
#include <string.h>

#define SPINWIN_RECENTER_ENABLED       UINT32_C(0x008ECE88)
#define SPINWIN_RECENTER_WINDOW        UINT32_C(0x008ECBA4)
#define SPINWIN_RECENTER_WIDTH         UINT32_C(0x008ECBA8)
#define SPINWIN_RECENTER_HEIGHT        UINT32_C(0x008ECE84)
#define SPINWIN_RECENTER_DELTA_Y       UINT32_C(0x008ECF30)
#define SPINWIN_RECENTER_DELTA_X       UINT32_C(0x008ECF34)

static int32_t spinwin_recenter_i32(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

/* Mirrors CDQ/SUB/SAR: signed division by two, truncating toward zero. */
static int32_t spinwin_recenter_half(uint32_t bits)
{
    return spinwin_recenter_i32(bits) / 2;
}

void sub_0040ED90(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t active = 0U;
    uint32_t result = 0U;
    uint32_t point_va = 0U, scratch_mark = 0U;
    uint32_t half_width_bits = 0U, half_height_bits = 0U;
    uint32_t center_x = 0U, center_y = 0U;

    RECOMP_ENTER(UINT32_C(0x0040ED90));
    mach_enter();

    /* The original allocates an eight-byte POINT on its own stack. Scratch
     * provides the same guest-visible lifetime without passing a host pointer. */
    g_esp = entry_esp - 8U;

    if (hle_vm_accessible(SPINWIN_RECENTER_ENABLED, 4U)) {
        active = MEM32(SPINWIN_RECENTER_ENABLED);
        g_eax = active;

        if (active != 0U &&
            hle_vm_accessible(SPINWIN_RECENTER_WINDOW, 4U) &&
            hle_vm_accessible(SPINWIN_RECENTER_WIDTH, 4U) &&
            hle_vm_accessible(SPINWIN_RECENTER_HEIGHT, 4U) &&
            hle_vm_accessible(SPINWIN_RECENTER_DELTA_X, 4U) &&
            hle_vm_accessible(SPINWIN_RECENTER_DELTA_Y, 4U)) {
            const uint32_t hwnd = MEM32(SPINWIN_RECENTER_WINDOW);
            const uint32_t get_cursor = hle_resolve("GetCursorPos");
            const uint32_t screen_to_client = hle_resolve("ScreenToClient");
            const uint32_t client_to_screen = hle_resolve("ClientToScreen");
            const uint32_t set_cursor = hle_resolve("SetCursorPos");

            if (get_cursor != 0U && screen_to_client != 0U &&
                client_to_screen != 0U && set_cursor != 0U) {
                scratch_mark = hle_scratch_mark();
                point_va = hle_scratch(8U);

                if (point_va != 0U) {
                    const uint32_t get_args[1] = { point_va };
                    const uint32_t transform_args[2] = { hwnd, point_va };

                    MEM32(point_va) = 0U;
                    MEM32(point_va + 4U) = 0U;

                    RECOMP_FLAGS_OUT();
                    (void)hle_call_guest(get_cursor, 1, get_args);
                    RECOMP_FLAGS_IN();

                    RECOMP_FLAGS_OUT();
                    (void)hle_call_guest(screen_to_client, 2, transform_args);
                    RECOMP_FLAGS_IN();

                    half_width_bits = (uint32_t)spinwin_recenter_half(
                        MEM32(SPINWIN_RECENTER_WIDTH));
                    half_height_bits = (uint32_t)spinwin_recenter_half(
                        MEM32(SPINWIN_RECENTER_HEIGHT));

                    /* Unsigned subtraction intentionally preserves x86
                     * 32-bit wraparound for the stored signed displacements. */
                    MEM32(SPINWIN_RECENTER_DELTA_X) =
                        MEM32(point_va) - half_width_bits;
                    MEM32(SPINWIN_RECENTER_DELTA_Y) =
                        MEM32(point_va + 4U) - half_height_bits;

                    MEM32(point_va) = half_width_bits;
                    MEM32(point_va + 4U) = half_height_bits;

                    RECOMP_FLAGS_OUT();
                    (void)hle_call_guest(client_to_screen, 2, transform_args);
                    RECOMP_FLAGS_IN();

                    center_x = MEM32(point_va);
                    center_y = MEM32(point_va + 4U);
                    g_ecx = half_width_bits;
                    g_edx = center_y;

                    {
                        const uint32_t set_args[2] = { center_x, center_y };
                        RECOMP_FLAGS_OUT();
                        result = hle_call_guest(set_cursor, 2, set_args);
                        RECOMP_FLAGS_IN();
                    }
                    g_eax = result;
                }

                hle_scratch_release(scratch_mark);
            }
        }
    }

    mach_leave();

    /* The original epilogue adds eight to ESP and returns (no arguments). */
    _flag_a = entry_esp - UINT32_C(8);
    _flag_b = UINT32_C(8);
    _cf = (uint32_t)(entry_esp < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
