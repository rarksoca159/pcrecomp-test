#ifndef SPINWIN_LEADERBOARD_DISPLAY_H
#define SPINWIN_LEADERBOARD_DISPLAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "spinwin_settings_file.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT 10U
#define SPINWIN_LEADERBOARD_DISPLAY_CHARACTER_BASE 0x17
#define SPINWIN_LEADERBOARD_DISPLAY_LETTER_SPACING 0
#define SPINWIN_LEADERBOARD_DISPLAY_NAME_X 238.0f
#define SPINWIN_LEADERBOARD_DISPLAY_SCORE_RIGHT_X 582.0f
#define SPINWIN_LEADERBOARD_DISPLAY_FIRST_Y 104.0f
#define SPINWIN_LEADERBOARD_DISPLAY_ROW_STEP 28.0f
#define SPINWIN_LEADERBOARD_DISPLAY_SCORE_TEXT_CAPACITY 12U
#define SPINWIN_LEADERBOARD_DISPLAY_INVALID_RANK (-1)

typedef enum SpinWinLeaderboardDisplayStatus {
    SPINWIN_LEADERBOARD_DISPLAY_OK = 0,
    SPINWIN_LEADERBOARD_DISPLAY_INVALID_ARGUMENT = 1,
    SPINWIN_LEADERBOARD_DISPLAY_INVALID_MODE = 2,
    SPINWIN_LEADERBOARD_DISPLAY_UNTERMINATED_NAME = 3,
    SPINWIN_LEADERBOARD_DISPLAY_FORMAT_ERROR = 4
} SpinWinLeaderboardDisplayStatus;

typedef struct SpinWinLeaderboardFontView {
    const uint8_t *glyph_records; /* Font resource object +0x40. */
    size_t glyph_count;           /* Font resource object +0x38. */
} SpinWinLeaderboardFontView;

typedef struct SpinWinLeaderboardTextRequest {
    const char *text;
    float x;
    float y;
    int32_t character_base;
    int32_t letter_spacing;
} SpinWinLeaderboardTextRequest;

typedef struct SpinWinLeaderboardDisplayRow {
    uint32_t rank;
    int32_t score;
    bool visible;
    SpinWinLeaderboardTextRequest name;
    char score_text[SPINWIN_LEADERBOARD_DISPLAY_SCORE_TEXT_CAPACITY];
    SpinWinLeaderboardTextRequest score_request;
} SpinWinLeaderboardDisplayRow;

typedef struct SpinWinLeaderboardDisplayPlan {
    SpinWinLeaderboardDisplayStatus status;
    uint32_t mode;
    int32_t highlighted_rank;
    uint32_t raw_draw_clock_8ed618;
    uint32_t draw_clock_phase;
    uint32_t visible_row_count;
    SpinWinLeaderboardDisplayRow rows[SPINWIN_LEADERBOARD_DISPLAY_ROW_COUNT];
} SpinWinLeaderboardDisplayPlan;

/*
 * Reconstructs the ten-row leaderboard rendering block inside sub_00409A00
 * (guest addresses 0x00409FB1..0x0040A083).
 *
 * The plan contains the two text requests emitted for each visible row. A
 * caller can pass those requests to spinwin_visit_bitmap_glyph_draws from
 * spinwin_text_draw.c to obtain the original per-glyph blit requests.
 *
 * raw_draw_clock_8ed618 is masked to six bits. The highlighted row is omitted
 * only when that phase is strictly greater than 0x20 (32), matching the
 * original conditional branch. All rows are formatted/measured before the
 * visibility decision, as in the PE.
 *
 * The function uses a host-side 12-byte NUL bound for each name slot. The PE
 * trusts its settings strings and does not receive a capacity argument.
 */
SpinWinLeaderboardDisplayStatus spinwin_build_leaderboard_display_plan(
    const SpinWinSettings *settings,
    const SpinWinLeaderboardFontView *font,
    uint32_t raw_draw_clock_8ed618,
    SpinWinLeaderboardDisplayPlan *plan);

#ifdef __cplusplus
}
#endif

#endif
