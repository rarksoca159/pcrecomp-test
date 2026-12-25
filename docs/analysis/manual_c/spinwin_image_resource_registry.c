#include "spinwin_image_resource_registry.h"

#include <stdlib.h>
#include <string.h>

static int has_surface_records(const SpinWinImageResource *resource)
{
    return resource->primary_surface != NULL ||
           resource->secondary_surface != NULL;
}

static void release_surface_record(SpinWinImageSurfaceRecord *record,
                                   SpinWinImageReleaseSurfaceFn release_surface,
                                   void *context)
{
    if (record == NULL) {
        return;
    }

    release_surface(record->surface_interface_10, context);
    record->surface_interface_10 = NULL;
    record->opaque_00 = NULL;
}

static int registry_has_duplicate_resource_pointers(
    const SpinWinImageResourceRegistry *registry)
{
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];

        if (resource == NULL) {
            continue;
        }

        for (size_t j = i + 1U;
             j < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY;
             ++j) {
            if (registry->slots[j] == resource) {
                return 1;
            }
        }
    }
    return 0;
}

SpinWinImageResource *spinwin_find_image_resource_by_name(
    const SpinWinImageResourceRegistry *registry,
    const char *name)
{
    if (registry == NULL || name == NULL || name[0] == '\0') {
        return NULL;
    }

    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];

        if (resource == NULL || resource->allocation_00 == NULL) {
            continue;
        }

        if (strcmp((const char *)resource->allocation_00, name) == 0) {
            return resource;
        }
    }

    return NULL;
}

SpinWinImageResourceResult spinwin_begin_image_resource_refresh(
    SpinWinImageResourceRegistry *registry)
{
    if (registry == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }

    registry->refresh_active = 1;
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];

        if (resource != NULL) {
            resource->opaque_14 = UINT32_MAX;
        }
    }
    return SPINWIN_IMAGE_RESOURCE_OK;
}

SpinWinImageResourceResult spinwin_register_image_resource(
    SpinWinImageResourceRegistry *registry,
    const char *name,
    uint32_t conversion_option,
    SpinWinImageResourceLoadFn load_resource,
    void *context,
    SpinWinImageResource **out_resource,
    int *created)
{
    SpinWinImageResource *resource;
    size_t first_free = SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY;
    size_t name_length;
    char *name_copy;

    if (out_resource != NULL) {
        *out_resource = NULL;
    }
    if (created != NULL) {
        *created = 0;
    }

    if (registry == NULL || name == NULL || out_resource == NULL ||
        name[0] == '\0') {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }

    /*
     * Complete the name scan before selecting an empty slot. A matching
     * object later in the table takes priority over an earlier hole.
     */
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *candidate = registry->slots[i];

        if (candidate == NULL) {
            if (first_free == SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY) {
                first_free = i;
            }
            continue;
        }

        if (candidate->allocation_00 != NULL &&
            strcmp((const char *)candidate->allocation_00, name) == 0) {
            candidate->conversion_option = conversion_option;
            if (registry->refresh_active) {
                candidate->opaque_14 = 0U;
            }
            *out_resource = candidate;
            return SPINWIN_IMAGE_RESOURCE_OK;
        }
    }

    if (first_free == SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY) {
        return SPINWIN_IMAGE_RESOURCE_REGISTRY_FULL;
    }
    if (!registry->refresh_active && load_resource == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }

    name_length = strlen(name);
    if (name_length == SIZE_MAX) {
        return SPINWIN_IMAGE_RESOURCE_OUT_OF_MEMORY;
    }

    name_copy = (char *)malloc(name_length + 1U);
    if (name_copy == NULL) {
        return SPINWIN_IMAGE_RESOURCE_OUT_OF_MEMORY;
    }
    memcpy(name_copy, name, name_length + 1U);

    resource = (SpinWinImageResource *)calloc(1U, sizeof(*resource));
    if (resource == NULL) {
        free(name_copy);
        return SPINWIN_IMAGE_RESOURCE_OUT_OF_MEMORY;
    }

    resource->allocation_00 = name_copy;
    resource->conversion_option = conversion_option;

    /* Registration precedes the optional file load in sub_0040C510. */
    registry->slots[first_free] = resource;
    *out_resource = resource;
    if (created != NULL) {
        *created = 1;
    }

    if (registry->refresh_active) {
        /* New entries begin unmarked and are loaded during refresh finish. */
        return SPINWIN_IMAGE_RESOURCE_OK;
    }

    if (!load_resource(resource, name, context)) {
        /* The guest leaves the newly inserted resource in the registry. */
        return SPINWIN_IMAGE_RESOURCE_LOAD_FAILED;
    }

    return SPINWIN_IMAGE_RESOURCE_OK;
}

