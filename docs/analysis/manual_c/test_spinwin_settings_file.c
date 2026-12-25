#include "spinwin_settings_file.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void fill_settings(SpinWinSettings *settings)
{
    size_t i;

    memset(settings, 0, sizeof(*settings));
    settings->screen_state = 4U;
    settings->selected_game_mode = 2U;
    settings->ui_action_result = -1;
    settings->menu_selection_index = 1;
    settings->board_resource_index = 7;
    settings->current_score_credits = 50000;
    settings->spins_remaining = 20;
    settings->fortune_spin_count = 3U;
    settings->fresh_game_init_count = UINT32_C(0xAABBCCDD);
    settings->high_score_insert_rank = -1;
    settings->unknown_0041F5AC = 123456;
    settings->wheel_advance_distance = 15U;
    settings->wheel_sector_index = 13;

    for (i = 0U; i < SPINWIN_SETTINGS_GRID_COUNT; ++i) {
        settings->grid_values[i] = (int32_t)i - 1;
        settings->companion_grid_values[i] = (int32_t)(100U + i);
    }
    for (i = 0U; i < SPINWIN_SETTINGS_MATCHING_CARD_COUNT; ++i) {
        settings->matching_card_values[i] = (int32_t)(i / 2U);
        settings->position_state[i] = (i % 2U) == 0U ? -1 : 0;
    }

    settings->sfx_master_volume = 0.75F;
    settings->ambience_volume = 0.5F;
    settings->wheel_rotation_fraction = 0.125F;
    settings->wheel_spin_progress = 0.25F;
    settings->wheel_spin_offset = 0.0625F;
    settings->double_prize_multiplier_owned = UINT32_C(0x10203040);
    settings->saved_game_resume_marker = 1U;
    settings->fullscreen_windowed_selector = UINT32_MAX;
    settings->display_pixel_depth = 16;

    for (i = 0U; i < SPINWIN_SETTINGS_LEADERBOARD_COUNT; ++i) {
        (void)snprintf(settings->leaderboard_names[i],
                       SPINWIN_SETTINGS_NAME_CAPACITY,
                       "P%02u", (unsigned)i);
        settings->leaderboard_scores[i] = (int32_t)(1000U - i);
    }
}

static int test_round_trip_and_size(void)
{
    SpinWinSettings source;
    SpinWinSettings decoded;
    uint8_t buffer[2048];
    size_t expected_size;
    size_t written = 0U;
    size_t consumed = 0U;

    fill_settings(&source);
    expected_size = spinwin_settings_encoded_size(&source);
    CHECK(expected_size == 616U + 50U * 4U);
    CHECK(spinwin_settings_encode(&source, buffer, sizeof(buffer), &written) ==
          SPINWIN_SETTINGS_OK);
    CHECK(written == expected_size);
    CHECK(buffer[0] == 4U && buffer[1] == 0U &&
          buffer[2] == 0U && buffer[3] == 0U);
    CHECK(buffer[4] == 2U && buffer[5] == 0U &&
          buffer[6] == 0U && buffer[7] == 0U);
    CHECK(buffer[8] == 0xFFU && buffer[9] == 0xFFU &&
          buffer[10] == 0xFFU && buffer[11] == 0xFFU);

    memset(&decoded, 0xA5, sizeof(decoded));
    CHECK(spinwin_settings_decode(buffer, written, &decoded, &consumed) ==
          SPINWIN_SETTINGS_OK);
    CHECK(consumed == written);
    CHECK(decoded.screen_state == source.screen_state);
    CHECK(decoded.selected_game_mode == source.selected_game_mode);
    CHECK(decoded.ui_action_result == -1);
    CHECK(decoded.fresh_game_init_count == source.fresh_game_init_count);
    CHECK(decoded.unknown_0041F5AC == source.unknown_0041F5AC);
    CHECK(decoded.wheel_rotation_fraction == source.wheel_rotation_fraction);
    CHECK(decoded.wheel_spin_offset == source.wheel_spin_offset);
    CHECK(decoded.saved_game_resume_marker == 1U);
    CHECK(decoded.fullscreen_windowed_selector == UINT32_MAX);
    CHECK(decoded.display_pixel_depth == 16);
    CHECK(decoded.grid_values[0] == -1);
    CHECK(decoded.matching_card_values[15] == 7);
    CHECK(strcmp(decoded.leaderboard_names[49],
                 source.leaderboard_names[49]) == 0);
    CHECK(decoded.leaderboard_scores[49] == source.leaderboard_scores[49]);
    CHECK(decoded.companion_grid_values[24] ==
          source.companion_grid_values[24]);
    return 0;
}

static int test_truncated_input_does_not_mutate_output(void)
{
    SpinWinSettings source;
    SpinWinSettings output;
    SpinWinSettings before;
    uint8_t buffer[2048];
    size_t written = 0U;

    fill_settings(&source);
    fill_settings(&output);
    memset(output.leaderboard_names[0], 'Z', SPINWIN_SETTINGS_NAME_CAPACITY);
    before = output;

    CHECK(spinwin_settings_encode(&source, buffer, sizeof(buffer), &written) ==
          SPINWIN_SETTINGS_OK);
    CHECK(spinwin_settings_decode(buffer, 37U, &output, NULL) ==
          SPINWIN_SETTINGS_TRUNCATED);
    CHECK(memcmp(&output, &before, sizeof(output)) == 0);
    return 0;
}

static int test_string_bounds(void)
{
    SpinWinSettings source;
    uint8_t buffer[2048];
    size_t written = 0U;

    fill_settings(&source);
    memset(source.leaderboard_names[0], 'A', SPINWIN_SETTINGS_NAME_CAPACITY);
    CHECK(spinwin_settings_encoded_size(&source) == 0U);
    CHECK(spinwin_settings_encode(&source, buffer, sizeof(buffer), &written) ==
          SPINWIN_SETTINGS_UNTERMINATED_NAME);
    return 0;
}

static int test_oversized_input_name_rejected(void)
{
    SpinWinSettings source;
    SpinWinSettings decoded;
    uint8_t buffer[2048];
    size_t written = 0U;

    fill_settings(&source);
    CHECK(spinwin_settings_encode(&source, buffer, sizeof(buffer), &written) ==
          SPINWIN_SETTINGS_OK);

    /* The first name starts after the 316-byte pre-leaderboard prefix. */
    memset(buffer + 316U, 'A', SPINWIN_SETTINGS_NAME_CAPACITY);
    CHECK(spinwin_settings_decode(buffer, written, &decoded, NULL) ==
          SPINWIN_SETTINGS_NAME_TOO_LONG);
    return 0;
}

static int test_destination_bounds(void)
{
    SpinWinSettings source;
    uint8_t buffer[16];

    fill_settings(&source);
    CHECK(spinwin_settings_encode(&source, buffer, sizeof(buffer), NULL) ==
          SPINWIN_SETTINGS_BUFFER_TOO_SMALL);
    return 0;
}

int main(void)
{
    CHECK(test_round_trip_and_size() == 0);
    CHECK(test_truncated_input_does_not_mutate_output() == 0);
    CHECK(test_string_bounds() == 0);
    CHECK(test_oversized_input_name_rejected() == 0);
    CHECK(test_destination_bounds() == 0);
    puts("SpinWin settings-file tests: PASS");
    return 0;
}
