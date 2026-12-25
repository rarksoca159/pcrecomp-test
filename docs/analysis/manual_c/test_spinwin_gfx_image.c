#include "spinwin_gfx_image.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

#define TEST_FILE_CAPACITY 2048U

static void put_u32_le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8U);
    p[2] = (uint8_t)(value >> 16U);
    p[3] = (uint8_t)(value >> 24U);
}

static size_t put_chunk(uint8_t *file, size_t offset, uint32_t id,
                        const uint8_t *data, uint32_t length)
{
    put_u32_le(file + offset, id);
    put_u32_le(file + offset + 4U, length);
    if (length != 0U) {
        memcpy(file + offset + 8U, data, length);
    }
    return offset + 8U + (size_t)length;
}

static size_t make_valid_8bpp_gfx(uint8_t *file)
{
    uint8_t info[SPINWIN_GFX_INFO_SIZE] = {0};
    uint8_t indexed[4] = {1U, 2U, 3U, 4U};
    uint8_t palette[SPINWIN_GFX_PALETTE_SIZE];
    uint8_t table[4U + SPINWIN_GFX_AUX_RECT_SIZE] = {0};
    size_t offset = 4U;

    memset(file, 0, TEST_FILE_CAPACITY);
    put_u32_le(info + 0U, 2U);       /* width */
    put_u32_le(info + 4U, 2U);       /* height */
    put_u32_le(info + 8U, 8U);       /* source bits per pixel */
    put_u32_le(info + 12U, 0x12345678U);
    put_u32_le(info + 20U, 1U);      /* one palette bank */

    for (size_t i = 0U; i < SPINWIN_GFX_PALETTE_SIZE / 3U; ++i) {
        palette[i * 3U] = (uint8_t)i;
        palette[i * 3U + 1U] = (uint8_t)(i + 10U);
        palette[i * 3U + 2U] = (uint8_t)(255U - (uint8_t)i);
    }

    put_u32_le(table, 1U);
    put_u32_le(table + 4U + 0U, 0U); /* x */
    put_u32_le(table + 4U + 4U, 0U); /* y */
    put_u32_le(table + 4U + 8U, 2U); /* width */
    put_u32_le(table + 4U + 12U, 2U); /* height */

    put_u32_le(file, UINT32_C(0x47465831));
    offset = put_chunk(file, offset, UINT32_C(0x494E464F),
                       info, sizeof(info));
    offset = put_chunk(file, offset, UINT32_C(0x494D4745),
                       indexed, sizeof(indexed));
    offset = put_chunk(file, offset, UINT32_C(0x434D4150),
                       palette, sizeof(palette));
    offset = put_chunk(file, offset, UINT32_C(0x4354424C),
                       table, sizeof(table));
    offset = put_chunk(file, offset, UINT32_C(0x454E4446), NULL, 0U);
    return offset;
}

static size_t make_non8bpp_no_palette_gfx(uint8_t *file)
{
    size_t file_size = make_valid_8bpp_gfx(file);
    const size_t cmap_offset =
        4U + 8U + SPINWIN_GFX_INFO_SIZE +
        8U + 4U;
    const size_t after_cmap =
        cmap_offset + 8U + SPINWIN_GFX_PALETTE_SIZE;

    /* Remove CMAP, then declare a 16-bpp image with no palette allocation. */
    memmove(file + cmap_offset, file + after_cmap, file_size - after_cmap);
    file_size -= 8U + SPINWIN_GFX_PALETTE_SIZE;
    put_u32_le(file + 4U + 8U + 8U, 16U);
    put_u32_le(file + 4U + 8U + 20U, 0U);
    return file_size;
}

static int test_complete_8bpp_load(void)
{
    uint8_t file[TEST_FILE_CAPACITY];
    SpinWinGfxLoadedImage image;
    const size_t file_size = make_valid_8bpp_gfx(file);

    CHECK(spinwin_load_gfx_image(file, file_size, &image) == SPINWIN_GFX_OK);
    CHECK(image.width == 2U && image.height == 2U);
    CHECK(image.source_bits_per_pixel == 8U);
    CHECK(image.bits_per_pixel == 24U && image.bytes_per_pixel == 3U);
    CHECK(image.metadata_2c == 0x12345678U);
    CHECK(image.pixel_bytes == 12U);
    CHECK(image.pixels != NULL);
    CHECK(image.pixels[0] == 1U &&
          image.pixels[1] == 11U &&
          image.pixels[2] == 254U);
    CHECK(image.pixels[3] == 2U &&
          image.pixels[4] == 12U &&
          image.pixels[5] == 253U);
    CHECK(image.pixels[6] == 3U &&
          image.pixels[7] == 13U &&
          image.pixels[8] == 252U);
    CHECK(image.pixels[9] == 4U &&
          image.pixels[10] == 14U &&
          image.pixels[11] == 251U);

    /* The parsed source remains available alongside the decoded image. */
    CHECK(image.chunks.image_size == 4U);
    CHECK(image.chunks.image_data[0] == 1U);
    CHECK(image.chunks.palette_bank_count == 1U);
    CHECK(image.chunks.auxiliary_rect_count == 1U);

    spinwin_gfx_loaded_image_destroy(&image);
    CHECK(image.pixels == NULL);
    CHECK(image.chunks.image_data == NULL);
    return 0;
}

