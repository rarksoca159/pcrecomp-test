#include "spinwin_resource_surfaces.h"

_Static_assert(sizeof(SpinWinSurfaceRecord) == SPINWIN_SURFACE_RECORD_SIZE,
               "SpinWin surface record must remain 0x14 bytes");

static size_t release_record(SpinWinSurfaceRecord **record_slot,
                             SpinWinReleaseSurfaceFn release_surface,
                             void *context)
{
    SpinWinSurfaceRecord *record = *record_slot;

    if (record == NULL) {
        return 0U;
    }

    /* sub_0040DC60 calls IDirectDrawSurface::Release via vtable +0x08. */
    release_surface(context, record->guest_surface_interface);

    /* The original clears record +0x10 and the first DWORD only. */
    record->guest_surface_interface = 0U;
    record->occupied_tag = 0U;
    *record_slot = NULL;
    return 1U;
}

size_t spinwin_release_registered_surfaces(
    SpinWinRegisteredResource *const registry[SPINWIN_RESOURCE_REGISTRY_CAPACITY],
    SpinWinReleaseSurfaceFn release_surface,
    void *context)
{
    size_t released = 0U;

    if (registry == NULL || release_surface == NULL) {
        return 0U;
    }

    for (size_t i = 0U; i < SPINWIN_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinRegisteredResource *resource = registry[i];

        if (resource == NULL) {
            continue;
        }

        released += release_record(&resource->surface_record_1c,
                                   release_surface, context);
        released += release_record(&resource->surface_record_34,
                                   release_surface, context);
    }

    return released;
}
