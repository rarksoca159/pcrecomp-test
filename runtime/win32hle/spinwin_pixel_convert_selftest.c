#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "spinwin_pixel_convert.h"

static unsigned int failures;

static void check(const char *name, int passed)
{
    if (!passed) {
        printf("FAIL: %s\n", name);
        ++failures;
    }
}

static SpinWinPixelConvert make_input(
    uint8_t *dst, uint32_t dst_bpp, uint32_t dst_pitch,
    const uint8_t *src, uint32_t src_bpp, uint32_t src_pitch,
    uint32_t width, uint32_t height, const uint8_t *palette)
{
    SpinWinPixelConvert p;
    p.destination = dst;
    p.destination_bpp = dst_bpp;
    p.destination_pitch = dst_pitch;
    p.source = src;
    p.source_bpp = src_bpp;
    p.source_pitch = src_pitch;
    p.width = width;
    p.height = height;
    p.palette_rgb = palette;
    return p;
}

int main(void)
{
    uint8_t palette[256U * 3U] = {0};
    uint8_t src[64] = {0};
    uint8_t dst[128];
    SpinWinPixelConvert p;

    palette[3] = 0xF8U;
    palette[4] = 0x80U;
    palette[5] = 0x40U;
    palette[6] = 0x12U;
    palette[7] = 0x34U;
    palette[8] = 0x56U;

    src[0] = 1U;
    memset(dst, 0xCC, sizeof dst);
    p = make_input(dst, 15U, 1U, src, 8U, 1U, 1U, 1U, palette);
    check("8-bit palette to RGB555", spinwin_pixel_convert(&p) &&
          dst[0] == 0x08U && dst[1] == 0x7EU);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 16U;
    check("8-bit palette to RGB565", spinwin_pixel_convert(&p) &&
          dst[0] == 0x08U && dst[1] == 0xFCU);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 24U;
    check("8-bit palette to 24-bit reverses palette channel order",
          spinwin_pixel_convert(&p) &&
          dst[0] == 0x40U && dst[1] == 0x80U && dst[2] == 0xF8U);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 32U;
    check("8-bit palette to 32-bit appends a zero byte",
          spinwin_pixel_convert(&p) && dst[0] == 0x40U &&
          dst[1] == 0x80U && dst[2] == 0xF8U && dst[3] == 0U);

    src[0] = 0x08U;
    src[1] = 0x7EU;
    memset(dst, 0xCC, sizeof dst);
    p = make_input(dst, 16U, 1U, src, 15U, 1U, 1U, 1U, NULL);
    check("RGB555 to RGB565", spinwin_pixel_convert(&p) &&
          dst[0] == 0x08U && dst[1] == 0xFCU);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 24U;
    check("RGB555 to 24-bit expands channels by shifting", spinwin_pixel_convert(&p) &&
          dst[0] == 0x40U && dst[1] == 0x80U && dst[2] == 0xF8U);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 32U;
    check("RGB555 to 32-bit adds zero fourth byte", spinwin_pixel_convert(&p) &&
          dst[0] == 0x40U && dst[1] == 0x80U && dst[2] == 0xF8U && dst[3] == 0U);

    src[0] = 0x08U;
    src[1] = 0xFCU;
    memset(dst, 0xCC, sizeof dst);
    p = make_input(dst, 15U, 1U, src, 16U, 1U, 1U, 1U, NULL);
    check("RGB565 to RGB555", spinwin_pixel_convert(&p) &&
          dst[0] == 0x08U && dst[1] == 0x7EU);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 24U;
    check("RGB565 to 24-bit expands channels", spinwin_pixel_convert(&p) &&
          dst[0] == 0x40U && dst[1] == 0x80U && dst[2] == 0xF8U);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 32U;
    check("RGB565 to 32-bit appends zero fourth byte", spinwin_pixel_convert(&p) &&
          dst[0] == 0x40U && dst[1] == 0x80U && dst[2] == 0xF8U && dst[3] == 0U);

    src[0] = 0xF8U;
    src[1] = 0x80U;
    src[2] = 0x40U;
    memset(dst, 0xCC, sizeof dst);
    p = make_input(dst, 15U, 1U, src, 24U, 1U, 1U, 1U, NULL);
    check("24-bit to RGB555", spinwin_pixel_convert(&p) &&
          dst[0] == 0x08U && dst[1] == 0x7EU);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 16U;
    check("24-bit to RGB565", spinwin_pixel_convert(&p) &&
          dst[0] == 0x08U && dst[1] == 0xFCU);

    memset(dst, 0xCC, sizeof dst);
    p.destination_bpp = 32U;
    check("24-bit to 32-bit reverses bytes into PE dword layout",
          spinwin_pixel_convert(&p) && dst[0] == 0x40U &&
          dst[1] == 0x80U && dst[2] == 0xF8U && dst[3] == 0U);

    src[0] = 0x11U;
    src[1] = 0x22U;
    src[2] = 0x33U;
    src[3] = 0x44U;
    memset(dst, 0xCC, sizeof dst);
    p = make_input(dst, 24U, 1U, src, 32U, 1U, 1U, 1U, NULL);
    check("32-bit to 24-bit drops only the fourth byte",
          spinwin_pixel_convert(&p) && dst[0] == 0x11U &&
          dst[1] == 0x22U && dst[2] == 0x33U);

    /* Two rows with independently padded source and destination pitches. */
    src[0] = 0x01U; src[1] = 0x02U; src[2] = 0xEEU;
    src[3] = 0x03U; src[4] = 0x04U;
    memset(dst, 0xCC, sizeof dst);
    p = make_input(dst, 8U, 3U, src, 8U, 3U, 2U, 2U, NULL);
    check("same-depth copy respects both row pitches",
          spinwin_pixel_convert(&p) && dst[0] == 1U && dst[1] == 2U &&
          dst[2] == 0xCCU && dst[3] == 3U && dst[4] == 4U &&
          dst[5] == 0xCCU);

    /* Unsupported pair does not scribble a destination row. */
    memset(dst, 0xA5, sizeof dst);
    p = make_input(dst, 16U, 1U, src, 32U, 1U, 1U, 1U, NULL);
    check("unsupported 32-to-16 pair leaves destination unchanged",
          !spinwin_pixel_convert(&p) && dst[0] == 0xA5U && dst[1] == 0xA5U);

    p = make_input(dst, 24U, 0U, src, 32U, 1U, 1U, 1U, NULL);
    check("destination pitch smaller than width is rejected",
          !spinwin_pixel_convert(&p));

    p = make_input(dst, 24U, 1U, src, 8U, 1U, 1U, 1U, NULL);
    check("indexed conversion requires a palette",
          !spinwin_pixel_convert(&p));

    if (failures != 0U) {
        printf("Spin & Win pixel-conversion tests: %u failed\n", failures);
        return 1;
    }
    puts("Spin & Win pixel-conversion tests: 17 passed");
    return 0;
}
