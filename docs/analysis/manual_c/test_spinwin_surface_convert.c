#include "spinwin_surface_convert.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8U));
}

static int test_indexed_palette_conversions(void)
{
    uint8_t source[4] = {1U, 2U, 0xEEU, 0xEEU};
    uint8_t palette[256U * 3U] = {0U};
    uint8_t dest15[6] = {0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U};
    uint8_t dest16[6] = {0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U};
    uint8_t dest24[8] = {0xA5U, 0xA5U, 0xA5U, 0xA5U,
                         0xA5U, 0xA5U, 0xA5U, 0xA5U};
    uint8_t dest32[10] = {0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U,
                          0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U};

    palette[3U] = 0xF3U; palette[4U] = 0x86U; palette[5U] = 0x1FU;
    palette[6U] = 0x12U; palette[7U] = 0xF8U; palette[8U] = 0xE7U;

    CHECK(spinwin_convert_surface_pixels(dest15, 15U, 3U, source, 8U, 2U,
                                         2U, 1U, palette, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(dest15) == (uint16_t)(((0xF3U & 0xF8U) << 7U) |
                                         ((0x86U & 0xF8U) << 2U) | (0x1FU >> 3U)));
    CHECK(read_u16(dest15 + 2U) == (uint16_t)(((0x12U & 0xF8U) << 7U) |
                                              ((0xF8U & 0xF8U) << 2U) | (0xE7U >> 3U)));
    CHECK(dest15[4] == 0xA5U && dest15[5] == 0xA5U);

    CHECK(spinwin_convert_surface_pixels(dest16, 16U, 3U, source, 8U, 2U,
                                         2U, 1U, palette, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(dest16) == (uint16_t)(((0xF3U & 0xF8U) << 8U) |
                                         ((0x86U & 0xFCU) << 3U) | (0x1FU >> 3U)));

    CHECK(spinwin_convert_surface_pixels(dest24, 24U, 2U, source, 8U, 2U,
                                         2U, 1U, palette, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dest24, (uint8_t[]){0x1FU, 0x86U, 0xF3U,
                                    0xE7U, 0xF8U, 0x12U}, 6U) == 0);
    CHECK(dest24[6] == 0xA5U && dest24[7] == 0xA5U);

    CHECK(spinwin_convert_surface_pixels(dest32, 32U, 2U, source, 8U, 2U,
                                         2U, 1U, palette, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dest32, (uint8_t[]){0x1FU, 0x86U, 0xF3U, 0U,
                                    0xE7U, 0xF8U, 0x12U, 0U}, 8U) == 0);
    CHECK(dest32[8] == 0xA5U && dest32[9] == 0xA5U);
    return 0;
}

static int test_15_and_16_bit_conversions(void)
{
    const uint8_t src15[4] = {0x43U, 0x55U, 0x00U, 0x00U};
    const uint8_t src16[4] = {0xA7U, 0x94U, 0x00U, 0x00U};
    uint8_t dst16[4] = {0U};
    uint8_t dst15[4] = {0U};
    uint8_t dst24[6] = {0U};
    uint8_t dst32[8] = {0U};
    uint8_t dst24_from_16[3] = {0U};
    uint8_t dst32_from_15[4] = {0U};

    CHECK(spinwin_convert_surface_pixels(dst16, 16U, 2U, src15, 15U, 2U,
                                         1U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(dst16) == 0xAA83U);

    CHECK(spinwin_convert_surface_pixels(dst15, 15U, 2U, src16, 16U, 2U,
                                         1U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(dst15) == 0x4A47U);

    CHECK(spinwin_convert_surface_pixels(dst24, 24U, 1U, src15, 15U, 1U,
                                         1U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dst24, (uint8_t[]){0x18U, 0x50U, 0xA8U}, 3U) == 0);

    CHECK(spinwin_convert_surface_pixels(dst32_from_15, 32U, 1U,
                                         src15, 15U, 1U, 1U, 1U,
                                         NULL, 0U) == SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dst32_from_15, (uint8_t[]){0x18U, 0x50U, 0xA8U, 0U}, 4U) == 0);

    CHECK(spinwin_convert_surface_pixels(dst24_from_16, 24U, 1U,
                                         src16, 16U, 1U, 1U, 1U,
                                         NULL, 0U) == SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dst24_from_16, (uint8_t[]){0x38U, 0x94U, 0x90U}, 3U) == 0);

    CHECK(spinwin_convert_surface_pixels(dst32, 32U, 1U, src16, 16U, 1U,
                                         1U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dst32, (uint8_t[]){0x38U, 0x94U, 0x90U, 0U}, 4U) == 0);
    return 0;
}

static int test_24_and_32_bit_conversions(void)
{
    const uint8_t source24[6] = {0xF3U, 0x86U, 0x1FU,
                                 0x12U, 0xF8U, 0xE7U};
    const uint8_t source32[8] = {0x01U, 0x23U, 0x45U, 0xAAU,
                                 0x67U, 0x89U, 0xABU, 0xCCU};
    uint8_t dest15[4] = {0U};
    uint8_t dest16[4] = {0U};
    uint8_t dest32[8] = {0U};
    uint8_t dest24[8] = {0U};

    CHECK(spinwin_convert_surface_pixels(dest15, 15U, 2U, source24, 24U, 2U,
                                         2U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(dest15) == (uint16_t)(((0xF3U & 0xF8U) << 7U) |
                                         ((0x86U & 0xF8U) << 2U) | (0x1FU >> 3U)));

    CHECK(spinwin_convert_surface_pixels(dest16, 16U, 2U, source24, 24U, 2U,
                                         2U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(dest16) == (uint16_t)(((0xF3U & 0xF8U) << 8U) |
                                         ((0x86U & 0xFCU) << 3U) | (0x1FU >> 3U)));

    CHECK(spinwin_convert_surface_pixels(dest32, 32U, 2U, source24, 24U, 2U,
                                         2U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dest32, (uint8_t[]){0x1FU, 0x86U, 0xF3U, 0U,
                                    0xE7U, 0xF8U, 0x12U, 0U}, 8U) == 0);

    CHECK(spinwin_convert_surface_pixels(dest24, 24U, 2U, source32, 32U, 2U,
                                         2U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(dest24, (uint8_t[]){0x01U, 0x23U, 0x45U,
                                    0x67U, 0x89U, 0xABU}, 6U) == 0);
    return 0;
}

static int test_pitch_padding_and_same_format(void)
{
    const uint8_t source[18] = {
        1U, 2U, 3U, 4U, 5U, 6U, 0xAAU, 0xAAU, 0xAAU,
        7U, 8U, 9U, 10U, 11U, 12U, 0xBBU, 0xBBU, 0xBBU
    };
    uint8_t destination[24];

    memset(destination, 0xCC, sizeof(destination));
    CHECK(spinwin_convert_surface_pixels(destination, 24U, 4U,
                                         source, 24U, 3U,
                                         2U, 2U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(destination, (uint8_t[]){1U, 2U, 3U, 4U, 5U, 6U}, 6U) == 0);
    CHECK(destination[6] == 0xCCU && destination[11] == 0xCCU);
    CHECK(memcmp(destination + 12U,
                 (uint8_t[]){7U, 8U, 9U, 10U, 11U, 12U}, 6U) == 0);
    CHECK(destination[18] == 0xCCU && destination[23] == 0xCCU);
    return 0;
}

static int test_conversion_pitch_padding(void)
{
    const uint8_t source[18] = {
        0xF3U, 0x86U, 0x1FU, 0x12U, 0xF8U, 0xE7U, 0xAAU, 0xAAU, 0xAAU,
        0x21U, 0x42U, 0x63U, 0x84U, 0xA5U, 0xC6U, 0xBBU, 0xBBU, 0xBBU
    };
    uint8_t destination[16];

    memset(destination, 0xCC, sizeof(destination));
    CHECK(spinwin_convert_surface_pixels(destination, 16U, 4U,
                                         source, 24U, 3U,
                                         2U, 2U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(memcmp(destination, (uint8_t[]){0x23U, 0xF4U, 0xDCU, 0x17U}, 4U) == 0);
    CHECK(destination[4] == 0xCCU && destination[7] == 0xCCU);
    CHECK(memcmp(destination + 8U,
                 (uint8_t[]){0x0CU, 0x22U, 0x38U, 0x85U}, 4U) == 0);
    CHECK(destination[12] == 0xCCU && destination[15] == 0xCCU);
    return 0;
}

static int test_error_diffusion_dispatch(void)
{
    const uint8_t source[6] = {
        0xF7U, 0x8FU, 0x27U, 0xF7U, 0x8FU, 0x27U
    };
    uint8_t destination15[8] = {0xCCU, 0xCCU, 0xCCU, 0xCCU,
                                0xCCU, 0xCCU, 0xCCU, 0xCCU};
    uint8_t destination16[8] = {0xCCU, 0xCCU, 0xCCU, 0xCCU,
                                0xCCU, 0xCCU, 0xCCU, 0xCCU};

    CHECK(spinwin_convert_surface_pixels(
              destination15, 15U, 4U, source, 24U, 2U,
              2U, 1U, NULL, 1U) == SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(destination15) == 0x7A24U);
    CHECK(read_u16(destination15 + 2U) == 0x7E45U);
    CHECK(destination15[4] == 0xCCU && destination15[7] == 0xCCU);

    CHECK(spinwin_convert_surface_pixels(
              destination16, 16U, 4U, source, 24U, 2U,
              2U, 1U, NULL, 1U) == SPINWIN_SURFACE_CONVERT_OK);
    CHECK(read_u16(destination16) == 0xF464U);
    CHECK(read_u16(destination16 + 2U) == 0xFC65U);
    CHECK(destination16[4] == 0xCCU && destination16[7] == 0xCCU);
    return 0;
}

static int test_status_and_zero_size(void)
{
    uint8_t destination[8] = {0xA5U};
    uint8_t source[8] = {0x5AU};

    CHECK(spinwin_convert_surface_pixels(NULL, 24U, 0U, NULL, 24U, 0U,
                                         0U, 10U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(spinwin_convert_surface_pixels(destination, 24U, 1U, source, 24U, 1U,
                                         1U, 1U, NULL, 1U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(spinwin_convert_surface_pixels(destination, 15U, 1U, source, 24U, 1U,
                                         1U, 1U, NULL, 1U) ==
          SPINWIN_SURFACE_CONVERT_OK);
    CHECK(spinwin_convert_surface_pixels(destination, 8U, 1U, source, 24U, 1U,
                                         1U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_UNSUPPORTED_FORMAT);
    CHECK(spinwin_convert_surface_pixels(destination, 16U, 1U, source, 8U, 1U,
                                         1U, 1U, NULL, 0U) ==
          SPINWIN_SURFACE_CONVERT_INVALID_ARGUMENT);
    CHECK(spinwin_convert_surface_pixels(destination, 16U, 1U, source, 8U, 1U,
                                         2U, 1U, source, 0U) ==
          SPINWIN_SURFACE_CONVERT_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_indexed_palette_conversions() == 0);
    CHECK(test_15_and_16_bit_conversions() == 0);
    CHECK(test_24_and_32_bit_conversions() == 0);
    CHECK(test_pitch_padding_and_same_format() == 0);
    CHECK(test_conversion_pitch_padding() == 0);
    CHECK(test_error_diffusion_dispatch() == 0);
    CHECK(test_status_and_zero_size() == 0);
    puts("SpinWin surface-conversion tests: PASS");
    return 0;
}
