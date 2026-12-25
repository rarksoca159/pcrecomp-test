#include "spinwin_error_diffusion.h"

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

static uint16_t pack_555(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((uint16_t)(r & 0xF8U) << 7U) |
                      ((uint16_t)(g & 0xF8U) << 2U) |
                      ((uint16_t)b >> 3U));
}

static uint16_t pack_565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((uint16_t)(r & 0xF8U) << 8U) |
                      ((uint16_t)(g & 0xFCU) << 3U) |
                      ((uint16_t)b >> 3U));
}

static int test_single_pixel_quantization(void)
{
    const uint8_t source[3] = {0xF3U, 0x86U, 0x1FU};
    uint8_t destination[4] = {0xCCU, 0xCCU, 0xCCU, 0xCCU};

    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              destination, 1U, source, 1U, 1U, 1U, 15U) == 1);
    CHECK(read_u16(destination) == pack_555(0xF3U, 0x86U, 0x1FU));
    CHECK(destination[2] == 0xCCU && destination[3] == 0xCCU);

    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              destination, 1U, source, 1U, 1U, 1U, 16U) == 1);
    CHECK(read_u16(destination) == pack_565(0xF3U, 0x86U, 0x1FU));
    return 0;
}

static int test_horizontal_error_diffusion(void)
{
    /* The first pixel's discarded low bits brighten the unprocessed neighbor. */
    const uint8_t source[6] = {
        0xF7U, 0x8FU, 0x27U,
        0xF7U, 0x8FU, 0x27U
    };
    uint8_t destination[8] = {0xCCU, 0xCCU, 0xCCU, 0xCCU,
                              0xCCU, 0xCCU, 0xCCU, 0xCCU};

    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              destination, 4U, source, 2U, 2U, 1U, 15U) == 1);
    CHECK(read_u16(destination) == pack_555(0xF7U, 0x8FU, 0x27U));
    CHECK(read_u16(destination + 2U) == 0x7E45U);
    CHECK(destination[4] == 0xCCU && destination[7] == 0xCCU);
    return 0;
}

static int test_serpentine_rows_and_pitch(void)
{
    const uint8_t source[18] = {
        0xF7U, 0x8FU, 0x27U, 0xE9U, 0x7DU, 0x31U, 0xAAU, 0xAAU, 0xAAU,
        0xF1U, 0x8BU, 0x2FU, 0xD5U, 0x71U, 0x39U, 0xBBU, 0xBBU, 0xBBU
    };
    uint8_t destination[20];

    memset(destination, 0xCC, sizeof(destination));
    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              destination, 5U, source, 3U, 2U, 2U, 16U) == 1);
    CHECK(read_u16(destination) == pack_565(0xF7U, 0x8FU, 0x27U));
    CHECK(read_u16(destination + 2U) == 0xEBE6U);
    CHECK(read_u16(destination + 10U) == 0xF466U);
    CHECK(read_u16(destination + 12U) == 0xD387U);
    CHECK(destination[4] == 0xCCU && destination[9] == 0xCCU);
    CHECK(destination[14] == 0xCCU && destination[19] == 0xCCU);
    return 0;
}

static int test_inputs(void)
{
    uint8_t source[3] = {1U, 2U, 3U};
    uint8_t destination[2] = {0U, 0U};

    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              NULL, 0U, NULL, 0U, 0U, 1U, 15U) == 1);
    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              destination, 1U, source, 1U, 1U, 1U, 24U) == 0);
    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              destination, 0U, source, 1U, 1U, 1U, 15U) == 0);
    CHECK(spinwin_error_diffuse_rgb24_to_15_or_16(
              destination, 1U, source, 0U, 1U, 1U, 15U) == 0);
    return 0;
}

int main(void)
{
    CHECK(test_single_pixel_quantization() == 0);
    CHECK(test_horizontal_error_diffusion() == 0);
    CHECK(test_serpentine_rows_and_pitch() == 0);
    CHECK(test_inputs() == 0);
    puts("SpinWin error-diffusion tests: PASS");
    return 0;
}
