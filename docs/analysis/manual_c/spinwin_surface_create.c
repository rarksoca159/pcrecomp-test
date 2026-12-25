#include "spinwin_surface_create.h"

#include "spinwin_pixel_ops.h"

#include <string.h>

static uint32_t make_source_color_key(
    const SpinWinSurfaceUploadResource *resource,
    unsigned destination_bits_per_pixel)
{
    uint32_t destination_key;

    if (resource->source_bits_per_pixel == 16U) {
        const uint32_t packed_source_key = spinwin_pack_rgb_for_depth(
            0xFFU, 0x00U, 0xFFU, 16U);
        const uint8_t source_key[2] = {
            (uint8_t)packed_source_key,
            (uint8_t)(packed_source_key >> 8U)
        };

        /*
         * sub_004110D0 converts this one packed RGB565 pixel by calling
         * sub_004102B0 with width=height=source_pitch=destination_pitch=1
         * and conversion_option=0. Its local output is zero-initialized.
         */
        destination_key = 0U;
        (void)spinwin_convert_surface_pixels(
            (uint8_t *)&destination_key,
            destination_bits_per_pixel,
            1U,
            source_key,
            16U,
            1U,
            1U,
            1U,
            resource->palette_rgb,
            0U);
    } else {
        destination_key = spinwin_pack_rgb_for_depth(
            0xFFU, 0x00U, 0xFFU, destination_bits_per_pixel);
    }

    return destination_key;
}

SpinWinSurfaceEnsureResult spinwin_ensure_resource_surfaces(
    SpinWinSurfaceUploadResource *resource,
    uint32_t create_secondary_surface,
    const SpinWinSurfaceCreateBackend *backend,
    SpinWinSurfaceEnsureOutcome *outcome)
{
    SpinWinSurfaceEnsureOutcome local;

    memset(&local, 0, sizeof(local));
    local.upload_result = SPINWIN_SURFACE_UPLOAD_OK;
    if (outcome != NULL) {
        *outcome = local;
    }

    if (resource == NULL || backend == NULL ||
        backend->create_offscreen_surface == NULL) {
        return SPINWIN_SURFACE_ENSURE_INVALID_ARGUMENT;
    }

    /* Original sub_0040C910 returns immediately when +0x1C is non-null. */
    if (resource->primary_surface != NULL) {
        return SPINWIN_SURFACE_ENSURE_ALREADY_INITIALIZED;
    }

    local.source_color_key = make_source_color_key(
        resource, backend->upload.destination_bits_per_pixel);

    resource->primary_surface = backend->create_offscreen_surface(
        backend->create_context, resource->width, resource->height);
    local.primary_created = resource->primary_surface != NULL;
    spinwin_set_source_color_key(
        resource->primary_surface,
        local.source_color_key,
        &backend->upload.access);

    if (create_secondary_surface != 0U &&
        resource->secondary_surface == NULL) {
        resource->secondary_surface = backend->create_offscreen_surface(
            backend->create_context, resource->width, resource->height);
        local.secondary_created = resource->secondary_surface != NULL;
        spinwin_set_source_color_key(
            resource->secondary_surface,
            local.source_color_key,
            &backend->upload.access);
    }

    /*
     * The guest invokes sub_0040C790 even when surface creation returned NULL.
     * The callee independently processes whichever of +0x1C/+0x34 exists.
     */
    local.upload_result = spinwin_upload_resource_surfaces(
        resource, &backend->upload, &local.upload);
    if (outcome != NULL) {
        *outcome = local;
    }

    return local.upload_result == SPINWIN_SURFACE_UPLOAD_OK
               ? SPINWIN_SURFACE_ENSURE_OK
               : SPINWIN_SURFACE_ENSURE_UPLOAD_FAILED;
}
