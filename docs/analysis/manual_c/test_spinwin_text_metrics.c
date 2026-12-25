#include "spinwin_text_metrics.h"

#include <assert.h>
#include <stdio.h>

#define TEST_GLYPH_COUNT 128U

static void put_u32_le(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value & 0xFFU);
    bytes[1] = (uint8_t)((value >> 8U) & 0xFFU);
    bytes[2] = (uint8_t)((value >> 16U) & 0xFFU);
    bytes[3] = (uint8_t)((value >> 24U) & 0xFFU);
}

static void set_advance(uint8_t *records, size_t index, uint32_t advance)
{
    put_u32_le(records + index * SPINWIN_GLYPH_RECORD_STRIDE +
               SPINWIN_GLYPH_ADVANCE_OFFSET, advance);
}

static void test_ascii_text_width_and_letter_spacing(void)
{
    uint8_t records[TEST_GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    set_advance(records, (size_t)'A', 6U);
    set_advance(records, (size_t)' ', 3U);
    set_advance(records, (size_t)'B', 7U);

    assert(spinwin_measure_bitmap_text_width("A B", records,
                                              TEST_GLYPH_COUNT, 32, 2) == 22U);
    assert(spinwin_measure_bitmap_text_width("A B", records,
                                              TEST_GLYPH_COUNT, 32, 0) == 16U);
}

static void test_custom_character_base_matches_font_table(void)
{
    uint8_t records[TEST_GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    /* A base of 0x24 maps 'A' to glyph index 'A' + 4. */
    set_advance(records, (size_t)'A' + 4U, 11U);
    assert(spinwin_measure_bitmap_text_width("A", records,
                                              TEST_GLYPH_COUNT, 36, 0) == 11U);
}

static void test_unmapped_and_signed_characters_are_skipped(void)
{
    uint8_t records[67U * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};
    const char high_byte_text[] = {(char)0x80, 'A', '\0'};

    set_advance(records, (size_t)'A', 9U);
    assert(spinwin_measure_bitmap_text_width("AZ", records, 67U, 32, 1) == 10U);
    assert(spinwin_measure_bitmap_text_width(high_byte_text, records,
                                              67U, 32, 0) == 9U);
}

static void test_invalid_arguments_and_negative_spacing(void)
{
    uint8_t records[TEST_GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    set_advance(records, (size_t)'A', 6U);
    assert(spinwin_measure_bitmap_text_width(NULL, records,
                                              TEST_GLYPH_COUNT, 32, 0) == 0U);
    assert(spinwin_measure_bitmap_text_width("A", NULL, 1U, 32, 0) == 0U);
    assert(spinwin_measure_bitmap_text_width("A", records,
                                              TEST_GLYPH_COUNT, 32, -1) == 5U);
    assert(spinwin_measure_bitmap_text_width("", NULL, 0U, 32, 0) == 0U);
}

int main(void)
{
    test_ascii_text_width_and_letter_spacing();
    test_custom_character_base_matches_font_table();
    test_unmapped_and_signed_characters_are_skipped();
    test_invalid_arguments_and_negative_spacing();

    puts("SpinWin text-metrics tests: PASS");
    return 0;
}
