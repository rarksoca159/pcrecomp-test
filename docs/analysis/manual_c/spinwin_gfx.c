#include "spinwin_gfx.h"

#include <stdlib.h>
#include <string.h>

#define GFX_MAGIC UINT32_C(0x47465831)
#define GFX_CHUNK_INFO UINT32_C(0x494E464F)
#define GFX_CHUNK_IMAGE UINT32_C(0x494D4745)
#define GFX_CHUNK_PALETTE UINT32_C(0x434D4150)
#define GFX_CHUNK_TABLE UINT32_C(0x4354424C)
#define GFX_CHUNK_END UINT32_C(0x454E4446)

static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8U) |
           ((uint32_t)p[2] << 16U) |
           ((uint32_t)p[3] << 24U);
}

static void decode_info(const uint8_t *data, SpinWinGfxInfo *info)
{
    info->width = read_u32_le(data);
    info->height = read_u32_le(data + 4U);
    info->bits_per_pixel = read_u32_le(data + 8U);
    info->metadata_2c = read_u32_le(data + 12U);
    info->discarded_dword_4 = read_u32_le(data + 16U);
    info->palette_bank_count = read_u32_le(data + 20U);
    info->skipped_dword_6 = read_u32_le(data + 24U);
    info->skipped_dword_7 = read_u32_le(data + 28U);
}

void spinwin_gfx_destroy(SpinWinGfxResource *resource)
{
    if (resource == NULL) {
        return;
    }

    free(resource->image_data);
    free(resource->palette_rgb);
    free(resource->auxiliary_rects);
    memset(resource, 0, sizeof(*resource));
}

int spinwin_probe_gfx(const uint8_t *file_data, size_t file_size)
{
    return file_data != NULL &&
           file_size >= 4U &&
           read_u32_le(file_data) == GFX_MAGIC;
}

static SpinWinGfxResult append_palette_bank(SpinWinGfxResource *resource,
                                            const uint8_t *data,
                                            size_t length)
{
    uint8_t *new_palette;

    if (length != SPINWIN_GFX_PALETTE_SIZE ||
        resource->palette_size > SIZE_MAX - SPINWIN_GFX_PALETTE_SIZE) {
        return SPINWIN_GFX_INVALID_CHUNK;
    }

    new_palette = realloc(resource->palette_rgb,
                          resource->palette_size + SPINWIN_GFX_PALETTE_SIZE);
    if (new_palette == NULL) {
        return SPINWIN_GFX_OUT_OF_MEMORY;
    }

    memcpy(new_palette + resource->palette_size,
           data, SPINWIN_GFX_PALETTE_SIZE);
    resource->palette_rgb = new_palette;
    resource->palette_size += SPINWIN_GFX_PALETTE_SIZE;
    ++resource->palette_bank_count;
    return SPINWIN_GFX_OK;
}

static SpinWinGfxResult append_auxiliary_records(
    SpinWinGfxResource *resource,
    const uint8_t *data,
    size_t length)
{
    uint32_t count32;
    size_t count;
    size_t record_bytes;
    SpinWinGfxAuxiliaryRect *records;

    if (length < 4U) {
        return SPINWIN_GFX_INVALID_CHUNK;
    }

    count32 = read_u32_le(data);
    count = (size_t)count32;
    if (count > (SIZE_MAX - 4U) / SPINWIN_GFX_AUX_RECT_SIZE) {
        return SPINWIN_GFX_INVALID_CHUNK;
    }
    record_bytes = count * SPINWIN_GFX_AUX_RECT_SIZE;

    /* The original reader consumes one count DWORD and ten DWORDs per entry. */
    if (length != 4U + record_bytes ||
        count > SIZE_MAX - resource->auxiliary_rect_count) {
        return SPINWIN_GFX_INVALID_CHUNK;
    }
    if (count == 0U) {
        return SPINWIN_GFX_OK;
    }
    if (resource->auxiliary_rect_count + count >
        SIZE_MAX / sizeof(*records)) {
        return SPINWIN_GFX_INVALID_CHUNK;
    }

    records = realloc(resource->auxiliary_rects,
                      (resource->auxiliary_rect_count + count) *
                          sizeof(*records));
    if (records == NULL) {
        return SPINWIN_GFX_OUT_OF_MEMORY;
    }

    resource->auxiliary_rects = records;
    for (size_t i = 0U; i < count; ++i) {
        const uint8_t *record_data =
            data + 4U + i * SPINWIN_GFX_AUX_RECT_SIZE;
        SpinWinGfxAuxiliaryRect *record =
            &resource->auxiliary_rects[resource->auxiliary_rect_count + i];

        for (size_t field = 0U;
             field < SPINWIN_GFX_AUX_RECT_DWORDS;
             ++field) {
            record->fields[field] = read_u32_le(record_data + field * 4U);
        }
    }

    resource->auxiliary_rect_count += count;
    return SPINWIN_GFX_OK;
}

