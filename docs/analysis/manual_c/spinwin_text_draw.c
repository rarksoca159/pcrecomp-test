#include "spinwin_text_draw.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static uint32_t read_u32_le(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8U) |
           ((uint32_t)bytes[2] << 16U) |
           ((uint32_t)bytes[3] << 24U);
}

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

/* FISTP returns the low DWORD; valid game coordinates fit in int32_t. */
static uint32_t float_to_x86_i32_bits(float value)
{
    const double widened = (double)value;
    if (!(widened >= -2147483648.0 && widened < 2147483648.0)) {
        return 0U;
    }
    return (uint32_t)(int32_t)value; /* C conversion truncates toward zero. */
}

size_t spinwin_visit_bitmap_glyph_draws(
    const char *text,
    const void *surface_record,
    const uint8_t *glyph_records,
    uint32_t glyph_count,
    int32_t character_base,
    float start_x,
    float start_y,
    int32_t letter_spacing,
    SpinWinGlyphDrawCallback callback,
    void *context)
{
    size_t emitted = 0U;
    float pen_x = start_x;

    if (text == NULL || surface_record == NULL || callback == NULL ||
        (glyph_count != 0U && glyph_records == NULL)) {
        return 0U;
    }

    for (const unsigned char *cursor = (const unsigned char *)text;
         *cursor != 0U; ++cursor) {
        const int32_t signed_character = (*cursor < 0x80U)
            ? (int32_t)*cursor
            : (int32_t)*cursor - 0x100;
        const uint32_t index_bits = (uint32_t)signed_character +
                                    (uint32_t)character_base - 0x20U;
        const int32_t glyph_index = signed_from_u32_bits(index_bits);
        const uint8_t *glyph;
        uint32_t advance_bits;
        int32_t signed_advance;
        SpinWinGlyphDrawRequest request;

        if (glyph_index < 0 || (uint32_t)glyph_index >= glyph_count) {
            continue;
        }

#if SIZE_MAX <= UINT32_MAX
        if ((uint64_t)(uint32_t)glyph_index * SPINWIN_GLYPH_RECORD_SIZE >
            (uint64_t)SIZE_MAX - SPINWIN_GLYPH_RECORD_SIZE) {
            break;
        }
#endif

        glyph = glyph_records +
                (size_t)(uint32_t)glyph_index * SPINWIN_GLYPH_RECORD_SIZE;

        request.surface_record = surface_record;
        request.glyph_index = (uint32_t)glyph_index;
        request.source_x = read_u32_le(glyph + SPINWIN_GLYPH_SOURCE_X_OFFSET);
        request.source_y = read_u32_le(glyph + SPINWIN_GLYPH_SOURCE_Y_OFFSET);
        request.source_width = read_u32_le(glyph + SPINWIN_GLYPH_SOURCE_WIDTH_OFFSET);
        request.source_height = read_u32_le(glyph + SPINWIN_GLYPH_SOURCE_HEIGHT_OFFSET);
        request.destination_x = float_to_x86_i32_bits(pen_x) +
                                read_u32_le(glyph + SPINWIN_GLYPH_DEST_X_OFFSET);
        request.destination_y = float_to_x86_i32_bits(start_y) +
                                read_u32_le(glyph + SPINWIN_GLYPH_DEST_Y_OFFSET);

        callback(context, &request);
        ++emitted;

        advance_bits = read_u32_le(glyph + SPINWIN_GLYPH_ADVANCE_OFFSET) +
                       (uint32_t)letter_spacing;
        signed_advance = signed_from_u32_bits(advance_bits);
        pen_x = (float)((double)pen_x + (double)signed_advance);
    }

    return emitted;
}
