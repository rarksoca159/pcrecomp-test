#include "spinwin_gfx.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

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

static size_t make_gfx(uint8_t *file, int include_table, int include_end)
{
    uint8_t info[SPINWIN_GFX_INFO_SIZE];
    uint8_t image[4] = {0U, 1U, 2U, 3U};
    uint8_t palette[SPINWIN_GFX_PALETTE_SIZE];
    uint8_t table[4U + 2U * SPINWIN_GFX_AUX_RECT_SIZE];
    uint8_t end_payload[2] = {0xAAU, 0x55U};
    size_t offset = 4U;

    memset(file, 0, 2048U);
    memset(info, 0, sizeof(info));
    memset(palette, 0, sizeof(palette));
    put_u32_le(info + 0U, 2U);             /* width */
    put_u32_le(info + 4U, 2U);             /* height */
    put_u32_le(info + 8U, 8U);             /* source bpp */
    put_u32_le(info + 12U, 0xA1B2C3D4U);   /* resource +0x2C metadata */
    put_u32_le(info + 16U, 0x55667788U);   /* consumed, discarded */
    put_u32_le(info + 20U, 1U);            /* palette-bank count */
    put_u32_le(info + 24U, 0x10203040U);   /* skipped */
    put_u32_le(info + 28U, 0x50607080U);   /* skipped */
    for (size_t i = 0U; i < sizeof(palette); ++i) {
        palette[i] = (uint8_t)i;
    }

    put_u32_le(file, UINT32_C(0x47465831));
    offset = put_chunk(file, offset, UINT32_C(0x494E464F),
                       info, sizeof(info));
    offset = put_chunk(file, offset, UINT32_C(0x494D4745),
                       image, sizeof(image));
    offset = put_chunk(file, offset, UINT32_C(0x434D4150),
                       palette, sizeof(palette));

    if (include_table) {
        put_u32_le(table, 2U);
        for (size_t i = 0U; i < 20U; ++i) {
            put_u32_le(table + 4U + i * 4U, (uint32_t)(100U + i));
        }
        offset = put_chunk(file, offset, UINT32_C(0x4354424C),
                           table, sizeof(table));
    }

    if (include_end) {
        offset = put_chunk(file, offset, UINT32_C(0x454E4446),
                           end_payload, sizeof(end_payload));
    }
    return offset;
}

static int test_probe_and_basic_chunks(void)
{
    uint8_t file[2048];
    SpinWinGfxResource resource;
    const size_t size = make_gfx(file, 1, 1);

    CHECK(spinwin_probe_gfx(file, size) == 1);
    CHECK(spinwin_load_gfx_chunks(file, size, &resource) == SPINWIN_GFX_OK);
    CHECK(resource.has_info == 1 && resource.has_image == 1);
    CHECK(resource.has_end_marker == 1);
    CHECK(resource.info_fields.width == 2U);
    CHECK(resource.info_fields.height == 2U);
    CHECK(resource.info_fields.bits_per_pixel == 8U);
    CHECK(resource.info_fields.metadata_2c == 0xA1B2C3D4U);
    CHECK(resource.info_fields.discarded_dword_4 == 0x55667788U);
    CHECK(resource.info_fields.palette_bank_count == 1U);
    CHECK(resource.info_fields.skipped_dword_6 == 0x10203040U);
    CHECK(resource.info_fields.skipped_dword_7 == 0x50607080U);
    CHECK(memcmp(resource.info,
                 (uint8_t[]){2U,0U,0U,0U, 2U,0U,0U,0U,
                             8U,0U,0U,0U, 0xD4U,0xC3U,0xB2U,0xA1U,
                             0x88U,0x77U,0x66U,0x55U, 1U,0U,0U,0U,
                             0x40U,0x30U,0x20U,0x10U,
                             0x80U,0x70U,0x60U,0x50U}, 32U) == 0);
    CHECK(resource.image_size == 4U);
    CHECK(memcmp(resource.image_data, (uint8_t[]){0U,1U,2U,3U}, 4U) == 0);
    CHECK(resource.palette_bank_count == 1U);
    CHECK(resource.palette_size == SPINWIN_GFX_PALETTE_SIZE);
    CHECK(resource.palette_rgb[0] == 0U &&
          resource.palette_rgb[255] == 255U);
    CHECK(resource.auxiliary_rect_count == 2U);
    CHECK(resource.auxiliary_rects[0].fields[0] == 100U);
    CHECK(resource.auxiliary_rects[0].fields[9] == 109U);
    CHECK(resource.auxiliary_rects[1].fields[0] == 110U);
    CHECK(resource.auxiliary_rects[1].fields[9] == 119U);
    spinwin_gfx_destroy(&resource);
    CHECK(resource.image_data == NULL && resource.palette_rgb == NULL);
    return 0;
}

