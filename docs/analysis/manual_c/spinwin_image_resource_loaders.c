#include "spinwin_image_resource_loaders.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define ILBM_PALETTE_BYTES (256U * 3U)

static int resource_is_empty(const SpinWinImageResource *resource)
{
    return resource->allocation_00 == NULL &&
           resource->width == 0U &&
           resource->height == 0U &&
           resource->bits_per_pixel == 0U &&
           resource->bytes_per_pixel == 0U &&
           resource->opaque_14 == 0U &&
           resource->conversion_option == 0U &&
           resource->primary_surface == NULL &&
           resource->pixels == NULL &&
           resource->transparency_mask == NULL &&
           resource->palette == NULL &&
           resource->gfx_metadata_2c == 0U &&
           resource->opaque_30 == 0U &&
           resource->secondary_surface == NULL &&
           resource->auxiliary_record_count == 0U &&
           resource->opaque_3c == 0U &&
           resource->auxiliary_records == NULL &&
           resource->allocation_44 == NULL;
}

static int valid_pixel_extent(uint32_t width,
                              uint32_t height,
                              uint32_t bytes_per_pixel,
                              size_t pixel_bytes)
{
    size_t pixel_count;

    if (width == 0U || height == 0U ||
        (size_t)width > SIZE_MAX / (size_t)height) {
        return 0;
    }

    pixel_count = (size_t)width * (size_t)height;
    if (bytes_per_pixel != 0U &&
        pixel_count > SIZE_MAX / (size_t)bytes_per_pixel) {
        return 0;
    }

    return pixel_count * (size_t)bytes_per_pixel == pixel_bytes;
}

static SpinWinImageResourceResult check_destination(
    SpinWinImageResource *resource,
    const void *source)
{
    if (resource == NULL || source == NULL) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT;
    }
    if (!resource_is_empty(resource)) {
        return SPINWIN_IMAGE_RESOURCE_DESTINATION_NOT_EMPTY;
    }
    return SPINWIN_IMAGE_RESOURCE_OK;
}

SpinWinImageResourceResult spinwin_image_resource_take_bmp(
    SpinWinImageResource *resource,
    SpinWinBitmap *bitmap)
{
    SpinWinImageResourceResult result = check_destination(resource, bitmap);

    if (result != SPINWIN_IMAGE_RESOURCE_OK) {
        return result;
    }

    if (bitmap->width == 0U || bitmap->height == 0U ||
        bitmap->bits_per_pixel != 24U ||
        bitmap->bytes_per_pixel != 3U ||
        bitmap->pixels == NULL ||
        !valid_pixel_extent(bitmap->width, bitmap->height,
                            bitmap->bytes_per_pixel, bitmap->pixel_bytes)) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
    }

    resource->width = bitmap->width;
    resource->height = bitmap->height;
    resource->bits_per_pixel = bitmap->bits_per_pixel;
    resource->bytes_per_pixel = bitmap->bytes_per_pixel;
    resource->pixels = bitmap->pixels;

    memset(bitmap, 0, sizeof(*bitmap));
    return SPINWIN_IMAGE_RESOURCE_OK;
}

SpinWinImageResourceResult spinwin_image_resource_take_ilbm(
    SpinWinImageResource *resource,
    SpinWinIlbmBitmap *bitmap)
{
    SpinWinImageResourceResult result = check_destination(resource, bitmap);
    uint8_t *palette;

    if (result != SPINWIN_IMAGE_RESOURCE_OK) {
        return result;
    }

    if (bitmap->width == 0U || bitmap->height == 0U ||
        bitmap->plane_count == 0U || bitmap->plane_count > 8U ||
        bitmap->bytes_per_pixel != 1U ||
        bitmap->pixels == NULL ||
        bitmap->palette_bytes > ILBM_PALETTE_BYTES ||
        !valid_pixel_extent(bitmap->width, bitmap->height, 1U,
                            bitmap->pixel_bytes)) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
    }

    /* The guest resource owns a heap palette block at +0x28. */
    palette = malloc(ILBM_PALETTE_BYTES);
    if (palette == NULL) {
        return SPINWIN_IMAGE_RESOURCE_OUT_OF_MEMORY;
    }
    memcpy(palette, bitmap->palette_rgb, ILBM_PALETTE_BYTES);

    resource->width = bitmap->width;
    resource->height = bitmap->height;
    resource->bits_per_pixel = bitmap->plane_count;
    resource->bytes_per_pixel = bitmap->bytes_per_pixel;
    resource->pixels = bitmap->pixels;
    resource->palette = palette;

    bitmap->pixels = NULL;
    memset(bitmap, 0, sizeof(*bitmap));
    return SPINWIN_IMAGE_RESOURCE_OK;
}

