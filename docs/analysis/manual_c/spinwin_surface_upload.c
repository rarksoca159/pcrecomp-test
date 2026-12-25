#include "spinwin_surface_upload.h"

#include "spinwin_pixel_ops.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

_Static_assert(sizeof(SpinWinAuxiliaryRect) == SPINWIN_AUXILIARY_RECT_SIZE,
               "GFX auxiliary records must remain 0x28 bytes");
_Static_assert(offsetof(SpinWinAuxiliaryRect, flags) == 0x24U,
               "GFX auxiliary flags must remain at +0x24");

static int valid_resource_dimensions(const SpinWinSurfaceUploadResource *resource)
{
    return resource != NULL && resource->width <= (uint32_t)INT32_MAX &&
           resource->height <= (uint32_t)INT32_MAX;
}

static int resolve_locked_surface(
    const SpinWinSurfaceUploadResource *resource,
    const SpinWinSurfaceUploadBackend *backend,
    SpinWinSurfaceRecord *record,
    SpinWinSurfaceUploadOutcome *outcome,
    int is_secondary,
    uint8_t **pixels_out,
    size_t *pitch_pixels_out)
{
    SpinWinSurfaceLockOutcome lock_outcome;
    uint32_t guest_pixels;
    int32_t pitch_pixels;
    uint32_t ignored_hresult;
    uint8_t *pixels;

    guest_pixels = spinwin_lock_surface_rect(
        record, 0, 0, (int32_t)resource->width, (int32_t)resource->height,
        &backend->access, &lock_outcome);
    if (guest_pixels == 0U) {
        return 0;
    }

    if (is_secondary) {
        outcome->secondary_locked = 1;
    } else {
        outcome->primary_locked = 1;
    }

    pitch_pixels = spinwin_get_surface_pitch_pixels(
        record, (int32_t)backend->destination_bits_per_pixel,
        &backend->access, &ignored_hresult);
    pixels = backend->resolve_surface_pixels(
        backend->resolve_context, guest_pixels);

    if (pixels == NULL || pitch_pixels <= 0 ||
        (uint32_t)pitch_pixels < resource->width) {
        *pixels_out = NULL;
        *pitch_pixels_out = 0U;
        return 1;
    }

    *pixels_out = pixels;
    *pitch_pixels_out = (size_t)pitch_pixels;
    return 1;
}

static int convert_locked_surface(
    const SpinWinSurfaceUploadResource *resource,
    const SpinWinSurfaceUploadBackend *backend,
    uint8_t *destination,
    size_t destination_pitch_pixels)
{
    return spinwin_convert_surface_pixels(
               destination,
               backend->destination_bits_per_pixel,
               destination_pitch_pixels,
               resource->source_pixels,
               resource->source_bits_per_pixel,
               (size_t)resource->width,
               (size_t)resource->width,
               (size_t)resource->height,
               resource->palette_rgb,
               resource->conversion_option) == SPINWIN_SURFACE_CONVERT_OK;
}

