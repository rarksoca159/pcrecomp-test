#include "spinwin_image_resource_mask.h"

#include "spinwin_pixel_ops.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

static int supported_depth(unsigned bits_per_pixel)
{
    return bits_per_pixel == 8U || bits_per_pixel == 16U ||
           bits_per_pixel == 24U;
}

SpinWinImageResourceMaskResult spinwin_build_image_resource_mask(
    SpinWinImageResource *resource)
{
    size_t pixel_count;
    uint16_t transparent_pixel_16;

    if (resource == NULL) {
        return SPINWIN_IMAGE_RESOURCE_MASK_INVALID_ARGUMENT;
    }

    /* The original loops use signed comparisons on 32-bit dimensions. */
    if (resource->width > (uint32_t)INT32_MAX ||
        resource->height > (uint32_t)INT32_MAX) {
        return SPINWIN_IMAGE_RESOURCE_MASK_INVALID_DIMENSIONS;
    }

    if (resource->width != 0U &&
        (size_t)resource->height > SIZE_MAX / (size_t)resource->width) {
        return SPINWIN_IMAGE_RESOURCE_MASK_SIZE_OVERFLOW;
    }

    pixel_count = (size_t)resource->width * (size_t)resource->height;
    if (pixel_count > UINT32_MAX) {
        return SPINWIN_IMAGE_RESOURCE_MASK_SIZE_OVERFLOW;
    }

    if (resource->transparency_mask == NULL) {
        /*
         * The guest allocator is called with width * height, including zero.
         * Allocate one host byte for the zero-sized case so ownership remains
         * explicit and free-compatible.
         */
        resource->transparency_mask = (uint8_t *)malloc(
            pixel_count == 0U ? 1U : pixel_count);
        if (resource->transparency_mask == NULL) {
            return SPINWIN_IMAGE_RESOURCE_MASK_OUT_OF_MEMORY;
        }
    }

    /*
     * sub_0040C9C0 allocates first, then returns without touching the mask
     * when the bit depth is not one of its three explicit cases.
     */
    if (!supported_depth(resource->bits_per_pixel)) {
        return SPINWIN_IMAGE_RESOURCE_MASK_UNSUPPORTED_DEPTH;
    }

    if (resource->bits_per_pixel == 8U && resource->palette == NULL) {
        return SPINWIN_IMAGE_RESOURCE_MASK_MISSING_PALETTE;
    }

    if (pixel_count == 0U) {
        return SPINWIN_IMAGE_RESOURCE_MASK_OK;
    }

    if (resource->pixels == NULL) {
        return SPINWIN_IMAGE_RESOURCE_MASK_MISSING_PIXELS;
    }

    if ((resource->bits_per_pixel == 16U && pixel_count > SIZE_MAX / 2U) ||
        (resource->bits_per_pixel == 24U && pixel_count > SIZE_MAX / 3U)) {
        return SPINWIN_IMAGE_RESOURCE_MASK_SIZE_OVERFLOW;
    }

    transparent_pixel_16 = (uint16_t)spinwin_pack_rgb_for_depth(
        0xFFU, 0x00U, 0xFFU, 16U);

    if (!spinwin_build_magenta_transparency_mask(
            resource->transparency_mask,
            resource->pixels,
            (size_t)resource->width,
            (size_t)resource->height,
            (unsigned)resource->bits_per_pixel,
            resource->palette,
            transparent_pixel_16)) {
        return SPINWIN_IMAGE_RESOURCE_MASK_INVALID_ARGUMENT;
    }

    return SPINWIN_IMAGE_RESOURCE_MASK_OK;
}

int spinwin_build_image_resource_mask_callback(
    SpinWinImageResource *resource,
    void *context)
{
    SpinWinImageResourceMaskResult result;

    (void)context;
    result = spinwin_build_image_resource_mask(resource);

    return result == SPINWIN_IMAGE_RESOURCE_MASK_OK ||
           result == SPINWIN_IMAGE_RESOURCE_MASK_UNSUPPORTED_DEPTH ||
           result == SPINWIN_IMAGE_RESOURCE_MASK_MISSING_PALETTE;
}
