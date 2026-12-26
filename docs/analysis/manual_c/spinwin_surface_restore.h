#ifndef SPINWIN_SURFACE_RESTORE_H
#define SPINWIN_SURFACE_RESTORE_H

#include "spinwin_surface_pool.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*SpinWinRestoreSurfaceFn)(void *context,
                                        uint32_t guest_surface_interface);

typedef struct SpinWinSurfaceRestoreState {
    /* Guest globals at 0x008ECF18 and 0x008ECE80. */
    uint32_t display_surface_8ecf18;
    uint32_t display_surface_8ece80;

    /* Contiguous 64-record table beginning at 0x008ED050. */
    SpinWinSurfaceRecord *records;

    /* Guest restore-pending DWORD at 0x008ED550. */
    uint32_t restore_pending;
} SpinWinSurfaceRestoreState;

typedef struct SpinWinSurfaceRestoreBackend {
    /* Represents IDirectDrawSurface::Restore at vtable offset +0x6C. */
    SpinWinRestoreSurfaceFn restore_surface;
    void *context;
} SpinWinSurfaceRestoreBackend;

typedef struct SpinWinSurfaceRestoreOutcome {
    size_t display_surfaces_restored;
    size_t pool_records_scanned;
    size_t pool_surfaces_restored;
} SpinWinSurfaceRestoreOutcome;

typedef enum SpinWinSurfaceRestoreResult {
    SPINWIN_SURFACE_RESTORE_OK = 0,
    SPINWIN_SURFACE_RESTORE_INVALID_ARGUMENT = 1
} SpinWinSurfaceRestoreResult;

/*
 * Reconstructs sub_0040DDE0.
 *
 * The two standalone display surfaces are restored first, in the order
 * 0x008ECF18 then 0x008ECE80. The 64 records are then scanned in ascending
 * order; Restore is called only when both the record marker and its +0x10
 * interface token are nonzero. Restore HRESULTs are ignored. The pending
 * DWORD is cleared after the full pass.
 *
 * The original function does not test the pending flag before restoring.
 * The caller/coordinator supplies that gate. This host wrapper requires a
 * complete record array and callback before it mutates the state.
 */
SpinWinSurfaceRestoreResult spinwin_restore_surfaces(
    SpinWinSurfaceRestoreState *state,
    const SpinWinSurfaceRestoreBackend *backend,
    SpinWinSurfaceRestoreOutcome *outcome);

#ifdef __cplusplus
}
#endif

#endif
