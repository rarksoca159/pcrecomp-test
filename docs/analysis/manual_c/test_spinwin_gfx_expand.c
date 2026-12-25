#include "spinwin_gfx_expand.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_expands_only_the_ctbl_rectangles_with_selected_palette_bank(void)
{
    SpinWinGfxResource resource = {0};
    SpinWinGfxAuxiliaryRect rects[2];
    uint8_t indexed[12] = {
        1U, 2U, 3U, 4U,
        5U, 6U, 7U, 8U,
        9U, 10U, 11U, 12U
    };
    uint8_t palette[2U * SPINWIN_GFX_PALETTE_SIZE];
    SpinWinGfxRgb24Image output;

    memset(rects, 0, sizeof(rects));
    memset(palette, 0, sizeof(palette));
    for (size_t i = 0U; i < 512U; ++i) {
        palette[i * 3U] = (uint8_t)i;
        palette[i * 3U + 1U] = (uint8_t)(i >> 1U);
        palette[i * 3U + 2U] = (uint8_t)(255U - (uint8_t)i);
    }

    rects[0].fields[0] = 1U; /* x */
    rects[0].fields[1] = 0U; /* y */
    rects[0].fields[2] = 2U; /* width */
    rects[0].fields[3] = 2U; /* height */

    rects[1].fields[0] = 0U;
    rects[1].fields[1] = 2U;
    rects[1].fields[2] = 1U;
    rects[1].fields[3] = 1U;

    resource.image_data = indexed;
    resource.image_size = sizeof(indexed);
    resource.palette_rgb = palette;
    resource.palette_size = sizeof(palette);
    resource.palette_bank_count = 2U;
    resource.auxiliary_rects = rects;
    resource.auxiliary_rect_count = 2U;

    CHECK(spinwin_gfx_expand_indexed_rects(
              &resource, 4U, 3U, &output) == SPINWIN_GFX_OK);
    CHECK(output.width == 4U && output.height == 3U);
    CHECK(output.bits_per_pixel == 24U && output.bytes_per_pixel == 3U);
    CHECK(output.pixel_bytes == 36U);

    /* First CTBL record uses palette bank 0, source index 2. */
    CHECK(output.pixels[3U] == (uint8_t)2U);
    CHECK(output.pixels[4U] == (uint8_t)(2U >> 1U));
    CHECK(output.pixels[5U] == (uint8_t)(255U - (uint8_t)2U));

    /* Pixel (2,1), still on CTBL record 0 / palette bank 0, index 7. */
    CHECK(output.pixels[(1U * 4U + 2U) * 3U] == (uint8_t)7U);

    /* CTBL record 1 maps the last rectangle through palette bank 1. */
    CHECK(output.pixels[(2U * 4U) * 3U] == (uint8_t)9U);

    /* Pixel outside CTBL rectangles remains zero. */
    CHECK(output.pixels[0] == 0U);
    CHECK(output.pixels[(0U * 4U + 3U) * 3U] == 0U);
    CHECK(output.pixels[(2U * 4U + 1U) * 3U] == 0U);

    spinwin_gfx_rgb24_destroy(&output);
    CHECK(output.pixels == NULL && output.width == 0U);
    return 0;
}

static int test_nonpositive_rectangles_are_skipped(void)
{
    SpinWinGfxResource resource = {0};
    SpinWinGfxAuxiliaryRect rect;
    uint8_t indexed[1] = {7U};
    uint8_t palette[SPINWIN_GFX_PALETTE_SIZE];
    SpinWinGfxRgb24Image output;

    memset(&rect, 0, sizeof(rect));
    memset(palette, 0x44, sizeof(palette));
    rect.fields[2] = 0U;
    rect.fields[3] = 1U;
    resource.image_data = indexed;
    resource.image_size = sizeof(indexed);
    resource.palette_rgb = palette;
    resource.palette_size = sizeof(palette);
    resource.palette_bank_count = 1U;
    resource.auxiliary_rects = &rect;
    resource.auxiliary_rect_count = 1U;

    CHECK(spinwin_gfx_expand_indexed_rects(
              &resource, 1U, 1U, &output) == SPINWIN_GFX_OK);
    CHECK(output.pixels[0] == 0U && output.pixels[1] == 0U &&
          output.pixels[2] == 0U);
    spinwin_gfx_rgb24_destroy(&output);
    return 0;
}

static int test_invalid_rectangles_and_missing_palette_are_rejected(void)
{
    SpinWinGfxResource resource = {0};
    SpinWinGfxAuxiliaryRect rect;
    uint8_t indexed[4] = {0U, 1U, 2U, 3U};
    uint8_t palette[SPINWIN_GFX_PALETTE_SIZE] = {0};
    SpinWinGfxRgb24Image output;

    memset(&rect, 0, sizeof(rect));

    rect.fields[0] = 3U; /* x=3, width=2 exceeds image width 4. */
    rect.fields[2] = 2U;
    rect.fields[3] = 1U;
    resource.image_data = indexed;
    resource.image_size = sizeof(indexed);
    resource.palette_rgb = palette;
    resource.palette_size = sizeof(palette);
    resource.palette_bank_count = 1U;
    resource.auxiliary_rects = &rect;
    resource.auxiliary_rect_count = 1U;

    CHECK(spinwin_gfx_expand_indexed_rects(
              &resource, 4U, 1U, &output) == SPINWIN_GFX_INVALID_CHUNK);
    CHECK(output.pixels == NULL);

    resource.palette_rgb = NULL;
    resource.palette_size = 0U;
    CHECK(spinwin_gfx_expand_indexed_rects(
              &resource, 4U, 1U, &output) == SPINWIN_GFX_MISSING_DATA);
    return 0;
}

int main(void)
{
    CHECK(test_expands_only_the_ctbl_rectangles_with_selected_palette_bank() == 0);
    CHECK(test_nonpositive_rectangles_are_skipped() == 0);
    CHECK(test_invalid_rectangles_and_missing_palette_are_rejected() == 0);
    puts("SpinWin GFX rectangle-expansion tests: PASS");
    return 0;
}
