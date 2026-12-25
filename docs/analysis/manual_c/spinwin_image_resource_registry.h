#ifndef SPINWIN_IMAGE_RESOURCE_REGISTRY_H
#define SPINWIN_IMAGE_RESOURCE_REGISTRY_H

#include "spinwin_image_resource.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY 256U

typedef struct SpinWinImageResourceRegistry {
    SpinWinImageResource *slots[SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY];
} SpinWinImageResourceRegistry;

/*
 * Reconstructs sub_0040CB20:
 * - scans registry slots in ascending order;
 * - calls sub_0040C400 for each populated resource;
 * - frees the outer resource allocation;
 * - clears the registry slot.
 *
 * The release callback represents the COM Release call reached through
 * sub_0040DC60. This host wrapper preflights callback availability and
 * duplicate resource pointers before mutating the registry.
 *
 * destroyed_count is optional and is set to zero on entry, then to the number
 * of freed resource objects on success.
 */
SpinWinImageResourceResult spinwin_destroy_image_resource_registry(
    SpinWinImageResourceRegistry *registry,
    SpinWinImageReleaseSurfaceFn release_surface,
    void *context,
    size_t *destroyed_count);

#ifdef __cplusplus
}
#endif

#endif