SpinWinImageResourceResult spinwin_image_resource_take_gfx(
    SpinWinImageResource *resource,
    SpinWinGfxLoadedImage *image)
{
    SpinWinImageResourceResult result = check_destination(resource, image);
    const int raw_pixels_alias_image_chunk =
        image != NULL && image->pixels == image->chunks.image_data;

    if (result != SPINWIN_IMAGE_RESOURCE_OK) {
        return result;
    }

    if (!image->chunks.has_info || !image->chunks.has_image ||
        !image->chunks.has_end_marker ||
        image->chunks.auxiliary_rect_count > UINT32_MAX ||
        image->width != image->chunks.info_fields.width ||
        image->height != image->chunks.info_fields.height ||
        image->source_bits_per_pixel !=
            image->chunks.info_fields.bits_per_pixel ||
        image->metadata_2c != image->chunks.info_fields.metadata_2c ||
        (image->chunks.palette_rgb == NULL &&
         image->chunks.palette_size != 0U) ||
        (image->chunks.auxiliary_rects == NULL &&
         image->chunks.auxiliary_rect_count != 0U) ||
        (image->pixel_bytes != 0U && image->pixels == NULL)) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
    }

    if (image->source_bits_per_pixel <= 8U &&
        image->chunks.info_fields.palette_bank_count == 0U) {
        return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
    }

    if (image->source_bits_per_pixel == 8U) {
        if (image->bits_per_pixel != 24U ||
            image->bytes_per_pixel != 3U ||
            raw_pixels_alias_image_chunk ||
            image->chunks.palette_bank_count !=
                (size_t)image->chunks.info_fields.palette_bank_count ||
            image->chunks.palette_bank_count >
                SIZE_MAX / SPINWIN_GFX_PALETTE_SIZE ||
            image->chunks.palette_size !=
                image->chunks.palette_bank_count * SPINWIN_GFX_PALETTE_SIZE ||
            image->chunks.palette_rgb == NULL) {
            return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
        }
    } else {
        if (image->source_bits_per_pixel > UINT32_C(0x7FFFFFF8) ||
            image->bits_per_pixel != image->source_bits_per_pixel ||
            image->bytes_per_pixel !=
                (image->source_bits_per_pixel + 7U) / 8U ||
            !raw_pixels_alias_image_chunk) {
            return SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE;
        }
    }

    resource->width = image->width;
    resource->height = image->height;
    resource->bits_per_pixel = image->bits_per_pixel;
    resource->bytes_per_pixel = image->bytes_per_pixel;
    resource->gfx_metadata_2c = image->metadata_2c;
    resource->pixels = image->pixels;
    resource->palette = image->chunks.palette_rgb;
    resource->auxiliary_record_count =
        (uint32_t)image->chunks.auxiliary_rect_count;
    resource->auxiliary_records = image->chunks.auxiliary_rects;

    image->pixels = NULL;
    image->chunks.palette_rgb = NULL;
    image->chunks.palette_size = 0U;
    image->chunks.palette_bank_count = 0U;
    image->chunks.auxiliary_rects = NULL;
    image->chunks.auxiliary_rect_count = 0U;

    /*
     * For non-8-bpp formats the common resource takes the original IMGE
     * allocation itself. For 8-bpp the parsed indexed source is temporary;
     * the expanded RGB24 allocation is the resource's +0x20 pixel buffer.
     */
    if (raw_pixels_alias_image_chunk) {
        image->chunks.image_data = NULL;
        image->chunks.image_size = 0U;
    }

    spinwin_gfx_loaded_image_destroy(image);
    return SPINWIN_IMAGE_RESOURCE_OK;
}
