#ifndef SPINWIN_MEMORY_STREAM_H
#define SPINWIN_MEMORY_STREAM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * sub_0040FC50 / sub_0040FF30 / sub_0040FEF0 / sub_0040FE90 and the
 * sub_004101xx cursor helpers share this in-memory stream mode. The PE marks
 * it with stream handle 0x00101010 and reads from a shared buffer/cursor.
 *
 * This host view is deliberately limited to that memory-backed mode. It is
 * not the file-backed CRT stream object opened by sub_0040FB60.
 */
typedef struct SpinWinMemoryStream {
    const uint8_t *data;
    size_t size;
    size_t offset;
    unsigned byte_order_mode; /* 0: little-endian, 1: big-endian numeric reads. */
} SpinWinMemoryStream;

typedef enum SpinWinMemoryStreamResult {
    SPINWIN_MEMORY_STREAM_OK = 0,
    SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT = 1,
    SPINWIN_MEMORY_STREAM_END_OF_DATA = 2,
    SPINWIN_MEMORY_STREAM_INVALID_BYTE_ORDER = 3
} SpinWinMemoryStreamResult;

/* Initializes a memory-backed stream at offset zero. */
SpinWinMemoryStreamResult spinwin_memory_stream_init(
    SpinWinMemoryStream *stream,
    const uint8_t *data,
    size_t size,
    unsigned byte_order_mode);

/* Numeric reads correspond to the PE's endian-aware word/DWORD helpers. */
SpinWinMemoryStreamResult spinwin_memory_stream_read_u8(
    SpinWinMemoryStream *stream,
    uint8_t *value);
SpinWinMemoryStreamResult spinwin_memory_stream_read_u16(
    SpinWinMemoryStream *stream,
    uint16_t *value);
SpinWinMemoryStreamResult spinwin_memory_stream_read_u32(
    SpinWinMemoryStream *stream,
    uint32_t *value);

/*
 * Raw DWORD read corresponds to sub_0040FD00: it reads the x86 little-endian
 * DWORD without applying the stream's numeric byte-order mode.
 */
SpinWinMemoryStreamResult spinwin_memory_stream_read_raw_u32(
    SpinWinMemoryStream *stream,
    uint32_t *value);

/* Byte-block read is unaffected by the numeric byte-order mode. */
SpinWinMemoryStreamResult spinwin_memory_stream_read_bytes(
    SpinWinMemoryStream *stream,
    uint8_t *destination,
    size_t byte_count);

/* Skip operations correspond to sub_004100F0 / 410110 / 410140 / 410170. */
SpinWinMemoryStreamResult spinwin_memory_stream_skip(
    SpinWinMemoryStream *stream,
    size_t byte_count);

#ifdef __cplusplus
}
#endif

#endif
