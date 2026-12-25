#ifndef SPINWIN_IMAGE_RESOURCE_REGISTRY_H
#define SPINWIN_IMAGE_RESOURCE_REGISTRY_H

#include "spinwin_image_resource.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY 256U

/*
 * Host-side registry wrapper. refresh_active models the guest global at
 * 0x008ECB7C; it is not a field in any guest resource object.
 */
typedef struct SpinWinImageResourceRegistry {
    SpinWinImageResource *slots[SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY];
    int refresh_active;
} SpinWinImageResourceRegistry;

typedef int (*SpinWinImageResourceLoadFn)(SpinWinImageResource *resource,
                                          const char *path,
                                          void *context);

typedef int (*SpinWinImageResourceActionFn)(SpinWinImageResource *resource,
                                            void *context);

typedef struct SpinWinImageResourceRefreshStats {
    size_t removed_resources;
    size_t reloaded_resources;
    /* Both records released during stale-object destruction and survivor reset. */
    size_t released_surface_records;
    size_t ensured_surfaces;
    size_t built_masks;
    size_t callback_failures;
} SpinWinImageResourceRefreshStats;

/*
 * Reconstructs sub_0040C3B0's ascending name lookup. The current host model
 * compares the owned, NUL-terminated +0x00 strings with strcmp.
 */
SpinWinImageResource *spinwin_find_image_resource_by_name(
    const SpinWinImageResourceRegistry *registry,
    const char *name);

/*
 * Begins the resource mark/sweep cycle from sub_0040CBD0:
 * sets the host refresh flag and writes UINT32_MAX to +0x14 on every
 * currently registered resource.
 */
SpinWinImageResourceResult spinwin_begin_image_resource_refresh(
    SpinWinImageResourceRegistry *registry);

/*
 * Reconstructs sub_0040C510:
 *
 * - null or empty names are rejected;
 * - an existing name returns the same object and updates its pixel-conversion option at +0x18;
 * - while refresh_active is set, an existing object's +0x14 mark is cleared
 *   and newly created resources skip immediate file loading;
 * - otherwise a newly created resource is registered in the first free slot
 *   and its file is loaded through load_resource.
 *
 * Registration occurs before the load callback. If loading fails, the object
 * remains in the registry and out_resource still receives it. Existing
 * objects never call the loader through this function.
 */
SpinWinImageResourceResult spinwin_register_image_resource(
    SpinWinImageResourceRegistry *registry,
    const char *name,
    uint32_t conversion_option,
    SpinWinImageResourceLoadFn load_resource,
    void *context,
    SpinWinImageResource **out_resource,
    int *created);

/*
 * Reconstructs sub_0040CC00:
 * - clears refresh_active;
 * - destroys resources whose +0x14 mark is nonzero;
 * - loads retained resources whose +0x20 pixel buffer is null;
 * - if any removed resource had +0x1C set, releases and clears both surface
 *   references on every surviving resource (sub_0040CB80);
 * - optionally ensures missing primary surfaces and builds missing masks.
 *
 * release_surface models the COM Release call in sub_0040DC60.
 * ensure_surfaces and build_mask model the per-resource helpers reached by
 * sub_0040CB50 and sub_0040C9C0. Their return values are used only for host
 * diagnostics; the sweep continues after callback failures.
 *
 * All required callbacks are preflighted before registry mutation.
 */
SpinWinImageResourceResult spinwin_finish_image_resource_refresh(
    SpinWinImageResourceRegistry *registry,
    SpinWinImageReleaseSurfaceFn release_surface,
    SpinWinImageResourceLoadFn load_resource,
    SpinWinImageResourceActionFn ensure_surfaces,
    SpinWinImageResourceActionFn build_mask,
    int ensure_missing_surfaces,
    int build_missing_masks,
    void *context,
    SpinWinImageResourceRefreshStats *stats);

/*
 * Reconstructs sub_0040CB20: destroys all populated slots in ascending order,
 * frees each outer resource allocation, and clears the slot.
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
