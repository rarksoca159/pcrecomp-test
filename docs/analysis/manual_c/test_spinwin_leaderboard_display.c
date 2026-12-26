#include "spinwin_leaderboard_display.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_GLYPH_COUNT 128U
#define TEST_GLYPH_STRIDE 0x28U
#define TEST_ADVANCE_OFFSET 0x18U

static uint8_t glyph_records[TEST_GLYPH_COUNT * TEST_GLYPH_STRIDE];

static void write_u32_le(uint8_t *destination, uint32_t value)
{
    destination[0] = (uint8_t)(value & UINT32_C(0xFF));
    destination[1] = (uint8_t)((value >> 8U) & UINT32_C(0xFF));
    destination[2] = (uint8_t)((value >> 16U) & UINT32_C(0xFF));
    destination[3] = (uint8_t)((value >> 24U) & UINT32_C(0xFF));
}

static void init_font(SpinWinLeaderboardFontView *font)
{
    size_t i;

    memset(glyph_records, 0, sizeof(glyph_records));
    for (i = 0U; i < TEST_GLYPH_COUNT; ++i) {
        write_u32_le(glyph_records + i * TEST_GLYPH_STRIDE +
                     TEST_ADVANCE_OFFSET, 8U);
    }
    font->glyph_records = glyph_records;
    font->glyph_count = TEST_GLYPH_COUNT;
}

static void fill_mode(SpinWinSettings *settings,
                      size_t mode,
                      int32_t starting_score)
{
    size_t rank;
    const size_t base = mode * SPINWIN_SETTINGS_LEADERBOARD_COUNT / 50U *
                        SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT;

    for (rank = 0U; rank < SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT; ++rank) {
        (void)snprintf(settings->leaderboard_names[base + rank],
                       SPINWIN_SETTINGS_NAME_CAPACITY,
                       "PLAYER%u", (unsigned)rank);
        settings->leaderboard_scores[base + rank] =
            starting_score - (int32_t)rank;
    }
}

static void test_layout_mode_stride_score_right_alignment_and_font_parameters(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardFontView font;
    SpinWinLeaderboardDisplayPlan plan;

    memset(&settings, 0, sizeof(settings));
    init_font(&font);
    fill_mode(&settings, 3U, 900);
    settings.selected_game_mode = 3U;
    settings.high_score_insert_rank = SPINWIN_LEADERBOARD_DISPLAY_INVALID_RANK;
    settings.leaderboard_scores[30] = 42;
    (void)snprintf(settings.leaderboard_names[30],
                   SPINWIN_SETTINGS_NAME_CAPACITY, "ALPHA");

    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 0U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_OK);
    assert(plan.mode == 3U);
    assert(plan.visible_row_count == 10U);
    assert(plan.rows[0].rank == 0U);
    assert(plan.rows[0].score == 42);
    assert(strcmp(plan.rows[0].name.text, "ALPHA") == 0);
    assert(strcmp(plan.rows[0].score_text, "42") == 0);
    assert(plan.rows[0].score_request.text == plan.rows[0].score_text);
    assert(plan.rows[0].name.x == 238.0f);
    assert(plan.rows[0].name.y == 104.0f);
    assert(plan.rows[0].score_request.x == 566.0f);
    assert(plan.rows[0].score_request.y == 104.0f);
    assert(plan.rows[0].name.character_base == 0x17);
    assert(plan.rows[0].name.letter_spacing == 0);
    assert(plan.rows[9].name.y == 356.0f);
}

