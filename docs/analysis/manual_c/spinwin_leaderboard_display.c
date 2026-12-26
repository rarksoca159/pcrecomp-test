#include "spinwin_leaderboard_display.h"

#include "spinwin_text_metrics.h"

#include <stdio.h>
#include <string.h>

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

SpinWinLeaderboardDisplayStatus spinwin_build_leaderboard_display_plan(
    const SpinWinSettings *settings,
    const SpinWinLeaderboardFontView *font,
    uint32_t raw_draw_clock_8ed618,
    SpinWinLeaderboardDisplayPlan *plan)
{
    SpinWinLeaderboardDisplayPlan next;
    size_t mode_base;
    uint32_t rank;

    if (settings == NULL || font == NULL || plan == NULL ||
        (font->glyph_count != 0U && font->glyph_records == NULL)) {
        return SPINWIN_LEADERBOARD_DISPLAY_INVALID_ARGUMENT;
    }
    if (settings->selected_game_mode >=
        (SPINWIN_SETTINGS_LEADERBOARD_COUNT /
         SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT)) {
        return SPINWIN_LEADERBOARD_DISPLAY_INVALID_MODE;
    }

    memset(&next, 0, sizeof(next));
    next.status = SPINWIN_LEADERBOARD_DISPLAY_OK;
    next.mode = settings->selected_game_mode;
    next.highlighted_rank = settings->high_score_insert_rank;
    next.raw_draw_clock_8ed618 = raw_draw_clock_8ed618;
    next.draw_clock_phase = raw_draw_clock_8ed618 & UINT32_C(0x3F);
    mode_base = (size_t)next.mode * SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT;

    for (rank = 0U; rank < SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT; ++rank) {
        const size_t entry = mode_base + (size_t)rank;
        const char *name = settings->leaderboard_names[entry];
        const char *terminator = (const char *)memchr(
            name, '\0', SPINWIN_SETTINGS_NAME_CAPACITY);
        SpinWinLeaderboardDisplayRow *row = &next.rows[rank];
        int32_t signed_width;
        uint32_t width_bits;
        int written;

        if (terminator == NULL) {
            return SPINWIN_LEADERBOARD_DISPLAY_UNTERMINATED_NAME;
        }

        row->rank = rank;
        row->score = settings->leaderboard_scores[entry];
        row->name.text = name;
        row->name.x = SPINWIN_LEADERBOARD_DISPLAY_NAME_X;
        row->name.y = SPINWIN_LEADERBOARD_DISPLAY_FIRST_Y +
                      (float)rank * SPINWIN_LEADERBOARD_DISPLAY_ROW_STEP;
        row->name.character_base = SPINWIN_LEADERBOARD_DISPLAY_CHARACTER_BASE;
        row->name.letter_spacing = SPINWIN_LEADERBOARD_DISPLAY_LETTER_SPACING;

        written = snprintf(row->score_text, sizeof(row->score_text), "%d",
                           row->score);
        if (written < 0 || (size_t)written >= sizeof(row->score_text)) {
            return SPINWIN_LEADERBOARD_DISPLAY_FORMAT_ERROR;
        }

        width_bits = spinwin_measure_bitmap_text_width(
            row->score_text,
            font->glyph_records,
            font->glyph_count,
            SPINWIN_LEADERBOARD_DISPLAY_CHARACTER_BASE,
            SPINWIN_LEADERBOARD_DISPLAY_LETTER_SPACING);
        signed_width = signed_from_u32_bits(width_bits);

        row->score_request.text = row->score_text;
        row->score_request.x = SPINWIN_LEADERBOARD_DISPLAY_SCORE_RIGHT_X -
                               (float)signed_width;
        row->score_request.y = row->name.y;
        row->score_request.character_base =
            SPINWIN_LEADERBOARD_DISPLAY_CHARACTER_BASE;
        row->score_request.letter_spacing =
            SPINWIN_LEADERBOARD_DISPLAY_LETTER_SPACING;

        row->visible = !(next.highlighted_rank == (int32_t)rank &&
                         next.draw_clock_phase > UINT32_C(0x20));
        if (row->visible) {
            ++next.visible_row_count;
        }
    }

    *plan = next;
    for (rank = 0U; rank < SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT; ++rank) {
        plan->rows[rank].score_request.text = plan->rows[rank].score_text;
    }
    return SPINWIN_LEADERBOARD_DISPLAY_OK;
}
