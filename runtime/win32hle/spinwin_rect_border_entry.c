/*
 * Live replacement for SpinWin.exe sub_0040DF50.
 * Each edge is delegated to the already reconstructed sub_0040DE30.
 */
#include "win32hle.h"
#include "spinwin_rect_border.h"

#define SPINWIN_RECT_FILL_VA UINT32_C(0x0040DE30)

static void fill_edge_through_guest(
    void *context, const SpinWinRectBorderFill *fill)
{
    uint32_t args[5];

    (void)context;
    if (fill == NULL) return;

    args[0] = fill->x;
    args[1] = fill->y;
    args[2] = fill->width;
    args[3] = fill->height;
    args[4] = fill->color;
    (void)hle_call_guest(SPINWIN_RECT_FILL_VA, 5, args);
}

void sub_0040DF50(void)
{
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    uint32_t entry_esp;
    uint32_t saved_ebx, saved_ebp, saved_esi, saved_edi;
    SpinWinRectBorderInput input;
    SpinWinRectBorderBackend backend;

    RECOMP_ENTER(0x0040DF50u);
    entry_esp = g_esp;
    saved_ebx = g_ebx;
    saved_ebp = g_ebp;
    saved_esi = g_esi;
    saved_edi = g_edi;

    mach_enter();
    if (hle_vm_accessible(entry_esp, 0x18U)) {
        input.x = MEM32(entry_esp + 4U);
        input.y = MEM32(entry_esp + 8U);
        input.width = MEM32(entry_esp + 0x0CU);
        input.height = MEM32(entry_esp + 0x10U);
        input.color = MEM32(entry_esp + 0x14U);

        backend.fill = fill_edge_through_guest;
        backend.context = NULL;
        (void)spinwin_rect_border_draw(&input, &backend);
    }

    g_eax = UINT32_MAX;
    mach_leave();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    _flag_a = UINT32_MAX;
    _flag_b = UINT32_MAX;
    _cf = 0U;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}
