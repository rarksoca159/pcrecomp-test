#ifndef SPINWIN_IMAGE_RESOURCE_REGISTRY_H
#define SPINWIN_IMAGE_RESOURCE_REGISTRY_H

#include "spinwin_image_resource.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY 256U

typedef struct SpinWinImageResourceRegistry {
    SpinWinImageResource *slots[SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY];
} SpinWinImageResourceRegistry;

typedef int (*SpinWinImageResourceLoadFn)(SpinWinImageResource *resource,
                                          const char *path,
                                          void *context);

/*
 * Reconstructs sub_0040C3B0's ascending name lookup. The current host model
 * compares the owned, NUL-terminated +0x00 strings with strcmp.
 */
SpinWinImageResource *spinwin_find_image_resource_by_name(
    const SpinWinImageResourceRegistry *registry,
    const char *name);

/*
 * Reconstructs sub_0040C510:
 *
 * - null or empty names are rejected;
 * - an existing name returns the existing object and updates +0x18;
 * - otherwise a zero-initialized 0x48-byte logical object and an owned copy
 *   of its name are created in the first free registry slot;
 * - defer_image_load models the global mode flag: when nonzero, +0x14 is
 *   cleared and the file loader is skipped;
 * - for a newly registered object with defer_image_load == 0, load_resource
 *   is called after the slot has been populated.
 *
 * Existing resources are never loaded again by this routine. On load failure,
 * the newly registered object remains in the registry, matching the order
 * of the guest code (registration precedes sub_0040C490); out_resource still
 * receives the registered object so the caller can inspect or later destroy
 * the retained entry.
 *
 * out_resource is required and set to NULL before work. created is optional.
 * If loading is not deferred, a non-NULL loader callback is required.
 */
SpinWinImageResourceResult spinwin_register_image_resource(
    SpinWinImageResourceRegistry *registry,
    const char *name,
    uint32_t value_18,
    int defer_image_load,
    SpinWinImageResourceLoadFn load_resource,
    void *context,
    SpinWinImageResource **out_resource,
    int *created);

/*
 * Reconstructs sub_0040CB20:
 * - scans registry slots in ascending order;
 * - calls sub_0040C400 for each populated resource;
 * - frees the outer resource allocation;
 * - clears the registry slot.
 *
 * The release callback represents COM Release through sub_0040DC60. This
 * host wrapper preflights callback availability and duplicate pointers
 * before mutating the registry.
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
