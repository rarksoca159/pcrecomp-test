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
int main(void)
{
    uint8_t source[64] = {0};
    uint8_t destination[64];
    SpinWinRgb555Dither p;
    memset(destination, 0xCC, sizeof destination);
    source[0] = 255U;
    p.destination = destination; p.destination_pitch = 1U;
    p.source_rgb = source; p.source_pitch = 1U; p.width = 1U; p.height = 1U;
    check("single red pixel packs as RGB555",
          spinwin_rgb555_dither(&p) && read_u16le(destination) == 0x7C00U);
    memset(source, 127, 12U); memset(destination, 0xCC, sizeof destination);
    p.destination_pitch = 2U; p.source_pitch = 2U; p.width = 2U; p.height = 2U;
    check("two-row dithering alternates scan direction",
          spinwin_rgb555_dither(&p) && read_u16le(destination) == 0x3DEFU &&
          read_u16le(destination + 2U) == 0x4210U &&
          read_u16le(destination + 4U) == 0x4210U &&
          read_u16le(destination + 6U) == 0x4210U);
    memset(source, 0xEE, sizeof source);
    memset(source, 0, 6U); memset(source + 9U, 0, 6U);
    memset(destination, 0xA5, sizeof destination);
    p.destination_pitch = 3U; p.source_pitch = 3U; p.width = 2U; p.height = 2U;
    check("source and destination row padding is preserved",
          spinwin_rgb555_dither(&p) && read_u16le(destination) == 0U &&
          read_u16le(destination + 2U) == 0U && destination[4] == 0xA5U &&
          destination[5] == 0xA5U && read_u16le(destination + 6U) == 0U &&
          read_u16le(destination + 8U) == 0U && destination[10] == 0xA5U &&
          destination[11] == 0xA5U);
    p.destination_pitch = 1U;
    check("rejects destination pitch smaller than width",
          !spinwin_rgb555_dither(&p));
    p.destination_pitch = 3U; p.source_pitch = 1U;
    check("rejects source pitch smaller than width",
          !spinwin_rgb555_dither(&p));
    check("rejects null input", !spinwin_rgb555_dither(NULL));
    printf("Spin & Win RGB555 dithering tests: %u passed, %u failed\n",
           6U - failures, failures);
    return failures == 0U ? 0 : 1;
}
