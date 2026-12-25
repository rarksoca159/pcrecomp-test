#include "spinwin_memory_stream.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_little_endian_numeric_reads(void)
{
    const uint8_t data[] = {0x34U, 0x12U, 0x78U, 0x56U,
                            0x34U, 0x12U, 0xAAU};
    SpinWinMemoryStream stream;
    uint16_t word = 0U;
    uint32_t dword = 0U;
    uint8_t byte = 0U;

    CHECK(spinwin_memory_stream_init(&stream, data, sizeof(data), 0U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(spinwin_memory_stream_read_u16(&stream, &word) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(word == 0x1234U && stream.offset == 2U);
    CHECK(spinwin_memory_stream_read_u32(&stream, &dword) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(dword == 0x12345678U && stream.offset == 6U);
    CHECK(spinwin_memory_stream_read_u8(&stream, &byte) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(byte == 0xAAU && stream.offset == 7U);
    return 0;
}

static int test_big_endian_numeric_reads(void)
{
    const uint8_t data[] = {0x46U, 0x4FU, 0x52U, 0x4DU,
                            0x12U, 0x34U, 0x56U, 0x78U};
    SpinWinMemoryStream stream;
    uint16_t word = 0U;
    uint32_t dword = 0U;

    CHECK(spinwin_memory_stream_init(&stream, data, sizeof(data), 1U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(spinwin_memory_stream_read_u32(&stream, &dword) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(dword == UINT32_C(0x464F524D));
    CHECK(spinwin_memory_stream_read_u16(&stream, &word) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(word == 0x1234U && stream.offset == sizeof(data));
    return 0;
}

static int test_raw_dword_ignores_byte_order_mode(void)
{
    const uint8_t data[] = {0x31U, 0x58U, 0x46U, 0x47U};
    SpinWinMemoryStream stream;
    uint32_t value = 0U;

    CHECK(spinwin_memory_stream_init(&stream, data, sizeof(data), 1U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(spinwin_memory_stream_read_raw_u32(&stream, &value) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(value == UINT32_C(0x47465831));
    CHECK(stream.offset == sizeof(data));
    return 0;
}

static int test_block_read_and_skip(void)
{
    const uint8_t data[] = {0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U};
    uint8_t copy[3] = {0U};
    SpinWinMemoryStream stream;

    CHECK(spinwin_memory_stream_init(&stream, data, sizeof(data), 1U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(spinwin_memory_stream_skip(&stream, 1U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(spinwin_memory_stream_read_bytes(&stream, copy, sizeof(copy)) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(memcmp(copy, (uint8_t[]){1U, 2U, 3U}, sizeof(copy)) == 0);
    CHECK(spinwin_memory_stream_skip(&stream, 2U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(stream.offset == 6U);
    CHECK(spinwin_memory_stream_skip(&stream, 3U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(stream.offset == sizeof(data));
    return 0;
}

static int test_bounds_fail_without_advancing(void)
{
    const uint8_t data[] = {0x12U, 0x34U, 0x56U};
    SpinWinMemoryStream stream;
    uint32_t dword = 0xAABBCCDDU;
    uint8_t destination[4] = {9U, 9U, 9U, 9U};

    CHECK(spinwin_memory_stream_init(&stream, data, sizeof(data), 0U) ==
          SPINWIN_MEMORY_STREAM_OK);
    CHECK(spinwin_memory_stream_read_u32(&stream, &dword) ==
          SPINWIN_MEMORY_STREAM_END_OF_DATA);
    CHECK(dword == 0xAABBCCDDU && stream.offset == 0U);
    CHECK(spinwin_memory_stream_read_bytes(&stream, destination, 4U) ==
          SPINWIN_MEMORY_STREAM_END_OF_DATA);
    CHECK(memcmp(destination, (uint8_t[]){9U, 9U, 9U, 9U}, 4U) == 0);
    CHECK(stream.offset == 0U);
    return 0;
}

static int test_invalid_initialization(void)
{
    SpinWinMemoryStream stream;

    CHECK(spinwin_memory_stream_init(&stream, NULL, 1U, 0U) ==
          SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT);
    CHECK(spinwin_memory_stream_init(&stream, NULL, 0U, 2U) ==
          SPINWIN_MEMORY_STREAM_INVALID_BYTE_ORDER);
    CHECK(spinwin_memory_stream_init(NULL, NULL, 0U, 0U) ==
          SPINWIN_MEMORY_STREAM_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_little_endian_numeric_reads() == 0);
    CHECK(test_big_endian_numeric_reads() == 0);
    CHECK(test_raw_dword_ignores_byte_order_mode() == 0);
    CHECK(test_block_read_and_skip() == 0);
    CHECK(test_bounds_fail_without_advancing() == 0);
    CHECK(test_invalid_initialization() == 0);
    puts("SpinWin memory-stream tests: PASS");
    return 0;
}
