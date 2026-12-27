#include "spinwin_planar_to_chunky.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static unsigned int passed;
static unsigned int failed;

static void check(const char *name, int condition)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}

static void test_two_plane_rows(void)
{
    const uint8_t source[16] = {
        0x80U, 0x40U, 0U, 0U, 0U, 0U, 0U, 0U,
        0x80U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
    };
    const uint8_t expected[4] = {1U, 2U, 1U, 0U};
    uint8_t destination[20];
    size_t source_size = 0U, destination_size = 0U, bpp = 0U;

    memset(destination, 0xA5, sizeof destination);
    check("2-plane dimensions calculate source and output extents",
          spinwin_planar_to_chunky_sizes(2U, 2U, 2U, &source_size,
                                         &destination_size, &bpp) &&
          source_size == 16U && destination_size == 20U && bpp == 1U);
    check("2-plane data converts to chunky palette indices",
          spinwin_planar_to_chunky(destination, sizeof destination, source,
                                   sizeof source, 2U, 2U, 2U) &&
          memcmp(destination, expected, sizeof expected) == 0);
    check("complete 8-pixel groups use the allocation guard",
          destination[4] == 0U && destination[9] == 0U &&
          destination[19] == 0xA5U);
}

static void test_eight_plane_rows_and_padding(void)
{
    uint8_t source[16] = {0U};
    uint8_t destination[22];
    const uint8_t expected[6] = {1U, 2U, 4U, 0x80U, 0x40U, 0x20U};

    source[0] = 0x80U;
    source[1] = 0x40U;
    source[2] = 0x20U;
    source[15U] = 0x80U;
    source[14U] = 0x40U;
    source[13U] = 0x20U;

    memset(destination, 0xCC, sizeof destination);
    check("8-plane conversion combines planes in LSB-first index order",
          spinwin_planar_to_chunky(destination, sizeof destination, source,
                                   sizeof source, 3U, 2U, 8U) &&
          memcmp(destination, expected, sizeof expected) == 0);
    check("8-plane final-row overhang stays inside the guard tail",
          destination[6] == 0U && destination[10] == 0U &&
          destination[21] == 0xCCU);
}

static void test_non_byte_aligned_width(void)
{
    uint8_t source[8] = {0U};
    const uint8_t expected[3] = {1U, 0U, 1U};
    uint8_t destination[19] = {0U};

    source[0] = 0xA0U;
    check("odd width reads the final partial source byte MSB-first",
          spinwin_planar_to_chunky(destination, sizeof destination, source,
                                   sizeof source, 3U, 1U, 1U) &&
          memcmp(destination, expected, sizeof expected) == 0);
}

static void test_multiple_output_bytes_per_pixel(void)
{
    uint8_t source[64U] = {0U};
    uint8_t destination[96U];
    size_t source_size = 0U, destination_size = 0U, bpp = 0U;

    source[0] = 0x80U;
    source[16U] = 0x80U;
    memset(destination, 0xEE, sizeof destination);
    check("nine planes require two output bytes per pixel",
          spinwin_planar_to_chunky_sizes(16U, 2U, 9U, &source_size,
                                         &destination_size, &bpp) &&
          bpp == 2U && source_size == sizeof source &&
          destination_size == sizeof destination);
    check("nine-plane conversion processes successive eight-plane groups",
          spinwin_planar_to_chunky(destination, sizeof destination, source,
                                   sizeof source, 16U, 2U, 9U) &&
          destination[0] == 1U && destination[1] == 1U &&
          destination[2] == 0U && destination[3] == 0U &&
          destination[64] == 0xEEU);
}

static void test_rejects_invalid_and_short_buffers(void)
{
    uint8_t source[8] = {0U};
    uint8_t destination[32];

    check("rejects zero dimensions", !spinwin_planar_to_chunky(
              destination, sizeof destination, source, sizeof source,
              0U, 1U, 2U));
    check("rejects zero planes", !spinwin_planar_to_chunky(
              destination, sizeof destination, source, sizeof source,
              1U, 1U, 0U));
    check("rejects undersized planar source", !spinwin_planar_to_chunky(
              destination, sizeof destination, source, 1U, 2U, 2U, 2U));
    check("rejects undersized destination including tail", !spinwin_planar_to_chunky(
              destination, 4U, source, sizeof source, 2U, 2U, 2U));
    check("rejects null arguments", !spinwin_planar_to_chunky(
              NULL, sizeof destination, source, sizeof source, 2U, 2U, 2U));
    check("rejects signed-negative dimensions", !spinwin_planar_to_chunky_sizes(
              UINT32_C(0xFFFFFFFF), 1U, 1U, NULL, NULL, NULL));
}

int main(void)
{
    test_two_plane_rows();
    test_eight_plane_rows_and_padding();
    test_non_byte_aligned_width();
    test_multiple_output_bytes_per_pixel();
    test_rejects_invalid_and_short_buffers();
    printf("Spin & Win planar-to-chunky tests: %u passed, %u failed\n",
           passed, failed);
    return failed == 0U ? 0 : 1;
}
