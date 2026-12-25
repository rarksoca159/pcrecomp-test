#include "spinwin_rgb24_convert.h"

#include <assert.h>
#include <stdio.h>

static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)bytes[0] | (uint16_t)((uint16_t)bytes[1] << 8U);
}

static void test_rgb555_conversion_with_row_padding(void)
{
    const uint8_t source[2U * 3U * 3U] = {
        0xFFU, 0x00U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0U, 0U, 0U,
        0xFFU, 0U, 0U, 0U, 0xFFU, 0U, 0U, 0U, 0xFFU
    };
    uint8_t destination[2U * 4U * 2U];

    for (size_t i = 0U; i < sizeof(destination); ++i) {
        destination[i] = 0xEEU;
    }

    assert(spinwin_convert_rgb24_to_15_or_16(destination, 4U, source, 3U,
                                              3U, 2U, 15U) == 1);
    assert(read_le16(destination) == 0x7C1FU);
    assert(read_le16(destination + 2U) == 0x7FFFU);
    assert(read_le16(destination + 4U) == 0x0000U);
    assert(read_le16(destination + 8U) == 0x7C00U);
    assert(read_le16(destination + 10U) == 0x03E0U);
    assert(read_le16(destination + 12U) == 0x001FU);
    assert(destination[6U] == 0xEEU && destination[7U] == 0xEEU);
    assert(destination[14U] == 0xEEU && destination[15U] == 0xEEU);
}

static void test_rgb565_conversion(void)
{
    const uint8_t source[6] = {0xFFU, 0x00U, 0xFFU, 0x12U, 0x34U, 0x56U};
    uint8_t destination[6] = {0U, 0U, 0U, 0U, 0xAAU, 0xBBU};

    assert(spinwin_convert_rgb24_to_15_or_16(destination, 3U, source, 2U,
                                              2U, 1U, 16U) == 1);
    assert(read_le16(destination) == 0xF81FU);
    assert(read_le16(destination + 2U) == 0x11AAU);
    assert(destination[4U] == 0xAAU && destination[5U] == 0xBBU);
}

static void test_invalid_and_zero_sized_inputs(void)
{
    uint8_t destination[4] = {1U, 2U, 3U, 4U};
    const uint8_t source[3] = {0U, 0U, 0U};

    assert(spinwin_convert_rgb24_to_15_or_16(NULL, 0U, NULL, 0U,
                                              0U, 1U, 15U) == 1);
    assert(spinwin_convert_rgb24_to_15_or_16(destination, 1U, source, 1U,
                                              2U, 1U, 16U) == 0);
    assert(spinwin_convert_rgb24_to_15_or_16(destination, 1U, source, 1U,
                                              1U, 1U, 24U) == 0);
    assert(destination[0] == 1U && destination[3] == 4U);
}

int main(void)
{
    test_rgb555_conversion_with_row_padding();
    test_rgb565_conversion();
    test_invalid_and_zero_sized_inputs();

    puts("SpinWin RGB24 conversion tests: PASS");
    return 0;
}
