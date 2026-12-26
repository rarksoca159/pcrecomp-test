/*
 * Live replacement for SpinWin.exe sub_0040DE30.
 */
#include "win32hle.h"
#include "spinwin_rect_fill.h"

#include <string.h>

#define SPINWIN_CLIP_LEFT_VA   UINT32_C(0x008ECCC0)
#define SPINWIN_CLIP_RIGHT_VA  UINT32_C(0x008ECE78)
#define SPINWIN_CLIP_TOP_VA    UINT32_C(0x008ECF1C)
#define SPINWIN_CLIP_BOTTOM_VA UINT32_C(0x008ECF40)
#define SPINWIN_BACKBUFFER_VA  UINT32_C(0x008ECE80)
#define SPINWIN_RESTORE_PENDING_VA UINT32_C(0x008ED550)

#define SPINWIN_DDBLT_COLORFILL UINT32_C(0x00000400)
#define SPINWIN_DDBLTFX_SIZE UINT32_C(0x64)
#define SPINWIN_DDBLTFX_FILL_COLOR_OFFSET 80U

typedef struct SpinWinRectFillHleContext {
    uint32_t blt_va;
    uint32_t backbuffer;
    uint32_t rect_va;
    uint32_t fx_va;
    uint32_t *rect_storage;
    uint32_t *fx_storage;
} SpinWinRectFillHleContext;

static uint32_t blt_color_fill_through_hle(
    void *context, const SpinWinRectFillRect *rect)
{
    SpinWinRectFillHleContext *hle =
        (SpinWinRectFillHleContext *)context;
    uint32_t args[6];

    if (hle == NULL || rect == NULL || hle->blt_va == 0U) {
        return UINT32_C(0x80070057);
    }

    hle->rect_storage[0] = (uint32_t)rect->left;
    hle->rect_storage[1] = (uint32_t)rect->top;
    hle->rect_storage[2] = (uint32_t)rect->right;
    hle->rect_storage[3] = (uint32_t)rect->bottom;
    memset(hle->fx_storage, 0, SPINWIN_DDBLTFX_SIZE);
    hle->fx_storage[0] = SPINWIN_DDBLTFX_SIZE;
    hle->fx_storage[SPINWIN_DDBLTFX_FILL_COLOR_OFFSET / 4U] = rect->color;

    args[0] = hle->backbuffer;
    args[1] = hle->rect_va;
    args[2] = 0U;
    args[3] = 0U;
    args[4] = SPINWIN_DDBLT_COLORFILL;
    args[5] = hle->fx_va;
    return hle_call_guest(hle->blt_va, 6, args);
}

static void mark_restore_pending(void *context)
{
    (void)context;
    MEM32(SPINWIN_RESTORE_PENDING_VA) = UINT32_MAX;
}

void sub_0040DE30(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp, stack_before_add;
    uint32_t saved_ebx, saved_ebp, saved_esi, saved_edi;
    SpinWinRectFillInput input;
    SpinWinRectFillBackend backend;
    SpinWinRectFillHleContext hle;
    SpinWinRectFillResult result = SPINWIN_RECT_FILL_INVALID_ARGUMENT;
    uint32_t *rect_storage = NULL;
    uint32_t *fx_storage = NULL;

    RECOMP_ENTER(0x0040DE30u);
    entry_esp = g_esp;
    saved_ebx = g_ebx;
    saved_ebp = g_ebp;
    saved_esi = g_esi;
    saved_edi = g_edi;
    g_eax = 0U;

    mach_enter();
    if (hle_vm_accessible(entry_esp, 0x18U) &&
        hle_vm_accessible(SPINWIN_CLIP_LEFT_VA, 4U) &&
        hle_vm_accessible(SPINWIN_CLIP_RIGHT_VA, 4U) &&
        hle_vm_accessible(SPINWIN_CLIP_TOP_VA, 4U) &&
        hle_vm_accessible(SPINWIN_CLIP_BOTTOM_VA, 4U) &&
        hle_vm_accessible(SPINWIN_BACKBUFFER_VA, 4U) &&
        hle_vm_accessible(SPINWIN_RESTORE_PENDING_VA, 4U)) {
        hle.blt_va = hle_resolve("IDirectDrawSurface::Blt");
        hle.backbuffer = MEM32(SPINWIN_BACKBUFFER_VA);
        rect_storage = (uint32_t *)hle_alloc(16U);
        fx_storage = (uint32_t *)hle_alloc(SPINWIN_DDBLTFX_SIZE);

        if (hle.blt_va != 0U && hle.backbuffer != 0U &&
            rect_storage != NULL && fx_storage != NULL) {
            hle.rect_storage = rect_storage;
            hle.fx_storage = fx_storage;
            hle.rect_va = hle_va(rect_storage);
            hle.fx_va = hle_va(fx_storage);

            input.x = (int32_t)MEM32(entry_esp + 4U);
            input.y = (int32_t)MEM32(entry_esp + 8U);
            input.width = (int32_t)MEM32(entry_esp + 0x0CU);
            input.height = (int32_t)MEM32(entry_esp + 0x10U);
            input.color = MEM32(entry_esp + 0x14U);
            input.clip_left = (int32_t)MEM32(SPINWIN_CLIP_LEFT_VA);
            input.clip_right = (int32_t)MEM32(SPINWIN_CLIP_RIGHT_VA);
            input.clip_top = (int32_t)MEM32(SPINWIN_CLIP_TOP_VA);
            input.clip_bottom = (int32_t)MEM32(SPINWIN_CLIP_BOTTOM_VA);

            backend.blt_color_fill = blt_color_fill_through_hle;
            backend.mark_restore_pending = mark_restore_pending;
            backend.context = &hle;
            result = spinwin_rect_fill(&input, &backend, NULL);
            if (result == SPINWIN_RECT_FILL_DRAWN) g_eax = UINT32_MAX;
        }
    }

    if (fx_storage != NULL) hle_free(fx_storage);
    if (rect_storage != NULL) hle_free(rect_storage);
    mach_leave();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    stack_before_add = entry_esp - 0x74U;
    _flag_a = stack_before_add;
    _flag_b = 0x74U;
    _cf = (uint32_t)(stack_before_add + 0x74U < stack_before_add);
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}
