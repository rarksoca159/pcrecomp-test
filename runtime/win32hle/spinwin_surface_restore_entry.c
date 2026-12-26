/*
 * Live replacement for SpinWin.exe sub_0040DDE0.
 *
 * The portable reconstruction owns the ordering and 64-record eligibility
 * rules. This adapter supplies guest globals/records and dispatches Restore
 * through the DirectDraw HLE interface.
 */
#include "win32hle.h"
#include "spinwin_surface_restore.h"

#define SPINWIN_DISPLAY_SURFACE_A_VA UINT32_C(0x008ECF18)
#define SPINWIN_DISPLAY_SURFACE_B_VA UINT32_C(0x008ECE80)
#define SPINWIN_SURFACE_POOL_VA      UINT32_C(0x008ED050)
#define SPINWIN_SURFACE_POOL_END     UINT32_C(0x008ED550)
#define SPINWIN_RESTORE_PENDING_VA   UINT32_C(0x008ED550)
#define SPINWIN_SURFACE_POOL_BYTES \
    (SPINWIN_SURFACE_POOL_END - SPINWIN_SURFACE_POOL_VA)

typedef struct SpinWinHleRestoreContext {
    uint32_t restore_va;
    uint32_t last_result;
    int called;
} SpinWinHleRestoreContext;

static void restore_surface_through_hle(void *context,
                                        uint32_t surface_interface)
{
    SpinWinHleRestoreContext *restore =
        (SpinWinHleRestoreContext *)context;
    const uint32_t args[1] = { surface_interface };

    if (restore == NULL || restore->restore_va == 0U) return;
    restore->last_result = hle_call_guest(restore->restore_va, 1, args);
    restore->called = 1;
}

void sub_0040DDE0(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp, saved_esi, saved_ebx, saved_edi, saved_ebp;
    SpinWinHleRestoreContext restore = {0U, 0U, 0};
    SpinWinSurfaceRestoreState state;
    SpinWinSurfaceRestoreBackend backend;
    SpinWinSurfaceRecord *last_record;

    RECOMP_ENTER(0x0040DDE0u);
    entry_esp = g_esp;
    saved_esi = g_esi;
    saved_ebx = g_ebx;
    saved_edi = g_edi;
    saved_ebp = g_ebp;

    if (hle_vm_accessible(SPINWIN_DISPLAY_SURFACE_B_VA,
                          SPINWIN_RESTORE_PENDING_VA + 4U -
                              SPINWIN_DISPLAY_SURFACE_B_VA) &&
        hle_vm_accessible(SPINWIN_SURFACE_POOL_VA,
                          SPINWIN_SURFACE_POOL_BYTES)) {
        mach_enter();

        state.display_surface_8ecf18 =
            MEM32(SPINWIN_DISPLAY_SURFACE_A_VA);
        state.display_surface_8ece80 =
            MEM32(SPINWIN_DISPLAY_SURFACE_B_VA);
        state.records = (SpinWinSurfaceRecord *)hle_ptr(
            SPINWIN_SURFACE_POOL_VA);
        state.restore_pending = MEM32(SPINWIN_RESTORE_PENDING_VA);

        restore.restore_va = hle_resolve("IDirectDrawSurface::Restore");
        backend.restore_surface = restore_surface_through_hle;
        backend.context = &restore;

        if (spinwin_restore_surfaces(&state, &backend, NULL) ==
            SPINWIN_SURFACE_RESTORE_OK) {
            MEM32(SPINWIN_RESTORE_PENDING_VA) = state.restore_pending;

            /*
             * In the original loop EAX is the last Restore HRESULT only when
             * the final record is eligible; otherwise the final marker/token
             * load leaves EAX zero.
             */
            last_record = &state.records[SPINWIN_SURFACE_POOL_CAPACITY - 1U];
            if (last_record->occupied_tag != 0U &&
                last_record->guest_surface_interface != 0U) {
                g_eax = restore.called ? restore.last_result : 0U;
            } else {
                g_eax = 0U;
            }
        }

        mach_leave();
    }

    /* The original saves/restores ESI and leaves the final loop CMP flags. */
    g_esi = saved_esi;
    g_ebx = saved_ebx;
    g_edi = saved_edi;
    g_ebp = saved_ebp;
    _flag_a = SPINWIN_SURFACE_POOL_END + 0x10U;
    _flag_b = SPINWIN_SURFACE_POOL_END + 0x10U;
    _cf = 0U;
    _flag_k = FK_CMP;
    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}
