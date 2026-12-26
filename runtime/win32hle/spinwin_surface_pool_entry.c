/*
 * Live replacement for SpinWin.exe sub_0040DBB0.
 *
 * Keep the original guest ABI while routing surface allocation through the
 * readable manual-C pool and the Win32 HLE DirectDraw bridge.
 */
#include "win32hle.h"
#include "ddraw_bridge.h"
#include "spinwin_directdraw_create_surface.h"
#include "spinwin_surface_pool.h"

#define SPINWIN_DDRAW_GLOBAL_VA UINT32_C(0x008ECBA0)
#define SPINWIN_SURFACE_POOL_VA UINT32_C(0x008ED050)

_Static_assert(sizeof(SpinWinSurfaceRecord) == 0x14U,
               "SpinWin surface-pool records must remain 0x14 bytes");

void sub_0040DBB0(void)
{
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    uint32_t entry_esp;
    uint32_t width = 0U;
    uint32_t height = 0U;
    uint32_t directdraw = 0U;
    SpinWinSurfaceRecord *record = NULL;

    RECOMP_ENTER(0x0040DBB0u);

    /*
     * The lifted function is cdecl: [return address][width][height].
     * It removes its 0x6C-byte local descriptor and consumes only the return
     * address. The caller remains responsible for removing both arguments.
     */
    entry_esp = g_esp;
    if (hle_vm_accessible(entry_esp, 12U)) {
        width = MEM32(entry_esp + 4U);
        height = MEM32(entry_esp + 8U);

        if (hle_vm_accessible(SPINWIN_DDRAW_GLOBAL_VA, 4U) &&
            hle_vm_accessible(SPINWIN_SURFACE_POOL_VA,
                              SPINWIN_SURFACE_POOL_CAPACITY *
                                  (uint32_t)sizeof(SpinWinSurfaceRecord))) {
            directdraw = MEM32(SPINWIN_DDRAW_GLOBAL_VA);
            if (directdraw != 0U) {
                SpinWinDirectDrawCreateSurfaceBackend ddraw_backend = {
                    directdraw,
                    hle_ddraw_create_surface_invoke,
                    NULL
                };
                SpinWinSurfacePoolBackend pool_backend = {
                    (SpinWinSurfaceRecord *)hle_ptr(SPINWIN_SURFACE_POOL_VA),
                    spinwin_directdraw_create_surface_adapter,
                    &ddraw_backend
                };

                record = spinwin_create_offscreen_surface(
                    &pool_backend, width, height, NULL);
            }
        }
    }

    g_eax = record != NULL ? hle_va(record) : 0U;

    /* Match the original final "add esp, 0x6C" condition flags. */
    _flag_a = entry_esp - UINT32_C(0x6C);
    _flag_b = UINT32_C(0x6C);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < _flag_a);
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT();

    /* Simulate the original RET; leave width and height for the caller. */
    g_esp = entry_esp + 4U;
}
