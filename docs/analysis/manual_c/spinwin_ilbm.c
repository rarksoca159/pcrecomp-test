#include "spinwin_ilbm.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define IFF_FORM UINT32_C(0x464F524D)
#define IFF_ILBM UINT32_C(0x494C424D)
#define IFF_BMHD UINT32_C(0x424D4844)
#define IFF_CMAP UINT32_C(0x434D4150)
#define IFF_BODY UINT32_C(0x424F4459)
#define ILBM_BMHD_SIZE 20U
#define ILBM_PALETTE_BYTES (256U * 3U)

static uint16_t read_u16_be(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | (uint16_t)p[1]);
}

static uint32_t read_u32_be(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24U) |
           ((uint32_t)p[1] << 16U) |
           ((uint32_t)p[2] << 8U) |
           (uint32_t)p[3];
}

static int decode_byterun_body(uint8_t *destination,
                              size_t destination_size,
                              const uint8_t *source,
                              size_t source_size)
{
    size_t src = 0U;
    size_t dst = 0U;

    while (dst < destination_size) {
        uint8_t control;
        size_t count;

        if (src >= source_size) {
            return 0;
        }
        control = source[src++];

        if (control < 0x80U) {
            count = (size_t)control + 1U;
            if (count > source_size - src ||
                count > destination_size - dst) {
                return 0;
            }
            memcpy(destination + dst, source + src, count);
            src += count;
            dst += count;
        } else {
            uint8_t value;

            /* Matches the PE's count calculation: 0x100 - control + 1. */
            count = 257U - (size_t)control;
            if (src >= source_size || count > destination_size - dst) {
                return 0;
            }
            value = source[src++];
            memset(destination + dst, value, count);
            dst += count;
        }
    }

    return 1;
}

static int decode_ilbm_planar(uint8_t *pixels,
                              const uint8_t *planar,
                              uint32_t width,
                              uint32_t height,
                              uint8_t plane_count,
                              size_t row_bytes)
{
    size_t plane_row_bytes;
    size_t source_size;

    if (row_bytes > SIZE_MAX / plane_count) {
        return 0;
    }
    plane_row_bytes = row_bytes * plane_count;
    if (height != 0U && plane_row_bytes > SIZE_MAX / height) {
        return 0;
    }
    source_size = plane_row_bytes * height;
    (void)source_size;

    for (uint32_t y = 0U; y < height; ++y) {
        const uint8_t *scanline = planar + (size_t)y * plane_row_bytes;
        uint8_t *output = pixels + (size_t)y * width;

        for (uint32_t x = 0U; x < width; ++x) {
            const size_t byte_index = (size_t)x >> 3U;
            const unsigned bit_index = 7U - (x & 7U);
            uint8_t index = 0U;

            for (uint8_t plane = 0U; plane < plane_count; ++plane) {
                const uint8_t plane_byte =
                    scanline[(size_t)plane * row_bytes + byte_index];
                const uint8_t bit =
                    (uint8_t)((plane_byte >> bit_index) & 1U);
                index = (uint8_t)(index | (uint8_t)(bit << plane));
            }
            output[x] = index;
        }
    }

    return 1;
}

void spinwin_ilbm_destroy(SpinWinIlbmBitmap *bitmap)
{
    if (bitmap == NULL) {
        return;
    }
    free(bitmap->pixels);
    memset(bitmap, 0, sizeof(*bitmap));
}

int spinwin_probe_ilbm(const uint8_t *file_data, size_t file_size)
{
    if (file_data == NULL || file_size < 12U) {
        return 0;
    }

    return read_u32_be(file_data) == IFF_FORM &&
           read_u32_be(file_data + 8U) == IFF_ILBM;
}

