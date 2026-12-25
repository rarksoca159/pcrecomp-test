#include "spinwin_surface_registry.h"

#include <string.h>

size_t spinwin_upload_registered_resources(
    const SpinWinSurfaceUploadResource *const registry[
        SPINWIN_SURFACE_UPLOAD_REGISTRY_CAPACITY],
    const SpinWinSurfaceUploadBackend *backend,
    SpinWinSurfaceRegistryUploadOutcome *outcome)
{
    SpinWinSurfaceRegistryUploadOutcome local;

    memset(&local, 0, sizeof(local));
    if (registry != NULL) {
        for (size_t i = 0U;
             i < SPINWIN_SURFACE_UPLOAD_REGISTRY_CAPACITY;
             ++i) {
            const SpinWinSurfaceUploadResource *resource = registry[i];

            if (resource == NULL || resource->primary_surface == NULL) {
                continue;
            }

            ++local.attempted_resources;
            if (spinwin_upload_resource_surfaces(resource, backend, NULL) !=
                SPINWIN_SURFACE_UPLOAD_OK) {
                ++local.failed_resources;
            }
        }
    }

    if (outcome != NULL) {
        *outcome = local;
    }
    return local.attempted_resources;
}
