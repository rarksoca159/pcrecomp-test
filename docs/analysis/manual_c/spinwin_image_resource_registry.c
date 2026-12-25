#include "spinwin_image_resource_registry.h"

#include <stdlib.h>

static int has_surface_records(const SpinWinImageResource *resource)
{
    return resource->primary_surface != NULL ||
           resource->secondary_surface != NULL;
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

    /*
     * Validate global preconditions first. This avoids partially destroying
     * earlier slots if a later resource still needs a Release callback.
     */
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        SpinWinImageResource *resource = registry->slots[i];

        if (resource == NULL) {
            continue;
        }
        if (has_surface_records(resource) && release_surface == NULL) {
            return SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK;
        }

        for (size_t j = i + 1U;
             j < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY;
             ++j) {
            if (registry->slots[j] == resource) {
                return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
            }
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

    if (destroyed_count != NULL) {
        *destroyed_count = count;
    }
    return SPINWIN_IMAGE_RESOURCE_OK;
}
