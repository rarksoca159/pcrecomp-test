#include "spinwin_byterun.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct TestSource {
    const uint8_t *bytes;
    size_t size;
} TestSource;

static unsigned int passed;
static unsigned int failed;

static int read_test_byte(void *context, size_t offset, uint8_t *value)
{
    const TestSource *source = (const TestSource *)context;

    if (source == NULL || value == NULL || offset >= source->size) {
        return 0;
    }
    *value = source->bytes[offset];
    return 1;
}

static void check(const char *name, int condition)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}

static void test_literal_and_repeat_packets(void)
{
    static const uint8_t source_bytes[] = {
        0x00U, 'A', 0xFEU, 'B'
    };
    static const uint8_t expected[] = {'A', 'B', 'B', 'B'};
    TestSource source = {source_bytes, sizeof source_bytes};
    uint8_t destination[132] = {0U};
    size_t consumed = 0U;

    check("literal and repeat packets decode in order",
          spinwin_byterun_decode(destination, sizeof destination,
                                 sizeof expected, read_test_byte, &source,
                                 &consumed) &&
          memcmp(destination, expected, sizeof expected) == 0 &&
          consumed == sizeof source_bytes);
}

static void test_repeat_control_boundaries(void)
{
    const uint8_t repeat_129[] = {0x80U, 0x5AU};
    const uint8_t repeat_2[] = {0xFFU, 0x31U};
    TestSource source_129 = {repeat_129, sizeof repeat_129};
    TestSource source_2 = {repeat_2, sizeof repeat_2};
    uint8_t destination_129[129];
    uint8_t destination_2[2];
    size_t consumed = 0U;

    check("0x80 repeats the next byte 129 times",
          spinwin_byterun_decode(destination_129, sizeof destination_129,
                                 129U, read_test_byte, &source_129,
                                 &consumed) &&
          consumed == 2U &&
          destination_129[0] == 0x5AU &&
          destination_129[128] == 0x5AU);
    check("0xFF repeats the next byte twice",
          spinwin_byterun_decode(destination_2, sizeof destination_2,
                                 2U, read_test_byte, &source_2,
                                 &consumed) &&
          consumed == 2U &&
          destination_2[0] == 0x31U && destination_2[1] == 0x31U);
}

static void test_maximum_literal_and_final_packet_overrun(void)
{
    uint8_t source_bytes[129];
    uint8_t destination[260];
    TestSource source = {source_bytes, sizeof source_bytes};
    size_t consumed = 0U;

    source_bytes[0] = 0x7FU;
    for (size_t i = 0U; i < 128U; ++i) {
        source_bytes[i + 1U] = (uint8_t)i;
    }
    memset(destination, 0xCC, sizeof destination);
    check("0x7F copies a complete 128-byte literal packet",
          spinwin_byterun_decode(destination, sizeof destination,
                                 128U, read_test_byte, &source, &consumed) &&
          consumed == sizeof source_bytes &&
          memcmp(destination, source_bytes + 1U, 128U) == 0);

    source_bytes[0] = 0x80U;
    source_bytes[1] = 0x44U;
    memset(destination, 0xCC, sizeof destination);
    check("the final 0x80 packet writes all 129 bytes past a 1-byte target",
          spinwin_byterun_decode(destination, sizeof destination, 1U,
                                 read_test_byte, &source, &consumed) &&
          consumed == 2U && destination[0] == 0x44U &&
          destination[128] == 0x44U && destination[129] == 0xCCU);
}

static void test_truncated_and_invalid_buffers(void)
{
    const uint8_t truncated_bytes[] = {0x02U, 'X'};
    TestSource truncated = {truncated_bytes, sizeof truncated_bytes};
    uint8_t destination[16] = {0U};
    size_t consumed = 99U;

    check("truncated literal reports failure and consumed input",
          !spinwin_byterun_decode(destination, sizeof destination, 3U,
                                  read_test_byte, &truncated, &consumed) &&
          consumed == 2U && destination[0] == 'X');

    check("rejects insufficient destination capacity",
          !spinwin_byterun_decode(destination, 2U, 3U,
                                  read_test_byte, &truncated, &consumed));
    check("zero output consumes no compressed input",
          spinwin_byterun_decode(NULL, 0U, 0U, NULL, NULL, &consumed) &&
          consumed == 0U);
    check("rejects a null destination for nonempty output",
          !spinwin_byterun_decode(NULL, 16U, 1U,
                                  read_test_byte, &truncated, &consumed));
}

int main(void)
{
    test_literal_and_repeat_packets();
    test_repeat_control_boundaries();
    test_maximum_literal_and_final_packet_overrun();
    test_truncated_and_invalid_buffers();

    printf("Spin & Win ByteRun tests: %u passed, %u failed\n",
           passed, failed);
    return failed == 0U ? 0 : 1;
}
