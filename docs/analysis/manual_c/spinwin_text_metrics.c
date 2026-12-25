#include "spinwin_text_metrics.h"

#include <stddef.h>
#include <stdint.h>

static uint32_t read_u32_le(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8U) |
           ((uint32_t)bytes[2] << 16U) |
           ((uint32_t)bytes[3] << 24U);
}

uint32_t spinwin_measure_bitmap_text_width(const char *text,
                                           const uint8_t *glyph_records,
                                           size_t glyph_count,
                                           int32_t character_base,
                                           int32_t letter_spacing)
{
    uint32_t total_width = 0U;

    if (text == NULL || (glyph_count != 0U && glyph_records == NULL) ||
        glyph_count > (SIZE_MAX - SPINWIN_GLYPH_ADVANCE_OFFSET - 4U) /
                          SPINWIN_GLYPH_RECORD_STRIDE + 1U) {
        return 0U;
    }

    for (const unsigned char *cursor = (const unsigned char *)text;
         *cursor != 0U; ++cursor) {
        const int32_t signed_character = (int8_t)*cursor;
        const int64_t glyph_index = (int64_t)signed_character +
                                    (int64_t)character_base - 0x20;

        if (glyph_index < 0 || (uint64_t)glyph_index >= (uint64_t)glyph_count) {
            continue;
        }

        const size_t record_offset = (size_t)glyph_index *
                                     SPINWIN_GLYPH_RECORD_STRIDE;
        const uint32_t advance = read_u32_le(
            glyph_records + record_offset + SPINWIN_GLYPH_ADVANCE_OFFSET);
        total_width += advance + (uint32_t)letter_spacing;
    }

    return total_width;
}
