#include "spinwin_surface_restore.h"

#include <string.h>

SpinWinSurfaceRestoreResult spinwin_restore_surfaces(
    SpinWinSurfaceRestoreState *state,
    const SpinWinSurfaceRestoreBackend *backend,
    SpinWinSurfaceRestoreOutcome *outcome)
{
    SpinWinSurfaceRestoreOutcome local;

    memset(&local, 0, sizeof(local));
    if (outcome != NULL) {
        *outcome = local;
    }

    if (state == NULL || state->records == NULL ||
        backend == NULL || backend->restore_surface == NULL) {
        return SPINWIN_SURFACE_RESTORE_INVALID_ARGUMENT;
    }

    if (state->display_surface_8ecf18 != 0U) {
        backend->restore_surface(backend->context,
                                 state->display_surface_8ecf18);
        ++local.display_surfaces_restored;
    }

    if (state->display_surface_8ece80 != 0U) {
        backend->restore_surface(backend->context,
                                 state->display_surface_8ece80);
        ++local.display_surfaces_restored;
    }

    for (size_t i = 0U; i < SPINWIN_SURFACE_POOL_CAPACITY; ++i) {
        const SpinWinSurfaceRecord *record = &state->records[i];

        ++local.pool_records_scanned;
        if (record->occupied_tag == 0U ||
            record->guest_surface_interface == 0U) {
            continue;
        }

        backend->restore_surface(
            backend->context, record->guest_surface_interface);
        ++local.pool_surfaces_restored;
    }

    /* sub_0040DDE0 clears this only after every restore attempt. */
    state->restore_pending = 0U;

    if (outcome != NULL) {
        *outcome = local;
    }
    return SPINWIN_SURFACE_RESTORE_OK;
}
