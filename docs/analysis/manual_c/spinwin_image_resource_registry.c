#include "spinwin_image_resource_registry.h"

#include <stdlib.h>
#include <string.h>

static int has_surface_records(const SpinWinImageResource *resource)
{
    return resource->primary_surface != NULL ||
           resource->secondary_surface != NULL;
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
        const char *registered_name;

        if (resource == NULL || resource->allocation_00 == NULL) {
            continue;
        }

        registered_name = (const char *)resource->allocation_00;
        if (strcmp(registered_name, name) == 0) {
            return resource;
        }
    }

    return NULL;
}

SpinWinImageResourceResult spinwin_register_image_resource(
    SpinWinImageResourceRegistry *registry,
    const char *name,
    uint32_t value_18,
    int defer_image_load,
    SpinWinImageResourceLoadFn load_resource,
    void *context,
    SpinWinImageResource **out_resource,
    int *created)
{
    SpinWinImageResource *resource = NULL;
    size_t first_free = SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY;
    size_t name_length;
    char *name_copy;

    if (out_resource != NULL) {
        *out_resource = NULL;
    }
    if (created != NULL) {
        *created = 0;
    }

    if (registry == NULL || name == NULL || out_resource == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }
    if (name[0] == '\0') {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }
    if (!defer_image_load && load_resource == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }

    /*
     * Mirror the guest's full lookup before deciding that the name is new.
     * Remember the earliest empty slot while continuing to search for a later
     * matching name, just as sub_0040C3B0 completes its scan first.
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
            candidate->opaque_18 = value_18;
            if (defer_image_load) {
                candidate->opaque_14 = 0U;
            }
            *out_resource = candidate;
            return SPINWIN_IMAGE_RESOURCE_OK;
        }
    }

    if (first_free == SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY) {
        return SPINWIN_IMAGE_RESOURCE_REGISTRY_FULL;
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
    resource->opaque_18 = value_18;
    if (defer_image_load) {
        resource->opaque_14 = 0U;
    }

    /* The guest registers the object before attempting to load its file. */
    registry->slots[first_free] = resource;
    *out_resource = resource;
    if (created != NULL) {
        *created = 1;
    }

    if (defer_image_load) {
        return SPINWIN_IMAGE_RESOURCE_OK;
    }

    if (!load_resource(resource, name, context)) {
        /* Keep the registered object: the executable also registers first. */
        return SPINWIN_IMAGE_RESOURCE_LOAD_FAILED;
    }

    return SPINWIN_IMAGE_RESOURCE_OK;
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
