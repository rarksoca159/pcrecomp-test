/*
 * Live replacement for SpinWin.exe sub_0040DFB0.
 * This is the non-color-keyed counterpart of sub_0040E0E0.
 */
#include "win32hle.h"
#include "spinwin_bltfast.h"

#include <string.h>

#define SPINWIN_RESTORE_PENDING_VA UINT32_C(0x008ED550)

typedef struct SpinWinOpaqueBltFastHleContext {
    uint32_t bltfast_va;
    uint32_t rect_va;
    uint32_t *rect_storage;
} SpinWinOpaqueBltFastHleContext;

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static uint32_t call_bltfast_through_hle(
    void *context,
    uint32_t destination_surface,
    uint32_t destination_x,
    uint32_t destination_y,
    uint32_t source_surface,
    const SpinWinDirectDrawRect *source_rect,
    uint32_t flags)
{
    SpinWinOpaqueBltFastHleContext *hle =
        (SpinWinOpaqueBltFastHleContext *)context;
    uint32_t args[6];

    if (hle == NULL || source_rect == NULL || hle->bltfast_va == 0U ||
        hle->rect_storage == NULL) {
        return UINT32_C(0x80070057);
    }

    hle->rect_storage[0] = (uint32_t)source_rect->left;
    hle->rect_storage[1] = (uint32_t)source_rect->top;
    hle->rect_storage[2] = (uint32_t)source_rect->right;
    hle->rect_storage[3] = (uint32_t)source_rect->bottom;

    args[0] = destination_surface;
    args[1] = destination_x;
    args[2] = destination_y;
    args[3] = source_surface;
    args[4] = hle->rect_va;
    args[5] = flags;
    return hle_call_guest(hle->bltfast_va, 6, args);
}

static void mark_restore_pending(void *context)
{
    (void)context;
    MEM32(SPINWIN_RESTORE_PENDING_VA) = UINT32_MAX;
}

static void run_bltfast_entry(uint32_t entry_va, uint32_t flags)
{
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp;
    uint32_t saved_ebx, saved_ebp, saved_esi, saved_edi;
    uint32_t source_record_va;
    uint32_t *rect_storage = NULL;
    SpinWinOpaqueBltFastHleContext hle;
    SpinWinClipBounds bounds;
    SpinWinBlitRect requested;
    SpinWinSurfaceRecord source_record;
    SpinWinBltFastBackend backend;
    int32_t result = 0;

    RECOMP_ENTER(entry_va);
    entry_esp = g_esp;
    saved_ebx = g_ebx;
    saved_ebp = g_ebp;
    saved_esi = g_esi;
    saved_edi = g_edi;
    g_eax = 0U;

    mach_enter();
    if (hle_vm_accessible(entry_esp, 0x20U) &&
        hle_vm_accessible(SPINWIN_CLIP_LEFT_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_CLIP_RIGHT_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_CLIP_TOP_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_CLIP_BOTTOM_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_DESTINATION_SURFACE_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_RESTORE_PENDING_VA, 4U)) {
        source_record_va = MEM32(entry_esp + 0x0CU);
        if (source_record_va != 0U &&
            hle_vm_accessible(source_record_va, SPINWIN_SURFACE_RECORD_SIZE)) {
            memset(&source_record, 0, sizeof(source_record));
            source_record.guest_surface_interface =
                MEM32(source_record_va + 0x10U);

            bounds.min_x = signed_from_u32_bits(MEM32(SPINWIN_CLIP_LEFT_GLOBAL));
            bounds.max_x = signed_from_u32_bits(MEM32(SPINWIN_CLIP_RIGHT_GLOBAL));
            bounds.min_y = signed_from_u32_bits(MEM32(SPINWIN_CLIP_TOP_GLOBAL));
            bounds.max_y = signed_from_u32_bits(MEM32(SPINWIN_CLIP_BOTTOM_GLOBAL));

            requested.destination_x = signed_from_u32_bits(MEM32(entry_esp + 4U));
            requested.destination_y = signed_from_u32_bits(MEM32(entry_esp + 8U));
            requested.source_x = signed_from_u32_bits(MEM32(entry_esp + 0x10U));
            requested.source_y = signed_from_u32_bits(MEM32(entry_esp + 0x14U));
            requested.width = signed_from_u32_bits(MEM32(entry_esp + 0x18U));
            requested.height = signed_from_u32_bits(MEM32(entry_esp + 0x1CU));

            hle.bltfast_va = hle_resolve("IDirectDrawSurface::BltFast");
            rect_storage = (uint32_t *)hle_alloc(sizeof(SpinWinDirectDrawRect));
            if (hle.bltfast_va != 0U && rect_storage != NULL) {
                hle.rect_storage = rect_storage;
                hle.rect_va = hle_va(rect_storage);
                backend.destination_surface =
                    MEM32(SPINWIN_DESTINATION_SURFACE_GLOBAL);
                backend.blt_fast = call_bltfast_through_hle;
                backend.request_surface_restore = mark_restore_pending;
                backend.context = &hle;

                result = spinwin_direct_blit_with_flags(
                    &bounds, &requested, &source_record,
                    &backend, flags, NULL);
            }
        }
    }

    if (rect_storage != NULL) hle_free(rect_storage);
    mach_leave();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_eax = (uint32_t)result;
    _flag_a = g_eax;
    _flag_b = g_eax;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}

void sub_0040DFB0(void)
{
    run_bltfast_entry(UINT32_C(0x0040DFB0), 0U);
}

void sub_0040E0E0(void)
{
    run_bltfast_entry(UINT32_C(0x0040E0E0),
                      SPINWIN_DDBLTFAST_SRCCOLORKEY);
}