SpinWinImageResourceResult spinwin_finish_image_resource_refresh(
    SpinWinImageResourceRegistry *registry,
    SpinWinImageReleaseSurfaceFn release_surface,
    SpinWinImageResourceLoadFn load_resource,
    SpinWinImageResourceActionFn ensure_surfaces,
    SpinWinImageResourceActionFn build_mask,
    int ensure_missing_surfaces,
    int build_missing_masks,
    void *context,
    SpinWinImageResourceRefreshStats *stats)
{
    SpinWinImageResourceRefreshStats local_stats = {0};
    int release_all_surfaces = 0;
    int needs_member_release = 0;
    int needs_reload = 0;
    int needs_surface_ensure = 0;
    int needs_mask_build = 0;

    if (stats != NULL) {
        memset(stats, 0, sizeof(*stats));
    }
    if (registry == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }
    if (registry_has_duplicate_resource_pointers(registry)) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
    }

    /*
     * Preflight every callback before mutating the table. A stale resource
     * with a primary record also triggers the later all-survivor release pass.
     */
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];

        if (resource == NULL) {
            continue;
        }

        if (resource->opaque_14 != 0U) {
            if (has_surface_records(resource)) {
                needs_member_release = 1;
            }
            if (resource->primary_surface != NULL) {
                release_all_surfaces = 1;
            }
        } else {
            if (resource->pixels == NULL) {
                needs_reload = 1;
            }
            if (build_missing_masks &&
                resource->transparency_mask == NULL) {
                needs_mask_build = 1;
            }
        }
    }

    /*
     * A stale primary surface triggers a later release of every survivor's
     * surface records, so those resources will also need surface recreation.
     */
    if (ensure_missing_surfaces) {
        for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
            SpinWinImageResource *resource = registry->slots[i];

            if (resource != NULL && resource->opaque_14 == 0U &&
                (release_all_surfaces || resource->primary_surface == NULL)) {
                needs_surface_ensure = 1;
                break;
            }
        }
    }

    if ((needs_member_release || release_all_surfaces) &&
        release_surface == NULL) {
        return SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK;
    }
    if (needs_reload && load_resource == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }
    if (needs_surface_ensure && ensure_surfaces == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }
    if (needs_mask_build && build_mask == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }

    /* sub_0040CC00 clears the global refresh flag before sweeping. */
    registry->refresh_active = 0;

    /* Pass one: remove every resource whose +0x14 refresh mark remains set. */
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];
        SpinWinImageResourceResult result;

        if (resource == NULL || resource->opaque_14 == 0U) {
            continue;
        }

        if (resource->primary_surface != NULL) {
            ++local_stats.released_surface_records;
        }
        if (resource->secondary_surface != NULL) {
            ++local_stats.released_surface_records;
        }

        result = spinwin_image_resource_destroy(resource, release_surface,
                                                context);
        if (result != SPINWIN_IMAGE_RESOURCE_OK) {
            return result;
        }

        free(resource);
        registry->slots[i] = NULL;
        ++local_stats.removed_resources;
    }

    /* Pass two: reload each retained object that has no decoded pixel buffer. */
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];
        const char *name;

        if (resource == NULL || resource->pixels != NULL) {
            continue;
        }

        name = (const char *)resource->allocation_00;
        if (!load_resource(resource, name, context)) {
            ++local_stats.callback_failures;
        } else {
            ++local_stats.reloaded_resources;
        }
    }

    /*
     * If a removed object had a primary surface, the executable releases
     * both surface records on every surviving object before recreating them.
     */
    if (release_all_surfaces) {
        for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
            SpinWinImageResource *resource = registry->slots[i];

            if (resource == NULL) {
                continue;
            }

            if (resource->primary_surface != NULL) {
                release_surface_record(resource->primary_surface,
                                       release_surface, context);
                resource->primary_surface = NULL;
                ++local_stats.released_surface_records;
            }
            if (resource->secondary_surface != NULL) {
                release_surface_record(resource->secondary_surface,
                                       release_surface, context);
                resource->secondary_surface = NULL;
                ++local_stats.released_surface_records;
            }
        }
    }

    if (ensure_missing_surfaces) {
        for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
            SpinWinImageResource *resource = registry->slots[i];

            if (resource == NULL || resource->primary_surface != NULL) {
                continue;
            }
            if (!ensure_surfaces(resource, context)) {
                ++local_stats.callback_failures;
            } else {
                ++local_stats.ensured_surfaces;
            }
        }
    }

    if (build_missing_masks) {
        for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
            SpinWinImageResource *resource = registry->slots[i];

            if (resource == NULL || resource->transparency_mask != NULL) {
                continue;
            }
            if (!build_mask(resource, context)) {
                ++local_stats.callback_failures;
            } else {
                ++local_stats.built_masks;
            }
        }
    }

    if (stats != NULL) {
        *stats = local_stats;
    }
    return local_stats.callback_failures == 0U
        ? SPINWIN_IMAGE_RESOURCE_OK
        : SPINWIN_IMAGE_RESOURCE_CALLBACK_FAILED;
}

SpinWinImageResourceResult spinwin_destroy_image_resource_registry(
    SpinWinImageResourceRegistry *registry,
    SpinWinImageReleaseSurfaceFn release_surface,
    void *context,
    size_t *destroyed_count)
{
    size_t count = 0U;

    if (destroyed_count != NULL) {
        *destroyed_count = 0U;
    }
    if (registry == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }
    if (registry_has_duplicate_resource_pointers(registry)) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
    }

    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];

        if (resource != NULL && has_surface_records(resource) &&
            release_surface == NULL) {
            return SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK;
        }
    }

    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];
        SpinWinImageResourceResult result;

        if (resource == NULL) {
            continue;
        }

        result = spinwin_image_resource_destroy(resource, release_surface,
                                                context);
        if (result != SPINWIN_IMAGE_RESOURCE_OK) {
            return result;
        }

        free(resource);
        registry->slots[i] = NULL;
        ++count;
    }

    registry->refresh_active = 0;
    if (destroyed_count != NULL) {
        *destroyed_count = count;
    }
    return SPINWIN_IMAGE_RESOURCE_OK;
}