static void test_highlight_blink_uses_low_six_bits_and_strictly_greater_than_32(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardFontView font;
    SpinWinLeaderboardDisplayPlan plan;

    memset(&settings, 0, sizeof(settings));
    init_font(&font);
    fill_mode(&settings, 0U, 100);
    settings.selected_game_mode = 0U;
    settings.high_score_insert_rank = 4;

    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 32U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_OK);
    assert(plan.draw_clock_phase == 32U);
    assert(plan.rows[4].visible);
    assert(plan.visible_row_count == 10U);

    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 33U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_OK);
    assert(plan.draw_clock_phase == 33U);
    assert(!plan.rows[4].visible);
    assert(plan.visible_row_count == 9U);

    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 97U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_OK);
    assert(plan.draw_clock_phase == 33U);
    assert(!plan.rows[4].visible);
}

static void test_non_highlighted_rank_stays_visible_during_blink_phase(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardFontView font;
    SpinWinLeaderboardDisplayPlan plan;

    memset(&settings, 0, sizeof(settings));
    init_font(&font);
    fill_mode(&settings, 4U, 10);
    settings.selected_game_mode = 4U;
    settings.high_score_insert_rank = 2;

    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 63U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_OK);
    assert(!plan.rows[2].visible);
    assert(plan.rows[1].visible);
    assert(plan.rows[3].visible);
    assert(plan.visible_row_count == 9U);
}

static void test_signed_minimum_score_formats_and_aligns_correctly(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardFontView font;
    SpinWinLeaderboardDisplayPlan plan;

    memset(&settings, 0, sizeof(settings));
    init_font(&font);
    fill_mode(&settings, 0U, 100);
    settings.selected_game_mode = 0U;
    settings.high_score_insert_rank = -1;
    settings.leaderboard_scores[0] = INT32_MIN;
    settings.leaderboard_names[0][0] = '\0';

    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 0U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_OK);
    assert(strcmp(plan.rows[0].name.text, "") == 0);
    assert(strcmp(plan.rows[0].score_text, "-2147483648") == 0);
    assert(plan.rows[0].score_request.x == 494.0f);
}

static void test_invalid_mode_and_unterminated_name_are_rejected_without_output_changes(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardFontView font;
    SpinWinLeaderboardDisplayPlan plan;
    SpinWinLeaderboardDisplayPlan before;

    memset(&settings, 0, sizeof(settings));
    init_font(&font);
    memset(&plan, 0xA5, sizeof(plan));
    before = plan;

    settings.selected_game_mode = 5U;
    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 0U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_INVALID_MODE);
    assert(memcmp(&plan, &before, sizeof(plan)) == 0);

    settings.selected_game_mode = 0U;
    memset(settings.leaderboard_names[6], 'X', SPINWIN_SETTINGS_NAME_CAPACITY);
    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 0U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_UNTERMINATED_NAME);
    assert(memcmp(&plan, &before, sizeof(plan)) == 0);
}

static void test_invalid_arguments(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardFontView font;
    SpinWinLeaderboardDisplayPlan plan;

    memset(&settings, 0, sizeof(settings));
    init_font(&font);
    settings.selected_game_mode = 0U;

    assert(spinwin_build_leaderboard_display_plan(
               NULL, &font, 0U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_INVALID_ARGUMENT);
    assert(spinwin_build_leaderboard_display_plan(
               &settings, NULL, 0U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_INVALID_ARGUMENT);
    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 0U, NULL) ==
           SPINWIN_LEADERBOARD_DISPLAY_INVALID_ARGUMENT);

    font.glyph_records = NULL;
    font.glyph_count = 1U;
    assert(spinwin_build_leaderboard_display_plan(
               &settings, &font, 0U, &plan) ==
           SPINWIN_LEADERBOARD_DISPLAY_INVALID_ARGUMENT);
}

int main(void)
{
    test_layout_mode_stride_score_right_alignment_and_font_parameters();
    test_highlight_blink_uses_low_six_bits_and_strictly_greater_than_32();
    test_non_highlighted_rank_stays_visible_during_blink_phase();
    test_signed_minimum_score_formats_and_aligns_correctly();
    test_invalid_mode_and_unterminated_name_are_rejected_without_output_changes();
    test_invalid_arguments();
    return 0;
}
