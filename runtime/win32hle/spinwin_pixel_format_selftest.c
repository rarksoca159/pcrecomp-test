#include <stdint.h>
#include <stdio.h>

#include "spinwin_pixel_format.h"

static unsigned int failures;

static void check(const char *name, int passed)
{
    if (!passed) {
        printf("FAIL: %s\n", name);
        ++failures;
    }
}

int main(void)
{
    check("format 8 returns the PE's fixed 0x80 pixel",
          spinwin_pixel_format_pack_rgb(0x12U, 0x34U, 0x56U, 8U) == 0x80U);
    check("format 15 packs RGB555",
          spinwin_pixel_format_pack_rgb(255U, 128U, 64U, 15U) == 0x7E08U);
    check("format 16 packs RGB565",
          spinwin_pixel_format_pack_rgb(255U, 128U, 64U, 16U) == 0xFC08U);
    check("format 24 packs RGB byte order without alpha",
          spinwin_pixel_format_pack_rgb(0x12U, 0x34U, 0x56U, 24U) ==
              0x00123456U);
    check("format 32 uses the same packed RGB path",
          spinwin_pixel_format_pack_rgb(0x12U, 0x34U, 0x56U, 32U) ==
              0x00123456U);
    check("format 15 preserves upper green bits used by AND AL",
          spinwin_pixel_format_pack_rgb(0U, 0x123456FFU, 0U, 15U) ==
              (0x123456F8U << 2));
    check("format 16 preserves upper green bits used by AND AL",
          spinwin_pixel_format_pack_rgb(0U, 0x123456FFU, 0U, 16U) ==
              (0x123456FCU << 3));
    check("blue channel uses arithmetic right shift by three",
          spinwin_pixel_format_pack_rgb(0U, 0U, 0xFFFFFFF8U, 15U) ==
              (uint32_t)((int32_t)0xFFFFFFF8U >> 3));
    check("24-bit packing wraps with 32-bit x86 arithmetic",
          spinwin_pixel_format_pack_rgb(0xFFFFFFFFU, 2U, 3U, 24U) ==
              ((0xFFFFFF02U << 8) + 3U));
    check("format 7 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 7U) == 0U);
    check("format 9 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 9U) == 0U);
    check("format 14 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 14U) == 0U);
    check("format 17 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 17U) == 0U);
    check("format 23 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 23U) == 0U);
    check("format 25 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 25U) == 0U);
    check("format 31 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 31U) == 0U);
    check("format 33 is unsupported",
          spinwin_pixel_format_pack_rgb(1U, 2U, 3U, 33U) == 0U);

    if (failures != 0U) {
        printf("Spin & Win pixel-format tests: %u failed\n", failures);
        return 1;
    }
    puts("Spin & Win pixel-format tests: 17 passed");
    return 0;
}
