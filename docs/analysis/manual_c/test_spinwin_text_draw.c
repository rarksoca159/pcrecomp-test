#include "spinwin_text_draw.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define LOG_CAPACITY 8U

typedef struct DrawLog {
    SpinWinGlyphDrawRequest requests[LOG_CAPACITY];
    size_t count;
} DrawLog;

static void put_u32_le(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8U);
    bytes[2] = (uint8_t)(value >> 16U);
    bytes[3] = (uint8_t)(value >> 24U);
}

static void set_glyph_field(uint8_t *records, uint32_t index,
                            size_t offset, uint32_t value)
{
    put_u32_le(records + (size_t)index * SPINWIN_GLYPH_RECORD_SIZE + offset,
               value);
}

static void capture_draw(void *context, const SpinWinGlyphDrawRequest *request)
{
    DrawLog *log = context;
    assert(log != NULL && request != NULL && log->count < LOG_CAPACITY);
    log->requests[log->count++] = *request;
}

static void test_glyph_rectangles_offsets_and_pen_advance(void)
{
    uint8_t records[128U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 42;
    DrawLog log = {{{0}}, 0U};

    set_glyph_field(records, 'A', 0x00U, 100U);
    set_glyph_field(records, 'A', 0x04U, 40U);
    set_glyph_field(records, 'A', 0x08U, 8U);
    set_glyph_field(records, 'A', 0x0CU, 12U);
    set_glyph_field(records, 'A', 0x10U, 2U);
    set_glyph_field(records, 'A', 0x14U, 3U);
    set_glyph_field(records, 'A', 0x18U, 6U);

    set_glyph_field(records, 'B', 0x00U, 110U);
    set_glyph_field(records, 'B', 0x04U, 41U);
    set_glyph_field(records, 'B', 0x08U, 7U);
    set_glyph_field(records, 'B', 0x0CU, 13U);
    set_glyph_field(records, 'B', 0x10U, UINT32_MAX);
    set_glyph_field(records, 'B', 0x14U, 1U);
    set_glyph_field(records, 'B', 0x18U, 7U);

    assert(spinwin_visit_bitmap_glyph_draws(
        "AB", &surface_token, records, 128U, 0x20,
        10.75F, -2.75F, 1, capture_draw, &log) == 2U);
    assert(log.count == 2U);
    assert(log.requests[0].surface_record == &surface_token);
    assert(log.requests[0].glyph_index == (uint32_t)'A');
    assert(log.requests[0].source_x == 100U);
    assert(log.requests[0].source_y == 40U);
    assert(log.requests[0].source_width == 8U);
    assert(log.requests[0].source_height == 12U);
    assert(log.requests[0].destination_x == 12U);
    assert(log.requests[0].destination_y == 1U);

    /* A advances by 6 + 1; B starts at 17.75 and truncates to 17. */
    assert(log.requests[1].glyph_index == (uint32_t)'B');
    assert(log.requests[1].source_x == 110U);
    assert(log.requests[1].source_y == 41U);
    assert(log.requests[1].source_width == 7U);
    assert(log.requests[1].source_height == 13U);
    assert(log.requests[1].destination_x == 16U);
    assert(log.requests[1].destination_y == UINT32_MAX);
}

static void test_unmapped_characters_do_not_draw_or_advance(void)
{
    uint8_t records[67U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 7;
    DrawLog log = {{{0}}, 0U};

    set_glyph_field(records, 'A', 0x18U, 5U);
    set_glyph_field(records, 66U, 0x18U, 0U);

    /* Z is out of range and must not add its own advance or spacing. */
    assert(spinwin_visit_bitmap_glyph_draws(
        "AZB", &surface_token, records, 67U, 0x20,
        3.5F, 4.5F, 2, capture_draw, &log) == 2U);
    assert(log.count == 2U);
    assert(log.requests[0].destination_x == 3U);
    assert(log.requests[1].glyph_index == 66U);
    assert(log.requests[1].destination_x == 10U);

    log.count = 0U;
    {
        const unsigned char high_byte_text[] = {0x80U, 'A', 0U};
        assert(spinwin_visit_bitmap_glyph_draws(
            (const char *)high_byte_text, &surface_token, records, 67U,
            0x20, 3.5F, 4.5F, 0, capture_draw, &log) == 1U);
        assert(log.count == 1U);
        assert(log.requests[0].glyph_index == (uint32_t)'A');
    }
}

static void test_custom_character_base_and_negative_spacing(void)
{
    uint8_t records[80U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 9;
    DrawLog log = {{{0}}, 0U};
    const uint32_t index_a = (uint32_t)'A' + 4U;

    set_glyph_field(records, index_a, 0x10U, 5U);
    set_glyph_field(records, index_a, 0x14U, 6U);
    set_glyph_field(records, index_a, 0x18U, 8U);

    assert(spinwin_visit_bitmap_glyph_draws(
        "A", &surface_token, records, 80U, 0x24,
        1.9F, 2.9F, -3, capture_draw, &log) == 1U);
    assert(log.requests[0].glyph_index == index_a);
    assert(log.requests[0].destination_x == 6U);
    assert(log.requests[0].destination_y == 8U);
}

static void test_centered_wrapper_uses_measured_half_width(void)
{
    uint8_t records[128U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 33;
    DrawLog log = {{{0}}, 0U};

    set_glyph_field(records, 'A', 0x18U, 6U);
    set_glyph_field(records, 'B', 0x18U, 7U);

    /* Width=13, signed half-width=6; centered origin is 100.5 - 6 = 94.5. */
    assert(spinwin_visit_centered_bitmap_glyph_draws(
        "AB", &surface_token, records, 128U, 0x20,
        100.5F, 20.75F, 0, capture_draw, &log) == 2U);
    assert(log.count == 2U);
    assert(log.requests[0].destination_x == 94U);
    assert(log.requests[1].destination_x == 100U);
    assert(log.requests[0].destination_y == 20U);
}

static void test_invalid_inputs_are_rejected(void)
{
    uint8_t records[128U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 1;
    DrawLog log = {{{0}}, 0U};

    assert(spinwin_visit_bitmap_glyph_draws(
        NULL, &surface_token, records, 128U, 0x20,
        0.0F, 0.0F, 0, capture_draw, &log) == 0U);
    assert(spinwin_visit_bitmap_glyph_draws(
        "A", &surface_token, NULL, 1U, 0x20,
        0.0F, 0.0F, 0, capture_draw, &log) == 0U);
    assert(spinwin_visit_bitmap_glyph_draws(
        "A", &surface_token, records, 128U, 0x20,
        0.0F, 0.0F, 0, NULL, &log) == 0U);
    assert(spinwin_visit_bitmap_glyph_draws(
        "A", NULL, records, 128U, 0x20,
        0.0F, 0.0F, 0, capture_draw, &log) == 0U);
}

int main(void)
{
    test_glyph_rectangles_offsets_and_pen_advance();
    test_unmapped_characters_do_not_draw_or_advance();
    test_custom_character_base_and_negative_spacing();
    test_centered_wrapper_uses_measured_half_width();
    test_invalid_inputs_are_rejected();
    puts("SpinWin glyph-draw tests: PASS");
    return 0;
}
