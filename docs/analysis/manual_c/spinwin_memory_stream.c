#include "spinwin_memory_stream.h"

#include <string.h>

static int stream_has_bytes(const SpinWinMemoryStream *stream, size_t count)
{
    return stream != NULL && stream->offset <= stream->size &&
           count <= stream->size - stream->offset;
}

static uint16_t load_u16_le(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] |
                      (uint16_t)((uint16_t)bytes[1] << 8U));
}

static uint32_t load_u32_le(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8U) |
           ((uint32_t)bytes[2] << 16U) |
           ((uint32_t)bytes[3] << 24U);
}

SpinWinMemoryStreamResult spinwin_memory_stream_init(
    SpinWinMemoryStream *stream,
    const uint8_t *data,
    size_t size,
    unsigned byte_order_mode)
{
    if (stream == NULL || (data == NULL && size != 0U)) {
        return SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT;
    }
    if (byte_order_mode > 1U) {
        return SPINWIN_MEMORY_STREAM_INVALID_BYTE_ORDER;
    }

    stream->data = data;
    stream->size = size;
    stream->offset = 0U;
    stream->byte_order_mode = byte_order_mode;
    return SPINWIN_MEMORY_STREAM_OK;
}

SpinWinMemoryStreamResult spinwin_memory_stream_read_u8(
    SpinWinMemoryStream *stream,
    uint8_t *value)
{
    if (stream == NULL || value == NULL || stream->data == NULL) {
        return SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT;
    }
    if (!stream_has_bytes(stream, 1U)) {
        return SPINWIN_MEMORY_STREAM_END_OF_DATA;
    }

    *value = stream->data[stream->offset];
    ++stream->offset;
    return SPINWIN_MEMORY_STREAM_OK;
}

SpinWinMemoryStreamResult spinwin_memory_stream_read_u16(
    SpinWinMemoryStream *stream,
    uint16_t *value)
{
    uint16_t raw;

    if (stream == NULL || value == NULL || stream->data == NULL) {
        return SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT;
    }
    if (!stream_has_bytes(stream, 2U)) {
        return SPINWIN_MEMORY_STREAM_END_OF_DATA;
    }

    raw = load_u16_le(stream->data + stream->offset);
    *value = stream->byte_order_mode == 0U
                 ? raw
                 : (uint16_t)((raw >> 8U) | (raw << 8U));
    stream->offset += 2U;
    return SPINWIN_MEMORY_STREAM_OK;
}

SpinWinMemoryStreamResult spinwin_memory_stream_read_u32(
    SpinWinMemoryStream *stream,
    uint32_t *value)
{
    uint32_t raw;

    if (stream == NULL || value == NULL || stream->data == NULL) {
        return SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT;
    }
    if (!stream_has_bytes(stream, 4U)) {
        return SPINWIN_MEMORY_STREAM_END_OF_DATA;
    }

    raw = load_u32_le(stream->data + stream->offset);
    *value = stream->byte_order_mode == 0U
                 ? raw
                 : ((raw & UINT32_C(0x000000FF)) << 24U) |
                   ((raw & UINT32_C(0x0000FF00)) << 8U) |
                   ((raw & UINT32_C(0x00FF0000)) >> 8U) |
                   ((raw & UINT32_C(0xFF000000)) >> 24U);
    stream->offset += 4U;
    return SPINWIN_MEMORY_STREAM_OK;
}

SpinWinMemoryStreamResult spinwin_memory_stream_read_raw_u32(
    SpinWinMemoryStream *stream,
    uint32_t *value)
{
    if (stream == NULL || value == NULL || stream->data == NULL) {
        return SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT;
    }
    if (!stream_has_bytes(stream, 4U)) {
        return SPINWIN_MEMORY_STREAM_END_OF_DATA;
    }

    *value = load_u32_le(stream->data + stream->offset);
    stream->offset += 4U;
    return SPINWIN_MEMORY_STREAM_OK;
}

SpinWinMemoryStreamResult spinwin_memory_stream_read_bytes(
    SpinWinMemoryStream *stream,
    uint8_t *destination,
    size_t byte_count)
{
    if (stream == NULL || (destination == NULL && byte_count != 0U) ||
        (stream->data == NULL && byte_count != 0U)) {
        return SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT;
    }
    if (!stream_has_bytes(stream, byte_count)) {
        return SPINWIN_MEMORY_STREAM_END_OF_DATA;
    }

    if (byte_count != 0U) {
        memcpy(destination, stream->data + stream->offset, byte_count);
    }
    stream->offset += byte_count;
    return SPINWIN_MEMORY_STREAM_OK;
}

SpinWinMemoryStreamResult spinwin_memory_stream_skip(
    SpinWinMemoryStream *stream,
    size_t byte_count)
{
    if (stream == NULL) {
        return SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT;
    }
    if (!stream_has_bytes(stream, byte_count)) {
        return SPINWIN_MEMORY_STREAM_END_OF_DATA;
    }

    stream->offset += byte_count;
    return SPINWIN_MEMORY_STREAM_OK;
}
