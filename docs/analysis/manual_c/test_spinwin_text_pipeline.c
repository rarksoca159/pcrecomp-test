#include "spinwin_text_pipeline.h"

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

static void set_glyph_field(uint8_t *records, uint32_t glyph_index,
                            size_t offset, uint32_t value)
{
    put_u32_le(records + (size_t)glyph_index * SPINWIN_GLYPH_RECORD_SIZE +
               offset, value);
}

static void capture_draw(void *context, const SpinWinGlyphDrawRequest *request)
{
    DrawLog *log = context;
    assert(log != NULL && request != NULL && log->count < LOG_CAPACITY);
    log->requests[log->count++] = *request;
}

static void test_partial_left_clip_adjusts_source_rectangle(void)
{
    uint8_t records[128U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 1;
    DrawLog log = {{{0}}, 0U};
    const SpinWinClipBounds bounds = {0, 9, 0, 7};

    set_glyph_field(records, 'A', 0x00U, 100U);
    set_glyph_field(records, 'A', 0x04U, 40U);
    set_glyph_field(records, 'A', 0x08U, 8U);
    set_glyph_field(records, 'A', 0x0CU, 6U);

    assert(spinwin_visit_clipped_bitmap_glyph_draws(
        "A", &surface_token, records, 128U, 0x20,
        -2.0F, 1.0F, 0, &bounds, capture_draw, &log) == 1U);
    assert(log.count == 1U);
    assert(log.requests[0].destination_x == 0U);
    assert(log.requests[0].destination_y == 1U);
    assert(log.requests[0].source_x == 102U);
    assert(log.requests[0].source_y == 40U);
    assert(log.requests[0].source_width == 6U);
    assert(log.requests[0].source_height == 6U);
}

static void test_fully_clipped_glyph_is_not_sent_to_renderer(void)
{
    uint8_t records[128U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 2;
    DrawLog log = {{{0}}, 0U};
    const SpinWinClipBounds bounds = {0, 9, 0, 7};

    set_glyph_field(records, 'A', 0x08U, 5U);
    set_glyph_field(records, 'A', 0x0CU, 4U);

    assert(spinwin_visit_clipped_bitmap_glyph_draws(
        "A", &surface_token, records, 128U, 0x20,
        -20.0F, 1.0F, 0, &bounds, capture_draw, &log) == 0U);
    assert(log.count == 0U);
}

static void test_centered_text_and_clipping_are_composed(void)
{
    uint8_t records[128U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 3;
    DrawLog log = {{{0}}, 0U};
    const SpinWinClipBounds bounds = {0, 20, 0, 7};

    set_glyph_field(records, 'A', 0x08U, 3U);
    set_glyph_field(records, 'A', 0x0CU, 4U);
    set_glyph_field(records, 'A', 0x18U, 5U);
    set_glyph_field(records, 'B', 0x08U, 3U);
    set_glyph_field(records, 'B', 0x0CU, 4U);
    set_glyph_field(records, 'B', 0x18U, 5U);

    assert(spinwin_visit_clipped_centered_bitmap_glyph_draws(
        "AB", &surface_token, records, 128U, 0x20,
        10.5F, 2.5F, 0, &bounds, capture_draw, &log) == 2U);
    assert(log.count == 2U);
    assert(log.requests[0].destination_x == 5U);
    assert(log.requests[1].destination_x == 10U);
    assert(log.requests[0].destination_y == 2U);
}

static void test_bad_bounds_or_callback_are_rejected(void)
{
    uint8_t records[128U * SPINWIN_GLYPH_RECORD_SIZE] = {0U};
    int surface_token = 4;
    DrawLog log = {{{0}}, 0U};
    const SpinWinClipBounds bounds = {0, 20, 0, 7};

    assert(spinwin_visit_clipped_bitmap_glyph_draws(
        "A", &surface_token, records, 128U, 0x20,
        0.0F, 0.0F, 0, NULL, capture_draw, &log) == 0U);
    assert(spinwin_visit_clipped_bitmap_glyph_draws(
        "A", &surface_token, records, 128U, 0x20,
        0.0F, 0.0F, 0, &bounds, NULL, &log) == 0U);
}

int main(void)
{
    test_partial_left_clip_adjusts_source_rectangle();
    test_fully_clipped_glyph_is_not_sent_to_renderer();
    test_centered_text_and_clipping_are_composed();
    test_bad_bounds_or_callback_are_rejected();

    puts("SpinWin clipped text-pipeline tests: PASS");
    return 0;
}
