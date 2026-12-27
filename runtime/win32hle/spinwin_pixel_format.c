#include "spinwin_pixel_format.h"

uint32_t spinwin_pixel_format_pack_rgb(
    uint32_t red, uint32_t green, uint32_t blue, uint32_t format)
{
    uint32_t packed;

    switch (format) {
    case 8U:
        return UINT32_C(0x80);

    case 15U: /* RGB555 */
        packed = (red & UINT32_C(0xFFFFFFF8)) << 5;
        packed += (green & UINT32_C(0xFFFFFF00)) |
                  (green & UINT32_C(0xF8));
        return (packed << 2) + (uint32_t)((int32_t)blue >> 3);

    case 16U: /* RGB565 */
        packed = (red & UINT32_C(0xFFFFFFF8)) << 5;
        packed += (green & UINT32_C(0xFFFFFF00)) |
                  (green & UINT32_C(0xFC));
        return (packed << 3) + (uint32_t)((int32_t)blue >> 3);

    case 24U: /* packed R, G, B bytes; no alpha byte */
    case 32U: /* same three-byte packing despite the format label */
        packed = (red << 8) + green;
        return (packed << 8) + blue;

    default:
        return 0U;
    }
}
