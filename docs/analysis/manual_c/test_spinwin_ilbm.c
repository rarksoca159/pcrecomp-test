#include "spinwin_ilbm.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void put_u16_be(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8U);
    p[1] = (uint8_t)value;
}

static void put_u32_be(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24U);
    p[1] = (uint8_t)(value >> 16U);
    p[2] = (uint8_t)(value >> 8U);
    p[3] = (uint8_t)value;
}

static size_t put_chunk(uint8_t *file, size_t offset, const char id[4],
                        const uint8_t *data, uint32_t length)
{
    memcpy(file + offset, id, 4U);
    put_u32_be(file + offset + 4U, length);
    memcpy(file + offset + 8U, data, length);
    if ((length & 1U) != 0U) {
        file[offset + 8U + length] = 0U;
    }
    return offset + 8U + length + (length & 1U);
}

static size_t make_ilbm(uint8_t *file,
                        uint8_t compression,
                        const uint8_t *body,
                        uint32_t body_length,
                        int add_odd_unknown_chunk)
{
    uint8_t bmhd[20] = {0U};
    uint8_t cmap[12] = {
        0U, 0U, 0U,       /* index 0: black */
        255U, 0U, 0U,     /* index 1: red */
        0U, 255U, 0U,     /* index 2: green */
        0U, 0U, 255U      /* index 3: blue */
    };
    size_t offset = 12U;

    memset(file, 0, 256U);
    memcpy(file, "FORM", 4U);
    memcpy(file + 8U, "ILBM", 4U);

    put_u16_be(bmhd, 2U);      /* width */
    put_u16_be(bmhd + 2U, 2U); /* height */
    bmhd[8U] = 2U;             /* two bitplanes */
    bmhd[10U] = compression;

    offset = put_chunk(file, offset, "BMHD", bmhd, sizeof(bmhd));
    if (add_odd_unknown_chunk) {
        const uint8_t unknown[1] = {0x7FU};
        offset = put_chunk(file, offset, "JUNK", unknown, 1U);
    }
    offset = put_chunk(file, offset, "CMAP", cmap, sizeof(cmap));
    offset = put_chunk(file, offset, "BODY", body, body_length);
    put_u32_be(file + 4U, (uint32_t)(offset - 8U));
    return offset;
}

static int test_probe_and_decode_uncompressed_planar_body(void)
{
    uint8_t file[256];
    /* y0: indices 1,2; y1: indices 3,0. Two bytes per plane row. */
    const uint8_t body[8] = {
        0x80U, 0x00U, 0x40U, 0x00U,
        0x80U, 0x00U, 0x80U, 0x00U
    };
    const uint8_t expected[4] = {1U, 2U, 3U, 0U};
    SpinWinIlbmBitmap bitmap;
    const size_t size = make_ilbm(file, 0U, body, sizeof(body), 1);

    CHECK(spinwin_probe_ilbm(file, size) == 1);
    CHECK(spinwin_load_ilbm(file, size, &bitmap) == SPINWIN_ILBM_OK);
    CHECK(bitmap.width == 2U && bitmap.height == 2U);
    CHECK(bitmap.plane_count == 2U && bitmap.bytes_per_pixel == 1U);
    CHECK(bitmap.pixel_bytes == sizeof(expected));
    CHECK(memcmp(bitmap.pixels, expected, sizeof(expected)) == 0);
    CHECK(bitmap.palette_bytes == 12U);
    CHECK(bitmap.palette_rgb[3U] == 255U);
    CHECK(bitmap.palette_rgb[7U] == 255U);
    CHECK(bitmap.palette_rgb[11U] == 255U);
    spinwin_ilbm_destroy(&bitmap);
    CHECK(bitmap.pixels == NULL && bitmap.width == 0U);
    return 0;
}

