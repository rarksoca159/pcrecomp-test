#include "spinwin_gfx_expand.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void fill_palette(uint8_t *palette, size_t entries)
{
    for (size_t i = 0U; i < entries; ++i) {
        palette[i * 3U] = (uint8_t)i;
        palette[i * 3U + 1U] = (uint8_t)(i >> 1U);
        palette[i * 3U + 2U] = (uint8_t)(255U - (uint8_t)i);
    }
}

static int test_rectangles_use_record_indexed_banks(void)
{
    SpinWinGfxResource resource = {0};
    SpinWinGfxAuxiliaryRect rects[2];
    uint8_t indexed[12] = {1U,2U,3U,4U, 5U,6U,7U,8U, 9U,10U,11U,12U};
    uint8_t palette[2U * SPINWIN_GFX_PALETTE_SIZE];
    SpinWinGfxRgb24Image output;

    memset(rects, 0, sizeof(rects));
    fill_palette(palette, 512U);
    rects[0].fields[0] = 1U; rects[0].fields[1] = 0U;
    rects[0].fields[2] = 2U; rects[0].fields[3] = 2U;
    rects[1].fields[0] = 0U; rects[1].fields[1] = 2U;
    rects[1].fields[2] = 1U; rects[1].fields[3] = 1U;

    resource.image_data = indexed;
    resource.image_size = sizeof(indexed);
    resource.palette_rgb = palette;
    resource.palette_size = sizeof(palette);
    resource.palette_bank_count = 2U;
    resource.auxiliary_rects = rects;
    resource.auxiliary_rect_count = 2U;

    CHECK(spinwin_gfx_expand_indexed_rects(&resource, 4U, 3U, &output) == SPINWIN_GFX_OK);
    CHECK(output.width == 4U && output.height == 3U);
    CHECK(output.bits_per_pixel == 24U && output.bytes_per_pixel == 3U);
    CHECK(output.pixel_bytes == 36U);

    /* First CTBL record: bank 0, source index 2. */
    CHECK(output.pixels[3U] == 2U);
    CHECK(output.pixels[4U] == 1U);
    CHECK(output.pixels[5U] == 253U);

    /* Another pixel in CTBL record 0 still uses bank 0. */
    CHECK(output.pixels[(1U * 4U + 2U) * 3U] == 7U);
    CHECK(output.pixels[(1U * 4U + 2U) * 3U + 1U] == 3U);

    /* CTBL record 1 uses bank 1: entry 256 + source index 9 = 265. */
    CHECK(output.pixels[(2U * 4U) * 3U] == 9U);
    CHECK(output.pixels[(2U * 4U) * 3U + 1U] == 132U);
    CHECK(output.pixels[(2U * 4U) * 3U + 2U] == 246U);

    /* Pixels outside CTBL rectangles remain zero-filled. */
    CHECK(output.pixels[0] == 0U);
    CHECK(output.pixels[9U] == 0U);
    CHECK(output.pixels[(2U * 4U + 1U) * 3U] == 0U);

    spinwin_gfx_rgb24_destroy(&output);
    CHECK(output.pixels == NULL && output.width == 0U);
    return 0;
}

static int test_skipped_rectangle_still_consumes_palette_bank(void)
{
    SpinWinGfxResource resource = {0};
    SpinWinGfxAuxiliaryRect rects[2];
    uint8_t indexed[1] = {5U};
    uint8_t palette[2U * SPINWIN_GFX_PALETTE_SIZE];
    SpinWinGfxRgb24Image output;

    memset(rects, 0, sizeof(rects));
    fill_palette(palette, 512U);

    /* Record 0 has no area but still advances the bank counter. */
    rects[0].fields[2] = 0U;
    rects[0].fields[3] = 1U;
    rects[1].fields[0] = 0U;
    rects[1].fields[1] = 0U;
    rects[1].fields[2] = 1U;
    rects[1].fields[3] = 1U;

    resource.image_data = indexed;
    resource.image_size = sizeof(indexed);
    resource.palette_rgb = palette;
    resource.palette_size = sizeof(palette);
    resource.palette_bank_count = 2U;
    resource.auxiliary_rects = rects;
    resource.auxiliary_rect_count = 2U;

    CHECK(spinwin_gfx_expand_indexed_rects(&resource, 1U, 1U, &output) == SPINWIN_GFX_OK);
    /* Record 1 => bank 1, entry 261. */
    CHECK(output.pixels[0] == 5U);
    CHECK(output.pixels[1] == 130U);
    CHECK(output.pixels[2] == 250U);
    spinwin_gfx_rgb24_destroy(&output);
    return 0;
}

static int test_invalid_rectangles_and_missing_palette_are_rejected(void)
{
    SpinWinGfxResource resource = {0};
    SpinWinGfxAuxiliaryRect rect;
    uint8_t indexed[4] = {0U,1U,2U,3U};
    uint8_t palette[SPINWIN_GFX_PALETTE_SIZE] = {0};
    SpinWinGfxRgb24Image output;

    memset(&rect, 0, sizeof(rect));
    rect.fields[0] = 3U;
    rect.fields[2] = 2U;
    rect.fields[3] = 1U;
    resource.image_data = indexed;
    resource.image_size = sizeof(indexed);
    resource.palette_rgb = palette;
    resource.palette_size = sizeof(palette);
    resource.palette_bank_count = 1U;
    resource.auxiliary_rects = &rect;
    resource.auxiliary_rect_count = 1U;

    CHECK(spinwin_gfx_expand_indexed_rects(&resource, 4U, 1U, &output) == SPINWIN_GFX_INVALID_CHUNK);
    CHECK(output.pixels == NULL);

    resource.palette_rgb = NULL;
    resource.palette_size = 0U;
    CHECK(spinwin_gfx_expand_indexed_rects(&resource, 4U, 1U, &output) == SPINWIN_GFX_MISSING_DATA);
    return 0;
}

int main(void)
{
    CHECK(test_rectangles_use_record_indexed_banks() == 0);
    CHECK(test_skipped_rectangle_still_consumes_palette_bank() == 0);
    CHECK(test_invalid_rectangles_and_missing_palette_are_rejected() == 0);
    puts("SpinWin GFX rectangle-expansion tests: PASS");
    return 0;
}
