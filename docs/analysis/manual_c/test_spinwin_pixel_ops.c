#include "spinwin_pixel_ops.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_rgb_color_packing(void)
{
    assert(spinwin_pack_rgb_for_depth(0xFFU, 0x00U, 0xFFU, 15U) == 0x7C1FU);
    assert(spinwin_pack_rgb_for_depth(0xFFU, 0x00U, 0xFFU, 16U) == 0xF81FU);
    assert(spinwin_pack_rgb_for_depth(0x12U, 0x34U, 0x56U, 24U) == 0x123456U);
    assert(spinwin_pack_rgb_for_depth(0x12U, 0x34U, 0x56U, 32U) == 0x123456U);
    assert(spinwin_pack_rgb_for_depth(0x12U, 0x34U, 0x56U, 8U) == 0x80U);
    assert(spinwin_pack_rgb_for_depth(0x12U, 0x34U, 0x56U, 7U) == 0U);
    assert(spinwin_pack_rgb_for_depth(0x12U, 0x34U, 0x56U, 33U) == 0U);
}

static void test_mirror_16_bit_rows_with_padding(void)
{
    uint16_t pixels[2][6] = {
        {1U, 2U, 3U, 4U, 5U, 99U},
        {6U, 7U, 8U, 9U, 10U, 98U}
    };

    assert(spinwin_mirror_rect_horizontal((uint8_t *)pixels, 5U, 2U, 16U, 6U) == 1);
    assert(pixels[0][0] == 5U && pixels[0][1] == 4U && pixels[0][2] == 3U);
    assert(pixels[0][3] == 2U && pixels[0][4] == 1U && pixels[0][5] == 99U);
    assert(pixels[1][0] == 10U && pixels[1][1] == 9U && pixels[1][2] == 8U);
    assert(pixels[1][3] == 7U && pixels[1][4] == 6U && pixels[1][5] == 98U);
}

static void test_mirror_24_bit_pixels(void)
{
    uint8_t pixels[2U * 4U * 3U] = {
        1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 90U, 91U, 92U,
        11U, 12U, 13U, 14U, 15U, 16U, 17U, 18U, 19U, 93U, 94U, 95U
    };

    assert(spinwin_mirror_rect_horizontal(pixels, 3U, 2U, 24U, 4U) == 1);
    assert(memcmp(pixels, (uint8_t[]){7U,8U,9U,4U,5U,6U,1U,2U,3U,90U,91U,92U}, 12U) == 0);
    assert(memcmp(pixels + 12U, (uint8_t[]){17U,18U,19U,14U,15U,16U,11U,12U,13U,93U,94U,95U}, 12U) == 0);
}

static void test_mirror_32_bit_pixels(void)
{
    uint32_t pixels[3] = {0x11111111U, 0x22222222U, 0x33333333U};

    assert(spinwin_mirror_rect_horizontal((uint8_t *)pixels, 3U, 1U, 32U, 3U) == 1);
    assert(pixels[0] == 0x33333333U);
    assert(pixels[1] == 0x22222222U);
    assert(pixels[2] == 0x11111111U);
}

static void test_15_bit_depth_uses_two_bytes(void)
{
    uint16_t pixels[2] = {0x1234U, 0x5678U};

    assert(spinwin_mirror_rect_horizontal((uint8_t *)pixels, 2U, 1U, 15U, 2U) == 1);
    assert(pixels[0] == 0x5678U && pixels[1] == 0x1234U);
}

static void test_unsupported_depth_and_bad_stride_are_rejected(void)
{
    uint8_t pixels[4] = {1U, 2U, 3U, 4U};

    assert(spinwin_mirror_rect_horizontal(pixels, 4U, 1U, 8U, 4U) == 0);
    assert(spinwin_mirror_rect_horizontal(pixels, 3U, 1U, 24U, 2U) == 0);
    assert(memcmp(pixels, (uint8_t[]){1U,2U,3U,4U}, sizeof(pixels)) == 0);
}

static void test_8_bit_mask_uses_last_magenta_palette_entry(void)
{
    uint8_t palette[255U * 3U] = {0U};
    const uint8_t source[4] = {2U, 200U, 3U, 0U};
    uint8_t mask[4] = {0U};

    palette[2U * 3U] = 0xFFU;
    palette[2U * 3U + 2U] = 0xFFU;
    palette[200U * 3U] = 0xFFU;
    palette[200U * 3U + 2U] = 0xFFU;

    assert(spinwin_build_magenta_transparency_mask(mask, source, 4U, 1U, 8U,
                                                   palette, 0U) == 1);
    assert(mask[0] == 0xFFU);
    assert(mask[1] == 0U);
    assert(mask[2] == 0xFFU);
    assert(mask[3] == 0xFFU);
}

static void test_16_bit_mask_uses_packed_key(void)
{
    const uint8_t source[6] = {0x1FU, 0xF8U, 0x00U, 0x00U, 0x1FU, 0xF8U};
    uint8_t mask[3] = {0U};

    assert(spinwin_build_magenta_transparency_mask(mask, source, 3U, 1U, 16U,
                                                   NULL, 0xF81FU) == 1);
    assert(mask[0] == 0U && mask[1] == 0xFFU && mask[2] == 0U);
}

static void test_24_bit_mask_uses_exact_magenta(void)
{
    const uint8_t source[9] = {
        0xFFU, 0x00U, 0xFFU,
        0xFFU, 0x01U, 0xFFU,
        0x00U, 0x00U, 0x00U
    };
    uint8_t mask[3] = {0U};

    assert(spinwin_build_magenta_transparency_mask(mask, source, 3U, 1U, 24U,
                                                   NULL, 0U) == 1);
    assert(mask[0] == 0U && mask[1] == 0xFFU && mask[2] == 0xFFU);
}

static void test_invalid_inputs_are_rejected(void)
{
    uint8_t mask[1] = {17U};
    const uint8_t source[1] = {0U};

    assert(spinwin_build_magenta_transparency_mask(mask, source, 1U, 1U, 8U,
                                                   NULL, 0U) == 0);
    assert(spinwin_build_magenta_transparency_mask(mask, source, 1U, 1U, 32U,
                                                   NULL, 0U) == 0);
    assert(mask[0] == 17U);
}

int main(void)
{
    test_rgb_color_packing();
    test_mirror_16_bit_rows_with_padding();
    test_mirror_24_bit_pixels();
    test_mirror_32_bit_pixels();
    test_15_bit_depth_uses_two_bytes();
    test_unsupported_depth_and_bad_stride_are_rejected();
    test_8_bit_mask_uses_last_magenta_palette_entry();
    test_16_bit_mask_uses_packed_key();
    test_24_bit_mask_uses_exact_magenta();
    test_invalid_inputs_are_rejected();

    puts("SpinWin pixel-operation tests: PASS");
    return 0;
}
