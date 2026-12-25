#include "spinwin_image_resource_mask.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_24_bpp_allocates_and_builds_mask(void)
{
    const uint8_t pixels[12] = {
        0xFFU, 0x00U, 0xFFU,
        0xFFU, 0x01U, 0xFFU,
        0x00U, 0x00U, 0x00U,
        0xFFU, 0x00U, 0xFFU
    };
    const uint8_t expected[4] = {0U, 0xFFU, 0xFFU, 0U};
    SpinWinImageResource resource = {0};

    resource.width = 2U;
    resource.height = 2U;
    resource.bits_per_pixel = 24U;
    resource.pixels = (uint8_t *)pixels;

    assert(spinwin_build_image_resource_mask(&resource) ==
           SPINWIN_IMAGE_RESOURCE_MASK_OK);
    assert(resource.transparency_mask != NULL);
    assert(memcmp(resource.transparency_mask, expected, sizeof(expected)) == 0);
    free(resource.transparency_mask);
}

static void test_16_bpp_uses_pe_rgb565_magenta(void)
{
    const uint8_t pixels[6] = {
        0x1FU, 0xF8U, /* RGB565 magenta */
        0x00U, 0x00U,
        0x1FU, 0xF8U
    };
    const uint8_t expected[3] = {0U, 0xFFU, 0U};
    SpinWinImageResource resource = {0};

    resource.width = 3U;
    resource.height = 1U;
    resource.bits_per_pixel = 16U;
    resource.pixels = (uint8_t *)pixels;

    assert(spinwin_build_image_resource_mask(&resource) ==
           SPINWIN_IMAGE_RESOURCE_MASK_OK);
    assert(memcmp(resource.transparency_mask, expected, sizeof(expected)) == 0);
    free(resource.transparency_mask);
}

static void test_8_bpp_uses_last_matching_palette_entry(void)
{
    uint8_t palette[255U * 3U] = {0U};
    const uint8_t pixels[4] = {2U, 200U, 3U, 0U};
    const uint8_t expected[4] = {0xFFU, 0U, 0xFFU, 0xFFU};
    SpinWinImageResource resource = {0};

    palette[2U * 3U] = 0xFFU;
    palette[2U * 3U + 2U] = 0xFFU;
    palette[200U * 3U] = 0xFFU;
    palette[200U * 3U + 2U] = 0xFFU;

    resource.width = 4U;
    resource.height = 1U;
    resource.bits_per_pixel = 8U;
    resource.pixels = (uint8_t *)pixels;
    resource.palette = palette;

    assert(spinwin_build_image_resource_mask(&resource) ==
           SPINWIN_IMAGE_RESOURCE_MASK_OK);
    assert(memcmp(resource.transparency_mask, expected, sizeof(expected)) == 0);
    free(resource.transparency_mask);
}

static void test_existing_mask_is_reused(void)
{
    const uint8_t pixels[3] = {
        0xFFU, 0x00U, 0xFFU
    };
    uint8_t existing_mask[1] = {0xAAU};
    SpinWinImageResource resource = {0};

    resource.width = 1U;
    resource.height = 1U;
    resource.bits_per_pixel = 24U;
    resource.pixels = (uint8_t *)pixels;
    resource.transparency_mask = existing_mask;

    assert(spinwin_build_image_resource_mask(&resource) ==
           SPINWIN_IMAGE_RESOURCE_MASK_OK);
    assert(resource.transparency_mask == existing_mask);
    assert(existing_mask[0] == 0U);
}

static void test_original_no_op_cases_keep_allocated_mask(void)
{
    const uint8_t indexed_pixel[1] = {0U};
    SpinWinImageResource unsupported = {0};
    SpinWinImageResource no_palette = {0};

    unsupported.width = 1U;
    unsupported.height = 1U;
    unsupported.bits_per_pixel = 32U;
    assert(spinwin_build_image_resource_mask(&unsupported) ==
           SPINWIN_IMAGE_RESOURCE_MASK_UNSUPPORTED_DEPTH);
    assert(unsupported.transparency_mask != NULL);
    assert(spinwin_build_image_resource_mask_callback(&unsupported, NULL) == 1);
    free(unsupported.transparency_mask);

    no_palette.width = 1U;
    no_palette.height = 1U;
    no_palette.bits_per_pixel = 8U;
    no_palette.pixels = (uint8_t *)indexed_pixel;
    assert(spinwin_build_image_resource_mask(&no_palette) ==
           SPINWIN_IMAGE_RESOURCE_MASK_MISSING_PALETTE);
    assert(no_palette.transparency_mask != NULL);
    assert(spinwin_build_image_resource_mask_callback(&no_palette, NULL) == 1);
    free(no_palette.transparency_mask);
}

static void test_invalid_resources(void)
{
    SpinWinImageResource resource = {0};

    assert(spinwin_build_image_resource_mask(NULL) ==
           SPINWIN_IMAGE_RESOURCE_MASK_INVALID_ARGUMENT);

    resource.width = 1U;
    resource.height = 1U;
    resource.bits_per_pixel = 24U;
    assert(spinwin_build_image_resource_mask(&resource) ==
           SPINWIN_IMAGE_RESOURCE_MASK_MISSING_PIXELS);
    assert(resource.transparency_mask != NULL);
    free(resource.transparency_mask);

    memset(&resource, 0, sizeof(resource));
    resource.width = UINT32_MAX;
    resource.height = 1U;
    assert(spinwin_build_image_resource_mask(&resource) ==
           SPINWIN_IMAGE_RESOURCE_MASK_INVALID_DIMENSIONS);
    assert(resource.transparency_mask == NULL);
}

int main(void)
{
    test_24_bpp_allocates_and_builds_mask();
    test_16_bpp_uses_pe_rgb565_magenta();
    test_8_bpp_uses_last_matching_palette_entry();
    test_existing_mask_is_reused();
    test_original_no_op_cases_keep_allocated_mask();
    test_invalid_resources();

    puts("SpinWin image-resource mask tests: PASS");
    return 0;
}
