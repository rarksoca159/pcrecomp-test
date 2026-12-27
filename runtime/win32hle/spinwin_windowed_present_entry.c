/* Live replacement for SpinWin.exe sub_0040E9F0.
 *
 * Copies the backbuffer into the window's screen-space client rectangle:
 * GetClientRect, ClientToScreen(top-left), ClientToScreen(bottom-right),
 * then IDirectDrawSurface::Blt(primary, &rect, backbuffer, NULL,
 * DDBLT_WAIT, NULL).
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_WINDOW_GLOBAL             UINT32_C(0x008ECBA4)
#define SPINWIN_BACKBUFFER_GLOBAL         UINT32_C(0x008ECE80)
#define SPINWIN_PRIMARY_SURFACE_GLOBAL    UINT32_C(0x008ECF18)
#define SPINWIN_GET_CLIENT_RECT_IAT       UINT32_C(0x0041D158)
#define SPINWIN_CLIENT_TO_SCREEN_IAT      UINT32_C(0x0041D134)
#define SPINWIN_BLT_VTABLE_OFFSET         UINT32_C(0x14)
#define SPINWIN_DDBLT_WAIT               UINT32_C(0x01000000)
#define SPINWIN_E_INVALIDARG              UINT32_C(0x80070057)

void sub_0040E9F0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = SPINWIN_E_INVALIDARG;
    uint32_t rect_va = 0U;
    uint32_t vtable = 0U;

    RECOMP_ENTER(UINT32_C(0x0040E9F0));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_WINDOW_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_BACKBUFFER_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_PRIMARY_SURFACE_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_GET_CLIENT_RECT_IAT, 4U) &&
        hle_vm_accessible(SPINWIN_CLIENT_TO_SCREEN_IAT, 4U)) {
        const uint32_t window = MEM32(SPINWIN_WINDOW_GLOBAL);
        const uint32_t backbuffer = MEM32(SPINWIN_BACKBUFFER_GLOBAL);
        const uint32_t primary = MEM32(SPINWIN_PRIMARY_SURFACE_GLOBAL);
        const uint32_t get_client_rect = MEM32(SPINWIN_GET_CLIENT_RECT_IAT);
        const uint32_t client_to_screen = MEM32(SPINWIN_CLIENT_TO_SCREEN_IAT);

        if (primary != 0U && hle_vm_accessible(primary, 4U) &&
            get_client_rect != 0U && client_to_screen != 0U) {
            const uint32_t scratch_mark = hle_scratch_mark();
            rect_va = hle_scratch(16U);

            const uint32_t get_rect_args[2] = { window, rect_va };
            const uint32_t top_left_args[2] = { window, rect_va };
            const uint32_t bottom_right_args[2] = { window, rect_va + 8U };

            /* The original ignores these BOOL results; a failed lookup leaves
             * the zero-initialized RECT in place and the Blt still happens. */
            (void)hle_call_guest(get_client_rect, 2, get_rect_args);
            (void)hle_call_guest(client_to_screen, 2, top_left_args);
            (void)hle_call_guest(client_to_screen, 2, bottom_right_args);

            vtable = MEM32(primary);
            if (vtable != 0U &&
                hle_vm_accessible(vtable, SPINWIN_BLT_VTABLE_OFFSET + 4U)) {
                const uint32_t blt = MEM32(vtable + SPINWIN_BLT_VTABLE_OFFSET);
                if (blt != 0U) {
                    const uint32_t blt_args[6] = {
                        primary, rect_va, backbuffer, 0U,
                        SPINWIN_DDBLT_WAIT, 0U
                    };
                    result = hle_call_guest(blt, 6, blt_args);
                }
            }
            hle_scratch_release(scratch_mark);
        }
    }

    mach_leave();

    /* The guest's final EAX is the Blt HRESULT. ECX and EDX still hold the
     * primary vtable and the destination RECT address at the call site. */
    g_eax = result;
    g_ecx = vtable;
    g_edx = rect_va;

    /* The lifted epilogue is POP ESI; ADD ESP, 0x20; RET 4. */
    {
        const uint32_t frame_esp = entry_esp - UINT32_C(0x20);
        _cf = (uint32_t)((frame_esp + UINT32_C(0x20)) < frame_esp);
        _flag_a = frame_esp;
        _flag_b = UINT32_C(0x20);
        _flag_k = FK_ADD;
        g_esp = entry_esp + 4U;
        RECOMP_FLAGS_OUT();
    }
}
