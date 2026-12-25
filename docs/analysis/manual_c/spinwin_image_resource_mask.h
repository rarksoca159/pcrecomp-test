#ifndef SPINWIN_IMAGE_RESOURCE_MASK_H
#define SPINWIN_IMAGE_RESOURCE_MASK_H

#include "spinwin_image_resource.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinImageResourceMaskResult {
    SPINWIN_IMAGE_RESOURCE_MASK_OK = 0,
    SPINWIN_IMAGE_RESOURCE_MASK_INVALID_ARGUMENT = 1,
    SPINWIN_IMAGE_RESOURCE_MASK_INVALID_DIMENSIONS = 2,
    SPINWIN_IMAGE_RESOURCE_MASK_SIZE_OVERFLOW = 3,
    SPINWIN_IMAGE_RESOURCE_MASK_OUT_OF_MEMORY = 4,
    SPINWIN_IMAGE_RESOURCE_MASK_MISSING_PIXELS = 5,
    SPINWIN_IMAGE_RESOURCE_MASK_MISSING_PALETTE = 6,
    SPINWIN_IMAGE_RESOURCE_MASK_UNSUPPORTED_DEPTH = 7
} SpinWinImageResourceMaskResult;

/*
 * Resource-level adapter for sub_0040C9C0.
 *
 * Allocates resource->transparency_mask as width * height bytes when needed,
 * then builds it using the existing magenta-mask pixel helper. For 16-bpp
 * data it supplies the PE's RGB565 magenta key (0xF81F).
 *
 * The original routine allocates the mask before testing the source depth.
 * Consequently, unsupported depths and an 8-bpp resource without a palette
 * retain the allocated buffer but leave its contents untouched. Their
 * corresponding result values report this no-op explicitly.
 */
SpinWinImageResourceMaskResult spinwin_build_image_resource_mask(
    SpinWinImageResource *resource);

/*
 * Callback-compatible wrapper for SpinWinImageResourceActionFn. It returns
 * nonzero for a generated mask or for the original helper's no-op cases
 * (unsupported depth / missing 8-bpp palette), and zero for host-side errors.
 */
int spinwin_build_image_resource_mask_callback(
    SpinWinImageResource *resource,
    void *context);

#ifdef __cplusplus
}
#endif

#endif