static int test_multiple_palette_banks_and_unknown_chunk(void)
{
    uint8_t file[2048];
    uint8_t info[SPINWIN_GFX_INFO_SIZE] = {0};
    uint8_t image[1] = {0xA5U};
    uint8_t palette0[SPINWIN_GFX_PALETTE_SIZE] = {0};
    uint8_t palette1[SPINWIN_GFX_PALETTE_SIZE];
    uint8_t unknown[3] = {0x11U, 0x22U, 0x33U};
    size_t offset = 4U;
    SpinWinGfxResource resource;

    memset(file, 0, sizeof(file));
    memset(palette1, 0x77, sizeof(palette1));
    put_u32_le(info + 20U, 2U); /* Two CMAP banks in this sample. */
    put_u32_le(file, UINT32_C(0x47465831));
    offset = put_chunk(file, offset, UINT32_C(0x494E464F),
                       info, sizeof(info));
    offset = put_chunk(file, offset, UINT32_C(0x4B4E574EU),
                       unknown, sizeof(unknown));
    offset = put_chunk(file, offset, UINT32_C(0x494D4745),
                       image, sizeof(image));
    offset = put_chunk(file, offset, UINT32_C(0x434D4150),
                       palette0, sizeof(palette0));
    offset = put_chunk(file, offset, UINT32_C(0x434D4150),
                       palette1, sizeof(palette1));
    offset = put_chunk(file, offset, UINT32_C(0x454E4446), NULL, 0U);

    CHECK(spinwin_load_gfx_chunks(file, offset, &resource) == SPINWIN_GFX_OK);
    CHECK(resource.info_fields.palette_bank_count == 2U);
    CHECK(resource.palette_bank_count == 2U);
    CHECK(resource.palette_size == 2U * SPINWIN_GFX_PALETTE_SIZE);
    CHECK(resource.palette_rgb[SPINWIN_GFX_PALETTE_SIZE] == 0x77U);
    spinwin_gfx_destroy(&resource);
    return 0;
}

static int test_bad_lengths_and_missing_required_chunks(void)
{
    uint8_t file[2048];
    SpinWinGfxResource resource;
    size_t size = make_gfx(file, 0, 1);

    CHECK(spinwin_probe_gfx(NULL, size) == 0);
    CHECK(spinwin_probe_gfx(file, 3U) == 0);
    CHECK(spinwin_load_gfx_chunks(NULL, size, &resource) ==
          SPINWIN_GFX_INVALID_ARGUMENT);
    CHECK(spinwin_load_gfx_chunks(file, 3U, &resource) ==
          SPINWIN_GFX_TRUNCATED);

    put_u32_le(file + 4U + 4U, UINT32_MAX);
    CHECK(spinwin_load_gfx_chunks(file, size, &resource) ==
          SPINWIN_GFX_TRUNCATED);

    size = make_gfx(file, 0, 0);
    CHECK(spinwin_load_gfx_chunks(file, size, &resource) ==
          SPINWIN_GFX_MISSING_DATA);

    size = make_gfx(file, 0, 1);
    put_u32_le(file + 4U + 4U, 31U); /* INFO must be exactly 32 bytes. */
    CHECK(spinwin_load_gfx_chunks(file, size, &resource) ==
          SPINWIN_GFX_INVALID_CHUNK);
    return 0;
}

static int test_invalid_ctbl_payload(void)
{
    uint8_t file[2048];
    uint8_t info[SPINWIN_GFX_INFO_SIZE] = {0};
    uint8_t image[1] = {0U};
    uint8_t palette[SPINWIN_GFX_PALETTE_SIZE] = {0};
    uint8_t table[7] = {0};
    size_t offset = 4U;
    SpinWinGfxResource resource;

    put_u32_le(file, UINT32_C(0x47465831));
    offset = put_chunk(file, offset, UINT32_C(0x494E464F),
                       info, sizeof(info));
    offset = put_chunk(file, offset, UINT32_C(0x494D4745),
                       image, sizeof(image));
    offset = put_chunk(file, offset, UINT32_C(0x434D4150),
                       palette, sizeof(palette));
    put_u32_le(table, 1U); /* Claims one 40-byte record, but no record bytes. */
    offset = put_chunk(file, offset, UINT32_C(0x4354424C),
                       table, sizeof(table));
    offset = put_chunk(file, offset, UINT32_C(0x454E4446), NULL, 0U);

    CHECK(spinwin_load_gfx_chunks(file, offset, &resource) ==
          SPINWIN_GFX_INVALID_CHUNK);
    return 0;
}

int main(void)
{
    CHECK(test_probe_and_basic_chunks() == 0);
    CHECK(test_multiple_palette_banks_and_unknown_chunk() == 0);
    CHECK(test_bad_lengths_and_missing_required_chunks() == 0);
    CHECK(test_invalid_ctbl_payload() == 0);
    puts("SpinWin GFX chunk-parser tests: PASS");
    return 0;
}