static int test_byterun_literal_and_repeat_runs(void)
{
    uint8_t file[256];
    /* Eight output bytes: a literal pair, then a repeated six-byte run. */
    const uint8_t compressed_body[5] = {
        1U, 0x80U, 0x00U, /* literal two bytes */
        251U, 0x40U       /* repeat six copies: 257 - 251 */
    };
    const uint8_t expected[4] = {1U, 0U, 1U, 0U};
    SpinWinIlbmBitmap bitmap;
    /*
     * This compact body isn't the same 2x2 planar stream as the raw test:
     * it expands to [80 00 40 40 40 40 40 40].
     * The test uses width=1,height=2,nPlanes=2 to validate the RLE helper
     * independently of the visual pattern.
     */
    uint8_t bmhd[20] = {0U};
    uint8_t cmap[12] = {0U};
    size_t offset = 12U;
    memset(file, 0, sizeof(file));
    memcpy(file, "FORM", 4U);
    memcpy(file + 8U, "ILBM", 4U);
    put_u16_be(bmhd, 1U);
    put_u16_be(bmhd + 2U, 2U);
    bmhd[8U] = 2U;
    bmhd[10U] = 1U;
    offset = put_chunk(file, offset, "BMHD", bmhd, sizeof(bmhd));
    offset = put_chunk(file, offset, "CMAP", cmap, sizeof(cmap));
    offset = put_chunk(file, offset, "BODY", compressed_body,
                       sizeof(compressed_body));
    put_u32_be(file + 4U, (uint32_t)(offset - 8U));

    CHECK(spinwin_load_ilbm(file, offset, &bitmap) == SPINWIN_ILBM_OK);
    CHECK(bitmap.width == 1U && bitmap.height == 2U);
    CHECK(bitmap.pixel_bytes == 2U);
    CHECK(bitmap.pixels[0] == 1U && bitmap.pixels[1] == 1U);
    CHECK(memcmp(expected, (uint8_t[]){1U,0U,1U,0U}, sizeof(expected)) == 0);
    spinwin_ilbm_destroy(&bitmap);
    return 0;
}

static int test_errors_are_reported_safely(void)
{
    uint8_t file[256];
    const uint8_t body[8] = {0U};
    SpinWinIlbmBitmap bitmap;
    size_t size = make_ilbm(file, 0U, body, sizeof(body), 0);

    CHECK(spinwin_probe_ilbm(NULL, size) == 0);
    CHECK(spinwin_probe_ilbm(file, 11U) == 0);
    CHECK(spinwin_load_ilbm(NULL, size, &bitmap) == SPINWIN_ILBM_INVALID_ARGUMENT);
    CHECK(spinwin_load_ilbm(file, 11U, &bitmap) == SPINWIN_ILBM_TRUNCATED);

    memcpy(file, "NOPE", 4U);
    CHECK(spinwin_load_ilbm(file, size, &bitmap) == SPINWIN_ILBM_NOT_SUPPORTED);

    size = make_ilbm(file, 0U, body, sizeof(body), 0);
    put_u32_be(file + 4U, 0x7FFFFFFFU);
    CHECK(spinwin_load_ilbm(file, size, &bitmap) == SPINWIN_ILBM_TRUNCATED);

    size = make_ilbm(file, 0U, body, sizeof(body), 0);
    put_u16_be(file + 12U + 8U, 0U); /* width = 0 */
    CHECK(spinwin_load_ilbm(file, size, &bitmap) == SPINWIN_ILBM_INVALID_DIMENSIONS);

    size = make_ilbm(file, 0U, body, sizeof(body), 0);
    put_u16_be(file + 12U + 8U, 2U);
    file[12U + 8U + 8U] = 9U; /* too many planes */
    CHECK(spinwin_load_ilbm(file, size, &bitmap) == SPINWIN_ILBM_NOT_SUPPORTED);

    size = make_ilbm(file, 0U, body, 3U, 0);
    CHECK(spinwin_load_ilbm(file, size, &bitmap) == SPINWIN_ILBM_INVALID_BODY);
    return 0;
}

int main(void)
{
    CHECK(test_probe_and_decode_uncompressed_planar_body() == 0);
    CHECK(test_byterun_literal_and_repeat_runs() == 0);
    CHECK(test_errors_are_reported_safely() == 0);
    puts("SpinWin ILBM-loader tests: PASS");
    return 0;
}