static int test_non8bpp_passthrough_and_palette_mismatch(void)
{
    uint8_t file[TEST_FILE_CAPACITY];
    SpinWinGfxLoadedImage image;
    size_t file_size = make_valid_8bpp_gfx(file);

    /* 16-bpp keeps the original IMGE bytes and needs no CMAP allocation. */
    put_u32_le(file + 4U + 8U + 8U, 16U);
    CHECK(spinwin_load_gfx_image(file, file_size, &image) == SPINWIN_GFX_OK);
    CHECK(image.width == 2U && image.height == 2U);
    CHECK(image.source_bits_per_pixel == 16U);
    CHECK(image.bits_per_pixel == 16U && image.bytes_per_pixel == 2U);
    CHECK(image.pixel_bytes == 4U);
    CHECK(image.pixels == image.chunks.image_data);
    CHECK(image.pixels[0] == 1U && image.pixels[3] == 4U);
    spinwin_gfx_loaded_image_destroy(&image);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);

    /* 16-bpp also succeeds when both INFO's count and CMAP data are absent. */
    file_size = make_non8bpp_no_palette_gfx(file);
    CHECK(spinwin_load_gfx_image(file, file_size, &image) == SPINWIN_GFX_OK);
    CHECK(image.source_bits_per_pixel == 16U);
    CHECK(image.bits_per_pixel == 16U && image.bytes_per_pixel == 2U);
    CHECK(image.pixel_bytes == 4U);
    CHECK(image.pixels == image.chunks.image_data);
    CHECK(image.chunks.palette_bank_count == 0U);
    spinwin_gfx_loaded_image_destroy(&image);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);

    /* A sub-8-bit source with a declared palette stays in its original form. */
    file_size = make_valid_8bpp_gfx(file);
    put_u32_le(file + 4U + 8U + 8U, 4U);
    CHECK(spinwin_load_gfx_image(file, file_size, &image) == SPINWIN_GFX_OK);
    CHECK(image.source_bits_per_pixel == 4U);
    CHECK(image.bits_per_pixel == 4U && image.bytes_per_pixel == 1U);
    CHECK(image.pixels == image.chunks.image_data);
    spinwin_gfx_loaded_image_destroy(&image);

    /* The 8-bpp conversion path requires a nonzero matching CMAP allocation. */
    file_size = make_valid_8bpp_gfx(file);
    put_u32_le(file + 4U + 8U + 20U, 2U); /* INFO requests two CMAP banks. */
    CHECK(spinwin_load_gfx_image(file, file_size, &image) ==
          SPINWIN_GFX_MISSING_DATA);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);

    /* Extra CMAP data exceeds the 8-bpp palette allocation declared in INFO. */
    file_size = make_valid_8bpp_gfx(file);
    {
        const size_t ctbl_offset =
            4U + 8U + SPINWIN_GFX_INFO_SIZE +
            8U + 4U +
            8U + SPINWIN_GFX_PALETTE_SIZE;
        uint8_t extra_palette[SPINWIN_GFX_PALETTE_SIZE] = {0};

        memmove(file + ctbl_offset + 8U + SPINWIN_GFX_PALETTE_SIZE,
                file + ctbl_offset, file_size - ctbl_offset);
        put_chunk(file, ctbl_offset, UINT32_C(0x434D4150),
                  extra_palette, sizeof(extra_palette));
        file_size += 8U + sizeof(extra_palette);
    }
    CHECK(spinwin_load_gfx_image(file, file_size, &image) ==
          SPINWIN_GFX_INVALID_CHUNK);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);

    /* At <= 8 bpp, the executable rejects a zero INFO palette count. */
    file_size = make_valid_8bpp_gfx(file);
    put_u32_le(file + 4U + 8U + 20U, 0U);
    CHECK(spinwin_load_gfx_image(file, file_size, &image) ==
          SPINWIN_GFX_MISSING_DATA);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);
    return 0;
}

static int test_invalid_rectangle_and_bad_arguments(void)
{
    uint8_t file[TEST_FILE_CAPACITY];
    SpinWinGfxLoadedImage image;
    const size_t file_size = make_valid_8bpp_gfx(file);

    CHECK(spinwin_load_gfx_image(NULL, file_size, &image) ==
          SPINWIN_GFX_INVALID_ARGUMENT);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);
    CHECK(spinwin_load_gfx_image(file, file_size, NULL) ==
          SPINWIN_GFX_INVALID_ARGUMENT);

    /* CTBL width is outside the two-pixel-wide image. */
    {
        const size_t ctbl_payload_offset =
            4U + 8U + SPINWIN_GFX_INFO_SIZE +
            8U + 4U +
            8U + SPINWIN_GFX_PALETTE_SIZE +
            8U;
        put_u32_le(file + ctbl_payload_offset + 4U + 8U, 3U);
    }
    CHECK(spinwin_load_gfx_image(file, file_size, &image) ==
          SPINWIN_GFX_INVALID_CHUNK);
    CHECK(image.pixels == NULL && image.chunks.image_data == NULL);
    return 0;
}

int main(void)
{
    CHECK(test_complete_8bpp_load() == 0);
    CHECK(test_non8bpp_passthrough_and_palette_mismatch() == 0);
    CHECK(test_invalid_rectangle_and_bad_arguments() == 0);
    puts("SpinWin GFX combined-loader tests: PASS");
    return 0;
}
