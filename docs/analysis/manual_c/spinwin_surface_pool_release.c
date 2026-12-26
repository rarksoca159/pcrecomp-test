#include "spinwin_surface_pool_release.h"

int spinwin_release_surface_record(
    SpinWinSurfaceRecord *record,
    SpinWinReleaseSurfaceFn release_surface,
    void *context)
{
    if (record == NULL || release_surface == NULL) return 0;
    /* Release happens before the interface and occupancy fields are cleared. */
    release_surface(context, record->guest_surface_interface);
    record->guest_surface_interface = 0U;
    record->occupied_tag = 0U;
    return 1;
}

size_t spinwin_release_surface_pool(
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY],
    SpinWinReleaseSurfaceFn release_surface,
    void *context)
{
    size_t released = 0U;
    if (records == NULL || release_surface == NULL) return 0U;

    for (size_t i = 0U; i < SPINWIN_SURFACE_POOL_CAPACITY; ++i) {
        SpinWinSurfaceRecord *record = &records[i];
        if (record->occupied_tag == 0U) continue;
        released += (size_t)spinwin_release_surface_record(
            record, release_surface, context);
    }
    return released;
}
