#include "spinwin_rgb555_dither.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static unsigned int failures;
static void check(const char *name, int passed)
{
    if (!passed) { printf("FAIL: %s\n", name); ++failures; }
}
static uint16_t read_u16le(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static int convert(uint8_t r, uint8_t g, uint8_t b, uint16_t expected)
{
    uint8_t source[3] = {r, g, b};
    uint8_t destination[2] = {0xCCU, 0xCCU};
    SpinWinRgb555Dither p;
    p.destination = destination; p.destination_pitch = 1U;
    p.source_rgb = source; p.source_pitch = 1U; p.width = 1U; p.height = 1U;
    return spinwin_rgb565_dither(&p) && read_u16le(destination) == expected;
}
int main(void)
{
    uint8_t source[64] = {0};
    uint8_t destination[64];
    SpinWinRgb555Dither p;
    check("solid red packs as RGB565", convert(255U, 0U, 0U, 0xF800U));
    check("solid green uses six output bits", convert(0U, 255U, 0U, 0x07E0U));
    check("solid blue packs as RGB565", convert(0U, 0U, 255U, 0x001FU));
    check("white packs as all RGB565 bits", convert(255U, 255U, 255U, 0xFFFFU));
    memset(source, 0, sizeof source);
    memset(source, 127, 12U);
    memset(destination, 0xA5, sizeof destination);
    p.destination = destination; p.destination_pitch = 3U;
    p.source_rgb = source; p.source_pitch = 3U; p.width = 2U; p.height = 2U;
    check("RGB565 dithering respects row pitches and padding",
          spinwin_rgb565_dither(&p) && destination[4] == 0xA5U &&
          destination[5] == 0xA5U && destination[10] == 0xA5U &&
          destination[11] == 0xA5U);
    p.destination_pitch = 1U;
    check("rejects destination pitch smaller than width",
          !spinwin_rgb565_dither(&p));
    p.destination_pitch = 3U; p.source_pitch = 1U;
    check("rejects source pitch smaller than width",
          !spinwin_rgb565_dither(&p));
    check("rejects null input", !spinwin_rgb565_dither(NULL));
    printf("Spin & Win RGB565 dithering tests: %u passed, %u failed\n",
           8U - failures, failures);
    return failures == 0U ? 0 : 1;
}