SpinWinIlbmResult spinwin_load_ilbm(const uint8_t *file_data,
                                    size_t file_size,
                                    SpinWinIlbmBitmap *bitmap)
{
    size_t form_end;
    size_t offset;
    uint16_t width = 0U;
    uint16_t height = 0U;
    uint8_t plane_count = 0U;
    uint8_t compression = 0U;
    uint8_t palette[ILBM_PALETTE_BYTES] = {0U};
    size_t palette_bytes = 0U;
    const uint8_t *body_data = NULL;
    size_t body_size = 0U;
    int have_bmhd = 0;
    int have_cmap = 0;
    int have_body = 0;
    size_t row_bytes;
    size_t planar_size;
    size_t pixel_count;
    uint8_t *planar = NULL;
    uint8_t *pixels = NULL;

    if (file_data == NULL || bitmap == NULL) {
        return SPINWIN_ILBM_INVALID_ARGUMENT;
    }
    memset(bitmap, 0, sizeof(*bitmap));

    if (file_size < 12U) {
        return SPINWIN_ILBM_TRUNCATED;
    }
    if (read_u32_be(file_data) != IFF_FORM ||
        read_u32_be(file_data + 8U) != IFF_ILBM) {
        return SPINWIN_ILBM_NOT_SUPPORTED;
    }

    {
        const uint32_t form_length = read_u32_be(file_data + 4U);
        if (form_length < 4U) {
            return SPINWIN_ILBM_TRUNCATED;
        }
        if ((uint64_t)form_length + 8U > (uint64_t)file_size) {
            return SPINWIN_ILBM_TRUNCATED;
        }
        form_end = (size_t)form_length + 8U;
    }

    offset = 12U; /* FORM header and ILBM form type consumed. */
    while (offset < form_end) {
        uint32_t chunk_id;
        uint32_t chunk_length;
        size_t payload;
        size_t payload_end;
        size_t padded_end;

        if (form_end - offset < 8U) {
            return SPINWIN_ILBM_TRUNCATED;
        }
        chunk_id = read_u32_be(file_data + offset);
        chunk_length = read_u32_be(file_data + offset + 4U);
        payload = offset + 8U;

        if ((uint64_t)payload + chunk_length > (uint64_t)form_end) {
            return SPINWIN_ILBM_TRUNCATED;
        }
        payload_end = payload + (size_t)chunk_length;
        padded_end = payload_end + ((chunk_length & 1U) != 0U ? 1U : 0U);
        if (padded_end > form_end) {
            return SPINWIN_ILBM_TRUNCATED;
        }

        switch (chunk_id) {
        case IFF_BMHD:
            if (have_bmhd || chunk_length < ILBM_BMHD_SIZE) {
                return SPINWIN_ILBM_NOT_SUPPORTED;
            }
            width = read_u16_be(file_data + payload);
            height = read_u16_be(file_data + payload + 2U);
            plane_count = file_data[payload + 8U];
            compression = file_data[payload + 10U];
            have_bmhd = 1;
            break;

        case IFF_CMAP:
            if (have_cmap || chunk_length > ILBM_PALETTE_BYTES) {
                return SPINWIN_ILBM_NOT_SUPPORTED;
            }
            memcpy(palette, file_data + payload, (size_t)chunk_length);
            palette_bytes = (size_t)chunk_length;
            have_cmap = 1;
            break;

        case IFF_BODY:
            if (have_body) {
                return SPINWIN_ILBM_NOT_SUPPORTED;
            }
            body_data = file_data + payload;
            body_size = (size_t)chunk_length;
            have_body = 1;
            break;

        default:
            /* Unknown IFF chunks are skipped without interpretation. */
            break;
        }

        offset = padded_end;
    }

    if (!have_bmhd || !have_body) {
        return SPINWIN_ILBM_MISSING_CHUNK;
    }
    if (width == 0U || height == 0U || plane_count == 0U ||
        width > (uint16_t)INT16_MAX || height > (uint16_t)INT16_MAX) {
        return SPINWIN_ILBM_INVALID_DIMENSIONS;
    }
    if (plane_count > 8U || compression > 1U) {
        return SPINWIN_ILBM_NOT_SUPPORTED;
    }
    if (plane_count <= 8U && !have_cmap) {
        return SPINWIN_ILBM_MISSING_CHUNK;
    }

    /* ILBM stores each plane row padded to a 16-bit boundary. */
    if ((size_t)width > SIZE_MAX - 15U) {
        return SPINWIN_ILBM_INVALID_DIMENSIONS;
    }
    row_bytes = (((size_t)width + 15U) / 16U) * 2U;
    if (row_bytes > SIZE_MAX / plane_count) {
        return SPINWIN_ILBM_INVALID_DIMENSIONS;
    }
    planar_size = row_bytes * plane_count;
    if ((size_t)height > SIZE_MAX / planar_size) {
        return SPINWIN_ILBM_INVALID_DIMENSIONS;
    }
    planar_size *= (size_t)height;

    if ((size_t)width > SIZE_MAX / (size_t)height) {
        return SPINWIN_ILBM_INVALID_DIMENSIONS;
    }
    pixel_count = (size_t)width * (size_t)height;

    planar = malloc(planar_size);
    pixels = malloc(pixel_count);
    if (planar == NULL || pixels == NULL) {
        free(planar);
        free(pixels);
        return SPINWIN_ILBM_OUT_OF_MEMORY;
    }

    if (compression == 0U) {
        if (body_size < planar_size) {
            free(planar);
            free(pixels);
            return SPINWIN_ILBM_INVALID_BODY;
        }
        memcpy(planar, body_data, planar_size);
    } else {
        if (!decode_byterun_body(planar, planar_size, body_data, body_size)) {
            free(planar);
            free(pixels);
            return SPINWIN_ILBM_INVALID_BODY;
        }
    }

    if (!decode_ilbm_planar(pixels, planar, width, height,
                            plane_count, row_bytes)) {
        free(planar);
        free(pixels);
        return SPINWIN_ILBM_INVALID_BODY;
    }
    free(planar);

    bitmap->width = width;
    bitmap->height = height;
    bitmap->plane_count = plane_count;
    bitmap->compression = compression;
    bitmap->bytes_per_pixel = 1U;
    bitmap->pixel_bytes = pixel_count;
    bitmap->pixels = pixels;
    memcpy(bitmap->palette_rgb, palette, sizeof(palette));
    bitmap->palette_bytes = palette_bytes;
    return SPINWIN_ILBM_OK;
}