static int mirror_auxiliary_rectangles(
    const SpinWinSurfaceUploadResource *resource,
    const SpinWinSurfaceUploadBackend *backend,
    uint8_t *surface_pixels,
    size_t surface_pitch_pixels,
    SpinWinSurfaceUploadOutcome *outcome)
{
    size_t bytes_per_pixel;
    size_t pitch_bytes;
    int success = 1;

    if (resource->auxiliary_rect_count <= 0) {
        return 1;
    }
    if (resource->auxiliary_rects == NULL ||
        backend->destination_bits_per_pixel < 1U ||
        backend->destination_bits_per_pixel > 32U) {
        return 0;
    }

    bytes_per_pixel = ((size_t)backend->destination_bits_per_pixel + 7U) / 8U;
    if (surface_pitch_pixels > SIZE_MAX / bytes_per_pixel) {
        return 0;
    }
    pitch_bytes = surface_pitch_pixels * bytes_per_pixel;

    for (int32_t i = 0; i < resource->auxiliary_rect_count; ++i) {
        const SpinWinAuxiliaryRect *rect = &resource->auxiliary_rects[i];
        size_t row_offset;
        size_t column_offset;
        uint8_t *rect_pixels;

        if ((rect->flags & 1U) != 0U) {
            ++outcome->skipped_flagged_rectangles;
            continue;
        }

        if (rect->x < 0 || rect->y < 0 || rect->width < 0 || rect->height < 0 ||
            (uint32_t)rect->x > resource->width ||
            (uint32_t)rect->y > resource->height ||
            (uint32_t)rect->width > resource->width - (uint32_t)rect->x ||
            (uint32_t)rect->height > resource->height - (uint32_t)rect->y ||
            (size_t)rect->y > SIZE_MAX / pitch_bytes) {
            success = 0;
            continue;
        }

        row_offset = (size_t)rect->y * pitch_bytes;
        if ((size_t)rect->x > SIZE_MAX / bytes_per_pixel) {
            success = 0;
            continue;
        }
        column_offset = (size_t)rect->x * bytes_per_pixel;
        if (row_offset > SIZE_MAX - column_offset) {
            success = 0;
            continue;
        }

        rect_pixels = surface_pixels + row_offset + column_offset;
        if (!spinwin_mirror_rect_horizontal(
                rect_pixels, (size_t)rect->width, (size_t)rect->height,
                backend->destination_bits_per_pixel, surface_pitch_pixels)) {
            success = 0;
            continue;
        }
        ++outcome->mirrored_rectangles;
    }

    return success;
}

SpinWinSurfaceUploadResult spinwin_upload_resource_surfaces(
    const SpinWinSurfaceUploadResource *resource,
    const SpinWinSurfaceUploadBackend *backend,
    SpinWinSurfaceUploadOutcome *outcome)
{
    SpinWinSurfaceUploadOutcome local;
    SpinWinSurfaceUploadResult result = SPINWIN_SURFACE_UPLOAD_OK;
    uint8_t *surface_pixels = NULL;
    size_t pitch_pixels = 0U;
    int locked;

    memset(&local, 0, sizeof(local));
    if (outcome != NULL) {
        *outcome = local;
    }

    if (!valid_resource_dimensions(resource) || backend == NULL ||
        backend->destination_bits_per_pixel > (unsigned)INT32_MAX ||
        backend->access.lock == NULL || backend->access.get_surface_desc == NULL ||
        backend->access.unlock == NULL || backend->resolve_surface_pixels == NULL) {
        return SPINWIN_SURFACE_UPLOAD_INVALID_ARGUMENT;
    }

    if (resource->primary_surface != NULL) {
        locked = resolve_locked_surface(resource, backend, resource->primary_surface,
                                        &local, 0, &surface_pixels, &pitch_pixels);
        if (locked && surface_pixels != NULL) {
            local.primary_converted = convert_locked_surface(
                resource, backend, surface_pixels, pitch_pixels);
            if (!local.primary_converted) {
                result = SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED;
            }
        } else if (locked) {
            result = SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED;
        }
        if (locked) {
            spinwin_unlock_surface(resource->primary_surface, &backend->access);
        }
    }

    surface_pixels = NULL;
    pitch_pixels = 0U;
    if (resource->secondary_surface != NULL) {
        locked = resolve_locked_surface(resource, backend, resource->secondary_surface,
                                        &local, 1, &surface_pixels, &pitch_pixels);
        if (locked) {
            if (surface_pixels != NULL) {
                local.secondary_converted = convert_locked_surface(
                    resource, backend, surface_pixels, pitch_pixels);
                if (!local.secondary_converted) {
                    result = SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED;
                }
                if (!mirror_auxiliary_rectangles(resource, backend, surface_pixels,
                                                 pitch_pixels, &local)) {
                    result = SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED;
                }
            } else {
                result = SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED;
            }
            spinwin_unlock_surface(resource->secondary_surface, &backend->access);
        }
    }

    if (outcome != NULL) {
        *outcome = local;
    }
    return result;
}
