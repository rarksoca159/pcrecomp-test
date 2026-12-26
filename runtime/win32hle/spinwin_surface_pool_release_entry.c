/*
 * Live replacements for SpinWin.exe sub_0040DC60 and sub_0040DC80.
 */
#include "win32hle.h"
#include "spinwin_surface_pool_release.h"

#define SPINWIN_SURFACE_POOL_VA UINT32_C(0x008ED050)
#define SPINWIN_SURFACE_POOL_END UINT32_C(0x008ED550)

typedef struct SpinWinHleReleaseContext {
    uint32_t release_va;
    uint32_t last_result;
    int called;
} SpinWinHleReleaseContext;

static void release_surface_through_hle(void *context,
                                        uint32_t surface_interface)
{
    SpinWinHleReleaseContext *release =
        (SpinWinHleReleaseContext *)context;
    const uint32_t args[1] = { surface_interface };
    if (release == NULL || release->release_va == 0U) return;
    release->last_result = hle_call_guest(release->release_va, 1, args);
    release->called = 1;
}

void sub_0040DC60(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp, record_va = 0U;
    SpinWinHleReleaseContext release = {0U, 0U, 0};

    RECOMP_ENTER(0x0040DC60u);
    entry_esp = g_esp;
    if (hle_vm_accessible(entry_esp, 8U)) record_va = MEM32(entry_esp + 4U);

    if (hle_vm_accessible(record_va, (uint32_t)sizeof(SpinWinSurfaceRecord))) {
        mach_enter();
        release.release_va = hle_resolve("IDirectDrawSurface::Release");
        if (release.release_va != 0U &&
            spinwin_release_surface_record(
                (SpinWinSurfaceRecord *)hle_ptr(record_va),
                release_surface_through_hle, &release)) {
            g_eax = release.last_result;
        }
        mach_leave();
    }

    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}

void sub_0040DC80(void)
{
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp;
    SpinWinHleReleaseContext release = {0U, 0U, 0};
    size_t released = 0U;

    RECOMP_ENTER(0x0040DC80u);
    entry_esp = g_esp;

    if (hle_vm_accessible(SPINWIN_SURFACE_POOL_VA,
                          SPINWIN_SURFACE_POOL_END - SPINWIN_SURFACE_POOL_VA)) {
        mach_enter();
        release.release_va = hle_resolve("IDirectDrawSurface::Release");
        if (release.release_va != 0U) {
            released = spinwin_release_surface_pool(
                (SpinWinSurfaceRecord *)hle_ptr(SPINWIN_SURFACE_POOL_VA),
                release_surface_through_hle, &release);
            if (release.called) g_eax = release.last_result;
        }
        mach_leave();
    }
    (void)released;

    /* The final loop comparison is 0x008ED550 == 0x008ED550. */
    _flag_a = SPINWIN_SURFACE_POOL_END;
    _flag_b = SPINWIN_SURFACE_POOL_END;
    _cf = 0U;
    _flag_k = FK_CMP;
    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}
