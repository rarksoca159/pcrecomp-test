#include "spinwin_image_resource_loaders.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_take_bmp(void)
{
    SpinWinImageResource resource = {0};
    SpinWinBitmap bitmap = {0};
    uint8_t *pixels = (uint8_t *)malloc(6U);

    CHECK(pixels != NULL);
    resource.allocation_00 = malloc(sizeof("player.bmp"));
    CHECK(resource.allocation_00 != NULL);
    memcpy(resource.allocation_00, "player.bmp", sizeof("player.bmp"));
    resource.opaque_14 = 0xAABBCCDDU;
    resource.conversion_option = 9U;
    pixels[0] = 1U; pixels[1] = 2U; pixels[2] = 3U;
    pixels[3] = 4U; pixels[4] = 5U; pixels[5] = 6U;
    bitmap.width = 2U;
    bitmap.height = 1U;
    bitmap.bits_per_pixel = 24U;
    bitmap.bytes_per_pixel = 3U;
    bitmap.pixel_bytes = 6U;
    bitmap.pixels = pixels;

    CHECK(spinwin_image_resource_take_bmp(&resource, &bitmap) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(bitmap.pixels == NULL && bitmap.width == 0U);
    CHECK(resource.width == 2U && resource.height == 1U);
    CHECK(resource.bits_per_pixel == 24U && resource.bytes_per_pixel == 3U);
    CHECK(resource.pixels == pixels && resource.pixels[5] == 6U);
    CHECK(strcmp((const char *)resource.allocation_00, "player.bmp") == 0);
    CHECK(resource.opaque_14 == 0xAABBCCDDU);
    CHECK(resource.conversion_option == 9U);
    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_take_ilbm(void)
{
    SpinWinImageResource resource = {0};
    SpinWinIlbmBitmap bitmap = {0};
    uint8_t *pixels = (uint8_t *)malloc(4U);

    CHECK(pixels != NULL);
    pixels[0] = 0U; pixels[1] = 1U; pixels[2] = 2U; pixels[3] = 3U;
    bitmap.width = 2U;
    bitmap.height = 2U;
    bitmap.plane_count = 2U;
    bitmap.bytes_per_pixel = 1U;
    bitmap.pixel_bytes = 4U;
    bitmap.pixels = pixels;
    bitmap.palette_bytes = 6U;
    bitmap.palette_rgb[0] = 10U;
    bitmap.palette_rgb[1] = 20U;
    bitmap.palette_rgb[2] = 30U;
    bitmap.palette_rgb[3] = 40U;
    bitmap.palette_rgb[4] = 50U;
    bitmap.palette_rgb[5] = 60U;

    CHECK(spinwin_image_resource_take_ilbm(&resource, &bitmap) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(bitmap.pixels == NULL && bitmap.palette_bytes == 0U);
    CHECK(resource.width == 2U && resource.height == 2U);
    CHECK(resource.bits_per_pixel == 2U && resource.bytes_per_pixel == 1U);
    CHECK(resource.pixels == pixels && resource.pixels[3] == 3U);
    CHECK(resource.palette != NULL);
    CHECK(resource.palette[0] == 10U && resource.palette[5] == 60U);
    CHECK(resource.palette[6] == 0U);
    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_take_gfx_8bpp_expanded(void)
{
    SpinWinImageResource resource = {0};
    SpinWinGfxLoadedImage image = {0};
    uint8_t *expanded = (uint8_t *)malloc(3U);
    uint8_t *indexed = (uint8_t *)malloc(1U);
    uint8_t *palette = (uint8_t *)malloc(SPINWIN_GFX_PALETTE_SIZE);
    SpinWinGfxAuxiliaryRect *rect =
        (SpinWinGfxAuxiliaryRect *)malloc(sizeof(*rect));

    CHECK(expanded != NULL && indexed != NULL &&
          palette != NULL && rect != NULL);
    expanded[0] = 1U; expanded[1] = 2U; expanded[2] = 3U;
    indexed[0] = 7U;
    memset(palette, 0x5A, SPINWIN_GFX_PALETTE_SIZE);
    memset(rect, 0, sizeof(*rect));

    image.width = 1U;
    image.height = 1U;
    image.source_bits_per_pixel = 8U;
    image.bits_per_pixel = 24U;
    image.bytes_per_pixel = 3U;
    image.pixel_bytes = 3U;
    image.pixels = expanded;
    image.metadata_2c = 0x12345678U;
    image.chunks.has_info = 1;
    image.chunks.has_image = 1;
    image.chunks.has_end_marker = 1;
    image.chunks.info_fields.width = 1U;
    image.chunks.info_fields.height = 1U;
    image.chunks.info_fields.bits_per_pixel = 8U;
    image.chunks.info_fields.palette_bank_count = 1U;
    image.chunks.info_fields.metadata_2c = 0x12345678U;
    image.chunks.image_data = indexed;
    image.chunks.image_size = 1U;
    image.chunks.palette_rgb = palette;
    image.chunks.palette_size = SPINWIN_GFX_PALETTE_SIZE;
    image.chunks.palette_bank_count = 1U;
    image.chunks.auxiliary_rects = rect;
    image.chunks.auxiliary_rect_count = 1U;

    CHECK(spinwin_image_resource_take_gfx(&resource, &image) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);
    CHECK(image.chunks.palette_rgb == NULL &&
          image.chunks.auxiliary_rects == NULL);
    CHECK(resource.width == 1U && resource.height == 1U);
    CHECK(resource.bits_per_pixel == 24U && resource.bytes_per_pixel == 3U);
    CHECK(resource.gfx_metadata_2c == 0x12345678U);
    CHECK(resource.pixels == expanded && resource.pixels[2] == 3U);
    CHECK(resource.palette == palette);
    CHECK(resource.auxiliary_record_count == 1U);
    CHECK(resource.auxiliary_records == rect);
    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_take_gfx_raw_depth_alias(void)
{
    SpinWinImageResource resource = {0};
    SpinWinGfxLoadedImage image = {0};
    uint8_t *raw = (uint8_t *)malloc(4U);

    CHECK(raw != NULL);
    raw[0] = 0x11U; raw[1] = 0x22U; raw[2] = 0x33U; raw[3] = 0x44U;
    image.width = 1U;
    image.height = 1U;
    image.source_bits_per_pixel = 16U;
    image.bits_per_pixel = 16U;
    image.bytes_per_pixel = 2U;
    image.pixel_bytes = 4U;
    image.pixels = raw;
    image.chunks.has_info = 1;
    image.chunks.has_image = 1;
    image.chunks.has_end_marker = 1;
    image.chunks.info_fields.width = 1U;
    image.chunks.info_fields.height = 1U;
    image.chunks.info_fields.bits_per_pixel = 16U;
    image.chunks.image_data = raw;
    image.chunks.image_size = 4U;

    CHECK(spinwin_image_resource_take_gfx(&resource, &image) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);
    CHECK(resource.pixels == raw);
    CHECK(resource.bits_per_pixel == 16U && resource.bytes_per_pixel == 2U);
    CHECK(resource.pixels[0] == 0x11U && resource.pixels[3] == 0x44U);
    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_failure_leaves_source_and_destination_unchanged(void)
{
    SpinWinImageResource resource = {0};
    SpinWinBitmap bitmap = {0};
    uint8_t *pixels = (uint8_t *)malloc(3U);

    CHECK(pixels != NULL);
    bitmap.width = 1U;
    bitmap.height = 1U;
    bitmap.bits_per_pixel = 24U;
    bitmap.bytes_per_pixel = 3U;
    bitmap.pixel_bytes = 2U; /* Deliberately inconsistent. */
    bitmap.pixels = pixels;

    CHECK(spinwin_image_resource_take_bmp(&resource, &bitmap) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE);
    CHECK(resource.pixels == NULL && resource.width == 0U);
    CHECK(bitmap.pixels == pixels && bitmap.pixel_bytes == 2U);

    resource.width = 9U;
    CHECK(spinwin_image_resource_take_bmp(&resource, &bitmap) ==
          SPINWIN_IMAGE_RESOURCE_DESTINATION_NOT_EMPTY);
    CHECK(bitmap.pixels == pixels);
    free(bitmap.pixels);
    bitmap.pixels = NULL;
    return 0;
}

int main(void)
{
    CHECK(test_take_bmp() == 0);
    CHECK(test_take_ilbm() == 0);
    CHECK(test_take_gfx_8bpp_expanded() == 0);
    CHECK(test_take_gfx_raw_depth_alias() == 0);
    CHECK(test_failure_leaves_source_and_destination_unchanged() == 0);
    puts("SpinWin common image-resource adapter tests: PASS");
    return 0;
}
