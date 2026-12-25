#include "spinwin_image_resource.h"

#include <stdlib.h>
#include <string.h>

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

SpinWinImageResourceResult spinwin_image_resource_destroy(
    SpinWinImageResource *resource,
    SpinWinImageReleaseSurfaceFn release_surface,
    void *context)
{
    if (resource == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }

    if ((resource->primary_surface != NULL ||
         resource->secondary_surface != NULL) &&
        release_surface == NULL) {
        return SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK;
    }

    /* sub_0040C400 frees the +0x00 allocation before releasing surfaces. */
    free(resource->allocation_00);
    resource->allocation_00 = NULL;

    release_surface_record(resource->primary_surface, release_surface,
                           context);
    release_surface_record(resource->secondary_surface, release_surface,
                           context);

    free(resource->pixels);
    free(resource->transparency_mask);
    free(resource->palette);
    free(resource->auxiliary_records);
    free(resource->allocation_44);

    /* The guest clears exactly 0x12 DWORDs (0x48 bytes). */
    memset(resource, 0, sizeof(*resource));
    return SPINWIN_IMAGE_RESOURCE_OK;
}
