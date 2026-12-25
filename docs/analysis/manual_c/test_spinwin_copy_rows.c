#include "spinwin_copy_rows.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_copy_24_bit_rows_with_different_pitches(void)
{
    const uint8_t source[2U * 5U * 3U] = {
        1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U, 11U, 12U, 13U, 14U, 15U,
        21U, 22U, 23U, 24U, 25U, 26U, 27U, 28U, 29U, 30U, 31U, 32U, 33U, 34U, 35U
    };
    uint8_t destination[2U * 6U * 3U];

    memset(destination, 0xEE, sizeof(destination));
    assert(spinwin_copy_rows_same_format(destination, 6U, source, 5U,
                                          4U, 2U, 24U) == 1);
    assert(memcmp(destination, source, 12U) == 0);
    assert(memcmp(destination + 18U, source + 15U, 12U) == 0);
    assert(destination[12U] == 0xEEU && destination[17U] == 0xEEU);
    assert(destination[30U] == 0xEEU && destination[35U] == 0xEEU);
}

static void test_copy_16_bit_rows(void)
{
    const uint16_t source[2U * 4U] = {
        0x1001U, 0x1002U, 0x1003U, 0x1004U,
        0x2001U, 0x2002U, 0x2003U, 0x2004U
    };
    uint16_t destination[2U * 5U];

    for (size_t i = 0U; i < 10U; ++i) {
        destination[i] = 0xEEEEU;
    }

    assert(spinwin_copy_rows_same_format((uint8_t *)destination, 5U,
                                         (const uint8_t *)source, 4U,
                                         4U, 2U, 16U) == 1);
    assert(memcmp(destination, source, 4U * sizeof(uint16_t)) == 0);
    assert(memcmp(destination + 5U, source + 4U,
                  4U * sizeof(uint16_t)) == 0);
    assert(destination[4] == 0xEEEEU && destination[9] == 0xEEEEU);
}

static void test_copy_8_and_32_bit_pixels(void)
{
    const uint8_t source8[6] = {1U, 2U, 3U, 4U, 90U, 91U};
    uint8_t destination8[8] = {0U};
    const uint32_t source32[4] = {11U, 22U, 33U, 44U};
    uint32_t destination32[5] = {0U};

    assert(spinwin_copy_rows_same_format(destination8, 4U, source8, 6U,
                                         4U, 1U, 8U) == 1);
    assert(memcmp(destination8, source8, 4U) == 0);

    assert(spinwin_copy_rows_same_format((uint8_t *)destination32, 5U,
                                         (const uint8_t *)source32, 4U,
                                         4U, 1U, 32U) == 1);
    assert(memcmp(destination32, source32, sizeof(source32)) == 0);
}

static void test_15_bit_uses_two_bytes(void)
{
    const uint16_t source[3] = {0x7C00U, 0x03E0U, 0x001FU};
    uint16_t destination[3] = {0U};

    assert(spinwin_copy_rows_same_format((uint8_t *)destination, 3U,
                                         (const uint8_t *)source, 3U,
                                         3U, 1U, 15U) == 1);
    assert(memcmp(destination, source, sizeof(source)) == 0);
}

static void test_zero_size_and_invalid_inputs(void)
{
    uint8_t bytes[4] = {1U, 2U, 3U, 4U};

    assert(spinwin_copy_rows_same_format(NULL, 0U, NULL, 0U,
                                         0U, 5U, 24U) == 1);
    assert(spinwin_copy_rows_same_format(bytes, 2U, bytes, 2U,
                                         3U, 1U, 16U) == 0);
    assert(spinwin_copy_rows_same_format(bytes, 1U, bytes, 1U,
                                         1U, 1U, 7U) == 0);
    assert(spinwin_copy_rows_same_format(bytes, 1U, bytes, 1U,
                                         1U, 1U, 33U) == 0);
    assert(spinwin_copy_rows_same_format(NULL, 1U, bytes, 1U,
                                         1U, 1U, 8U) == 0);
    assert(bytes[0] == 1U && bytes[3] == 4U);
}

int main(void)
{
    test_copy_24_bit_rows_with_different_pitches();
    test_copy_16_bit_rows();
    test_copy_8_and_32_bit_pixels();
    test_15_bit_uses_two_bytes();
    test_zero_size_and_invalid_inputs();

    puts("SpinWin copy-row tests: PASS");
    return 0;
}
