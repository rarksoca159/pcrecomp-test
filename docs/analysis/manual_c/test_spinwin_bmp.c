#include "spinwin_bmp.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void write_u16_le(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8U);
}

static void write_u32_le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8U);
    p[2] = (uint8_t)(value >> 16U);
    p[3] = (uint8_t)(value >> 24U);
}

static void make_header(uint8_t *data, uint32_t width, uint32_t height,
                        uint16_t bpp, uint32_t pixel_offset)
{
    memset(data, 0, 54U);
    write_u16_le(data, 0x4D42U);
    write_u32_le(data + 2U, 54U);
    write_u32_le(data + 10U, pixel_offset);
    write_u32_le(data + 14U, 40U);
    write_u32_le(data + 18U, width);
    write_u32_le(data + 22U, height);
    write_u16_le(data + 26U, 1U);
    write_u16_le(data + 28U, bpp);
    write_u32_le(data + 34U, width * height * 3U);
}

static int test_probe_checks_signature_and_24_bpp(void)
{
    uint8_t data[54];
    make_header(data, 2U, 1U, 24U, 54U);
    CHECK(spinwin_probe_bmp24(data, sizeof(data)) == 1);
    write_u16_le(data, 0x1234U);
    CHECK(spinwin_probe_bmp24(data, sizeof(data)) == 0);
    write_u16_le(data, 0x4D42U);
    write_u16_le(data + 28U, 16U);
    CHECK(spinwin_probe_bmp24(data, sizeof(data)) == 0);
    CHECK(spinwin_probe_bmp24(data, 29U) == 0);
    CHECK(spinwin_probe_bmp24(NULL, sizeof(data)) == 0);
    return 0;
}

static int test_load_reorders_bgr_and_flips_bottom_up_rows(void)
{
    uint8_t file[54U + 2U * 2U * 3U];
    SpinWinBitmap bitmap;
    const uint8_t expected[12] = {
        255U, 255U, 255U,  /* top-left white */
        255U, 0U, 0U,      /* top-right red */
        0U, 0U, 255U,      /* bottom-left blue */
        0U, 255U, 0U       /* bottom-right green */
    };
    make_header(file, 2U, 2U, 24U, 54U);

    /* File order is bottom row first, BGR triplets. */
    const uint8_t bgr[12] = {
        255U, 0U, 0U,      /* blue */
        0U, 255U, 0U,      /* green */
        255U, 255U, 255U,  /* white */
        0U, 0U, 255U       /* red */
    };
    memcpy(file + 54U, bgr, sizeof(bgr));

    CHECK(spinwin_load_bmp24(file, sizeof(file), &bitmap) == SPINWIN_BMP_OK);
    CHECK(bitmap.width == 2U && bitmap.height == 2U);
    CHECK(bitmap.bits_per_pixel == 24U && bitmap.bytes_per_pixel == 3U);
    CHECK(bitmap.pixel_bytes == sizeof(expected));
    CHECK(memcmp(bitmap.pixels, expected, sizeof(expected)) == 0);
    spinwin_bitmap_destroy(&bitmap);
    CHECK(bitmap.pixels == NULL && bitmap.width == 0U);
    return 0;
}

static int test_ignores_bf_off_bits_and_dib_extension(void)
{
    uint8_t file[54U + 4U + 3U];
    SpinWinBitmap bitmap;
    const uint8_t expected[3] = {9U, 8U, 7U};
    make_header(file, 1U, 1U, 24U, 58U);
    /* The extension bytes and declared pixel offset are ignored. */
    file[54U] = 7U;
    file[55U] = 8U;
    file[56U] = 9U;
    file[57U] = 0xEEU;
    file[58U] = 1U;
    file[59U] = 2U;
    file[60U] = 3U;

    CHECK(spinwin_load_bmp24(file, sizeof(file), &bitmap) == SPINWIN_BMP_OK);
    CHECK(memcmp(bitmap.pixels, expected, sizeof(expected)) == 0);
    spinwin_bitmap_destroy(&bitmap);
    return 0;
}

static int test_does_not_skip_bmp_row_padding(void)
{
    uint8_t file[54U + 8U];
    SpinWinBitmap bitmap;
    make_header(file, 1U, 2U, 24U, 54U);
    /* A standard 1-pixel-wide BMP row has one pad byte after each BGR triple. */
    const uint8_t bytes[8] = {
        1U, 2U, 3U, 0xEEU, /* bottom pixel BGR + pad */
        4U, 5U, 6U, 0xDDU  /* top pixel BGR + pad */
    };
    memcpy(file + 54U, bytes, sizeof(bytes));

    CHECK(spinwin_load_bmp24(file, sizeof(file), &bitmap) == SPINWIN_BMP_OK);
    /* Original code treats the first pad byte as the next row's blue channel. */
    CHECK(bitmap.pixels[0] == 5U && bitmap.pixels[1] == 4U && bitmap.pixels[2] == 0xEEU);
    CHECK(bitmap.pixels[3] == 3U && bitmap.pixels[4] == 2U && bitmap.pixels[5] == 1U);
    spinwin_bitmap_destroy(&bitmap);
    return 0;
}

static int test_invalid_and_truncated_inputs_are_safe(void)
{
    uint8_t file[54U + 3U];
    SpinWinBitmap bitmap;
    make_header(file, 1U, 1U, 24U, 54U);
    file[54U] = 1U; file[55U] = 2U; file[56U] = 3U;

    CHECK(spinwin_load_bmp24(NULL, sizeof(file), &bitmap) == SPINWIN_BMP_INVALID_ARGUMENT);
    CHECK(spinwin_load_bmp24(file, sizeof(file), NULL) == SPINWIN_BMP_INVALID_ARGUMENT);
    CHECK(spinwin_load_bmp24(file, 53U, &bitmap) == SPINWIN_BMP_TRUNCATED);
    CHECK(spinwin_load_bmp24(file, 55U, &bitmap) == SPINWIN_BMP_TRUNCATED);

    make_header(file, 0U, 1U, 24U, 54U);
    CHECK(spinwin_load_bmp24(file, sizeof(file), &bitmap) == SPINWIN_BMP_INVALID_DIMENSIONS);
    make_header(file, UINT32_MAX, 1U, 24U, 54U);
    CHECK(spinwin_load_bmp24(file, sizeof(file), &bitmap) == SPINWIN_BMP_INVALID_DIMENSIONS);
    make_header(file, 1U, 1U, 16U, 54U);
    CHECK(spinwin_load_bmp24(file, sizeof(file), &bitmap) == SPINWIN_BMP_NOT_SUPPORTED);
    return 0;
}

int main(void)
{
    CHECK(test_probe_checks_signature_and_24_bpp() == 0);
    CHECK(test_load_reorders_bgr_and_flips_bottom_up_rows() == 0);
    CHECK(test_ignores_bf_off_bits_and_dib_extension() == 0);
    CHECK(test_does_not_skip_bmp_row_padding() == 0);
    CHECK(test_invalid_and_truncated_inputs_are_safe() == 0);
    puts("SpinWin BMP-loader tests: PASS");
    return 0;
}
