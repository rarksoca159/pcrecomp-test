#include "spinwin_gfx_image.h"

#include "spinwin_gfx_expand.h"

#include <stdlib.h>
#include <string.h>

void spinwin_gfx_loaded_image_destroy(SpinWinGfxLoadedImage *image)
{
    if (image == NULL) {
        return;
    }

    spinwin_gfx_destroy(&image->chunks);
    free(image->pixels);
    memset(image, 0, sizeof(*image));
}

SpinWinGfxResult spinwin_load_gfx_image(const uint8_t *file_data,
                                        size_t file_size,
                                        SpinWinGfxLoadedImage *image)
{
    SpinWinGfxRgb24Image expanded = {0};
    SpinWinGfxResult result;
    const SpinWinGfxInfo *info;

    if (image == NULL) {
        return SPINWIN_GFX_INVALID_ARGUMENT;
    }
    memset(image, 0, sizeof(*image));
    if (file_data == NULL) {
        return SPINWIN_GFX_INVALID_ARGUMENT;
    }

    result = spinwin_load_gfx_chunks(file_data, file_size, &image->chunks);
    if (result != SPINWIN_GFX_OK) {
        return result;
    }

    info = &image->chunks.info_fields;

    /* The recovered palette-rectangle conversion is the source 8-bpp path. */
    if (info->bits_per_pixel != 8U || info->palette_bank_count == 0U) {
        result = SPINWIN_GFX_NOT_SUPPORTED;
        goto fail;
    }

    if (image->chunks.palette_bank_count < (size_t)info->palette_bank_count) {
        result = SPINWIN_GFX_MISSING_DATA;
        goto fail;
    }
    if (image->chunks.palette_bank_count > (size_t)info->palette_bank_count) {
        result = SPINWIN_GFX_INVALID_CHUNK;
        goto fail;
    }

    result = spinwin_gfx_expand_indexed_rects(
        &image->chunks, info->width, info->height, &expanded);
    if (result != SPINWIN_GFX_OK) {
        goto fail;
    }

    image->width = expanded.width;
    image->height = expanded.height;
    image->source_bits_per_pixel = info->bits_per_pixel;
    image->bits_per_pixel = expanded.bits_per_pixel;
    image->bytes_per_pixel = expanded.bytes_per_pixel;
    image->metadata_2c = info->metadata_2c;
    image->pixel_bytes = expanded.pixel_bytes;
    image->pixels = expanded.pixels;

    /* Transfer the RGB buffer to the combined result. */
    expanded.pixels = NULL;
    spinwin_gfx_rgb24_destroy(&expanded);
    return SPINWIN_GFX_OK;

fail:
    spinwin_gfx_rgb24_destroy(&expanded);
    spinwin_gfx_loaded_image_destroy(image);
    return result;
}
