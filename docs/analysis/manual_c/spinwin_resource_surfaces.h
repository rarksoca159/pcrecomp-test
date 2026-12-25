#ifndef SPINWIN_RESOURCE_SURFACES_H
#define SPINWIN_RESOURCE_SURFACES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_RESOURCE_REGISTRY_CAPACITY 256U
#define SPINWIN_SURFACE_RECORD_SIZE 0x14U

typedef struct SpinWinSurfaceRecord {
    uint32_t occupied_tag;
    uint32_t reserved[3];
    uint32_t guest_surface_interface;
} SpinWinSurfaceRecord;

typedef struct SpinWinRegisteredResource {
    /* Correspond to resource-object fields +0x1C and +0x34. */
    SpinWinSurfaceRecord *surface_record_1c;
    SpinWinSurfaceRecord *surface_record_34;
} SpinWinRegisteredResource;

typedef void (*SpinWinReleaseSurfaceFn)(void *context,
                                        uint32_t guest_surface_interface);

/*
 * Reconstructs sub_0040CB80 over the 256-entry resource registry.
 * For each object, the +0x1C record is released before the +0x34 record.
 * The callback represents the COM Release call performed by sub_0040DC60.
 *
 * Returns the number of surface records released. A NULL registry or callback
 * is rejected without modifying any object or record.
 */
size_t spinwin_release_registered_surfaces(
    SpinWinRegisteredResource *const registry[SPINWIN_RESOURCE_REGISTRY_CAPACITY],
    SpinWinReleaseSurfaceFn release_surface,
    void *context);

#ifdef __cplusplus
}
#endif

#endif
