#include "spinwin_pixel_convert.h"

#include <stddef.h>

static uint16_t load_u16le(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void store_u16le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static uint32_t bytes_per_pixel(uint32_t bpp)
{
    return (bpp + 7U) / 8U;
}

static int supported_bpp(uint32_t bpp)
{
    return bpp == 8U || bpp == 15U || bpp == 16U ||
           bpp == 24U || bpp == 32U;
}

static int supported_conversion(uint32_t source_bpp, uint32_t destination_bpp)
{
    if (source_bpp == destination_bpp) return supported_bpp(source_bpp);

    switch (source_bpp) {
    case 8U:
        return destination_bpp == 15U || destination_bpp == 16U ||
               destination_bpp == 24U || destination_bpp == 32U;
    case 15U:
        return destination_bpp == 16U || destination_bpp == 24U ||
               destination_bpp == 32U;
    case 16U:
        return destination_bpp == 15U || destination_bpp == 24U ||
               destination_bpp == 32U;
    case 24U:
        return destination_bpp == 15U || destination_bpp == 16U ||
               destination_bpp == 32U;
    case 32U:
        return destination_bpp == 24U;
    default:
        return 0;
    }
}

static void expand_palette_pixel(
    uint8_t *dst, uint32_t destination_bpp,
    const uint8_t *palette, uint8_t index)
{
    const uint8_t *rgb = palette + (uint32_t)index * 3U;
    uint32_t pixel;

    switch (destination_bpp) {
    case 15U:
        pixel = ((uint32_t)(rgb[0] & 0xF8U) << 7) +
                ((uint32_t)(rgb[1] & 0xF8U) << 2) +
                ((uint32_t)rgb[2] >> 3);
        store_u16le(dst, pixel);
        break;
    case 16U:
        pixel = ((uint32_t)(rgb[0] & 0xF8U) << 8) +
                ((uint32_t)(rgb[1] & 0xFCU) << 3) +
                ((uint32_t)rgb[2] >> 3);
        store_u16le(dst, pixel);
        break;
    case 24U:
        dst[0] = rgb[2];
        dst[1] = rgb[1];
        dst[2] = rgb[0];
        break;
    case 32U:
        dst[0] = rgb[2];
        dst[1] = rgb[1];
        dst[2] = rgb[0];
        dst[3] = 0U;
        break;
    default:
        break;
    }
}

static void convert_15_pixel(uint8_t *dst, uint32_t destination_bpp,
                             const uint8_t *src)
{
    const uint32_t pixel = load_u16le(src);
    uint32_t converted;

    switch (destination_bpp) {
    case 16U:
        converted = ((pixel & UINT32_C(0x7FE0)) << 1) +
                    (pixel & UINT32_C(0x001F));
        store_u16le(dst, converted);
        break;
    case 24U:
    case 32U:
        dst[0] = (uint8_t)((pixel & 0x001FU) << 3);
        dst[1] = (uint8_t)((pixel >> 2) & 0xF8U);
        dst[2] = (uint8_t)((pixel >> 7) & 0xF8U);
        if (destination_bpp == 32U) dst[3] = 0U;
        break;
    default:
        break;
    }
}

static void convert_16_pixel(uint8_t *dst, uint32_t destination_bpp,
                             const uint8_t *src)
{
    const uint32_t pixel = load_u16le(src);
    uint32_t converted;

    switch (destination_bpp) {
    case 15U:
        converted = ((pixel >> 1) & UINT32_C(0x7FE0)) +
                    (pixel & UINT32_C(0x001F));
        store_u16le(dst, converted);
        break;
    case 24U:
    case 32U:
        dst[0] = (uint8_t)((pixel & 0x001FU) << 3);
        dst[1] = (uint8_t)((pixel >> 3) & 0xFCU);
        dst[2] = (uint8_t)((pixel >> 8) & 0xF8U);
        if (destination_bpp == 32U) dst[3] = 0U;
        break;
    default:
        break;
    }
}

static void convert_24_pixel(uint8_t *dst, uint32_t destination_bpp,
                             const uint8_t *src)
{
    uint32_t converted;

    switch (destination_bpp) {
    case 15U:
        converted = ((uint32_t)(src[0] & 0xF8U) << 7) +
                    ((uint32_t)(src[1] & 0xF8U) << 2) +
                    ((uint32_t)src[2] >> 3);
        store_u16le(dst, converted);
        break;
    case 16U:
        converted = ((uint32_t)(src[0] & 0xF8U) << 8) +
                    ((uint32_t)(src[1] & 0xFCU) << 3) +
                    ((uint32_t)src[2] >> 3);
        store_u16le(dst, converted);
        break;
    case 32U:
        converted = ((uint32_t)src[0] << 16) +
                    ((uint32_t)src[1] << 8) + src[2];
        dst[0] = (uint8_t)converted;
        dst[1] = (uint8_t)(converted >> 8);
        dst[2] = (uint8_t)(converted >> 16);
        dst[3] = (uint8_t)(converted >> 24);
        break;
    default:
        break;
    }
}

int spinwin_pixel_convert(const SpinWinPixelConvert *input)
{
    const uint32_t dst_bpp = input ? input->destination_bpp : 0U;
    const uint32_t src_bpp = input ? input->source_bpp : 0U;
    const uint32_t dst_bytes = bytes_per_pixel(dst_bpp);
    const uint32_t src_bytes = bytes_per_pixel(src_bpp);

    if (input == NULL || input->destination == NULL || input->source == NULL ||
        input->width == 0U || input->height == 0U ||
        input->destination_pitch < input->width ||
        input->source_pitch < input->width ||
        !supported_conversion(src_bpp, dst_bpp) ||
        (src_bpp == 8U && dst_bpp != 8U && input->palette_rgb == NULL))
        return 0;

    for (uint32_t y = 0U; y < input->height; ++y) {
        uint8_t *dst = input->destination +
            (size_t)y * input->destination_pitch * dst_bytes;
        const uint8_t *src = input->source +
            (size_t)y * input->source_pitch * src_bytes;

        if (src_bpp == dst_bpp) {
            /* REP MOVSD followed by REP MOVSB: forward byte-copy order. */
            const size_t row_bytes = (size_t)input->width * src_bytes;
            for (size_t i = 0U; i < row_bytes; ++i) dst[i] = src[i];
            continue;
        }

        for (uint32_t x = 0U; x < input->width; ++x) {
            uint8_t *pixel_dst = dst + (size_t)x * dst_bytes;
            const uint8_t *pixel_src = src + (size_t)x * src_bytes;

            switch (src_bpp) {
            case 8U:
                expand_palette_pixel(pixel_dst, dst_bpp,
                                     input->palette_rgb, pixel_src[0]);
                break;
            case 15U:
                convert_15_pixel(pixel_dst, dst_bpp, pixel_src);
                break;
            case 16U:
                convert_16_pixel(pixel_dst, dst_bpp, pixel_src);
                break;
            case 24U:
                convert_24_pixel(pixel_dst, dst_bpp, pixel_src);
                break;
            case 32U:
                /* The PE's 32-to-24 path drops byte 3 and copies the first
                 * three bytes in their existing order. */
                pixel_dst[0] = pixel_src[0];
                pixel_dst[1] = pixel_src[1];
                pixel_dst[2] = pixel_src[2];
                break;
            default:
                return 0;
            }
        }
    }
    return 1;
}