SpinWinGfxResult spinwin_load_gfx_chunks(const uint8_t *file_data,
                                         size_t file_size,
                                         SpinWinGfxResource *resource)
{
    size_t offset = 4U;
    int saw_end = 0;
    SpinWinGfxResult result;

    if (file_data == NULL || resource == NULL) {
        return SPINWIN_GFX_INVALID_ARGUMENT;
    }
    memset(resource, 0, sizeof(*resource));

    if (file_size < 4U) {
        return SPINWIN_GFX_TRUNCATED;
    }
    if (read_u32_le(file_data) != GFX_MAGIC) {
        return SPINWIN_GFX_NOT_SUPPORTED;
    }

    while (offset < file_size) {
        uint32_t chunk_id;
        uint32_t chunk_length32;
        size_t chunk_length;
        size_t payload;
        const uint8_t *chunk_data;

        if (file_size - offset < 8U) {
            result = SPINWIN_GFX_TRUNCATED;
            goto fail;
        }

        chunk_id = read_u32_le(file_data + offset);
        chunk_length32 = read_u32_le(file_data + offset + 4U);
        chunk_length = (size_t)chunk_length32;
        payload = offset + 8U;

        if (chunk_length > file_size - payload) {
            result = SPINWIN_GFX_TRUNCATED;
            goto fail;
        }
        chunk_data = file_data + payload;

        switch (chunk_id) {
        case GFX_CHUNK_INFO:
            if (resource->has_info ||
                chunk_length != SPINWIN_GFX_INFO_SIZE) {
                result = SPINWIN_GFX_INVALID_CHUNK;
                goto fail;
            }
            memcpy(resource->info, chunk_data, SPINWIN_GFX_INFO_SIZE);
            decode_info(chunk_data, &resource->info_fields);
            resource->has_info = 1;
            break;

        case GFX_CHUNK_IMAGE:
            if (resource->has_image) {
                result = SPINWIN_GFX_INVALID_CHUNK;
                goto fail;
            }
            if (chunk_length != 0U) {
                resource->image_data = malloc(chunk_length);
                if (resource->image_data == NULL) {
                    result = SPINWIN_GFX_OUT_OF_MEMORY;
                    goto fail;
                }
                memcpy(resource->image_data, chunk_data, chunk_length);
            }
            resource->image_size = chunk_length;
            resource->has_image = 1;
            break;

        case GFX_CHUNK_PALETTE:
            result = append_palette_bank(resource, chunk_data, chunk_length);
            if (result != SPINWIN_GFX_OK) {
                goto fail;
            }
            break;

        case GFX_CHUNK_TABLE:
            result = append_auxiliary_records(resource, chunk_data,
                                              chunk_length);
            if (result != SPINWIN_GFX_OK) {
                goto fail;
            }
            break;

        case GFX_CHUNK_END:
            /* The PE skips the declared end-marker payload before stopping. */
            resource->has_end_marker = 1;
            saw_end = 1;
            offset = payload + chunk_length;
            goto finished;

        default:
            /* Mirrors sub_00410170: skip unknown payload by its DWORD length. */
            break;
        }

        offset = payload + chunk_length;
    }

finished:
    if (!resource->has_info || !resource->has_image ||
        resource->palette_bank_count == 0U || !saw_end) {
        result = SPINWIN_GFX_MISSING_DATA;
        goto fail;
    }

    return SPINWIN_GFX_OK;

fail:
    spinwin_gfx_destroy(resource);
    return result;
}
