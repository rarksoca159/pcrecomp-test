#include "spinwin_byterun.h"

#include <string.h>

int spinwin_byterun_decode(uint8_t *destination,
                           size_t destination_capacity,
                           size_t output_size,
                           SpinWinByteRunReadByte read_source,
                           void *read_context,
                           size_t *source_consumed)
{
    size_t source_offset = 0U;
    size_t destination_offset = 0U;

    if (source_consumed != NULL) {
        *source_consumed = 0U;
    }
    if (output_size == 0U) {
        return 1;
    }
    if (destination == NULL || read_source == NULL ||
        destination_capacity < output_size) {
        return 0;
    }

    while (destination_offset < output_size) {
        uint8_t control;

        if (!read_source(read_context, source_offset, &control)) {
            goto truncated;
        }
        if (source_offset == SIZE_MAX) {
            goto truncated;
        }
        ++source_offset;

        if (control < 0x80U) {
            const size_t count = (size_t)control + 1U;

            if (count > destination_capacity - destination_offset) {
                goto truncated;
            }
            for (size_t i = 0U; i < count; ++i) {
                uint8_t value;

                if (!read_source(read_context, source_offset, &value) ||
                    source_offset == SIZE_MAX) {
                    goto truncated;
                }
                ++source_offset;
                destination[destination_offset + i] = value;
            }
            destination_offset += count;
        } else {
            const size_t count = 257U - (size_t)control;
            uint8_t value;

            if (count > destination_capacity - destination_offset ||
                !read_source(read_context, source_offset, &value) ||
                source_offset == SIZE_MAX) {
                goto truncated;
            }
            ++source_offset;
            memset(destination + destination_offset, value, count);
            destination_offset += count;
        }
    }

    if (source_consumed != NULL) {
        *source_consumed = source_offset;
    }
    return 1;

truncated:
    if (source_consumed != NULL) {
        *source_consumed = source_offset;
    }
    return 0;
}
