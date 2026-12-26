#include "spinwin_leaderboard.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void fill_descending_group(SpinWinSettings *settings, size_t mode)
{
    size_t rank;
    const size_t base = mode * SPINWIN_LEADERBOARD_COUNT_PER_MODE;

    for (rank = 0U; rank < SPINWIN_LEADERBOARD_COUNT_PER_MODE; ++rank) {
        settings->leaderboard_scores[base + rank] =
            100 - (int32_t)(rank * 10U);
        (void)snprintf(settings->leaderboard_names[base + rank],
                       SPINWIN_SETTINGS_NAME_CAPACITY,
                       "P%02u", (unsigned)rank);
    }
}

static void fill_ascending_group(SpinWinSettings *settings, size_t mode)
{
    size_t rank;
    const size_t base = mode * SPINWIN_LEADERBOARD_COUNT_PER_MODE;

    for (rank = 0U; rank < SPINWIN_LEADERBOARD_COUNT_PER_MODE; ++rank) {
        settings->leaderboard_scores[base + rank] =
            10 + (int32_t)(rank * 10U);
        (void)snprintf(settings->leaderboard_names[base + rank],
                       SPINWIN_SETTINGS_NAME_CAPACITY,
                       "P%02u", (unsigned)rank);
    }
}

static void test_descending_score_inserts_and_shifts_both_arrays(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardInsertResult result;

    memset(&settings, 0, sizeof(settings));
    fill_descending_group(&settings, 0U);
    settings.high_score_insert_rank = -99;

    result = spinwin_insert_leaderboard_entry(
        &settings, 0U, 95, "NEW", 4U);

    assert(result.status == SPINWIN_LEADERBOARD_INSERTED);
    assert(result.inserted);
    assert(result.rank == 1);
    assert(settings.high_score_insert_rank == 1);
    assert(settings.leaderboard_scores[0] == 100);
    assert(settings.leaderboard_scores[1] == 95);
    assert(settings.leaderboard_scores[2] == 90);
    assert(strcmp(settings.leaderboard_names[1], "NEW") == 0);
    assert(strcmp(settings.leaderboard_names[2], "P01") == 0);
    assert(settings.leaderboard_scores[9] == 20);
}

static void test_descending_tie_is_inserted_after_existing_equal_score(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardInsertResult result;

    memset(&settings, 0, sizeof(settings));
    fill_descending_group(&settings, 1U);

    result = spinwin_insert_leaderboard_entry(
        &settings, 1U, 90, "TIE", 4U);

    assert(result.inserted);
    assert(result.rank == 2);
    assert(settings.leaderboard_scores[11] == 90);
    assert(strcmp(settings.leaderboard_names[11], "P01") == 0);
    assert(settings.leaderboard_scores[12] == 90);
    assert(strcmp(settings.leaderboard_names[12], "TIE") == 0);
}

static void test_fortune_mode_is_ascending_and_places_ties_after_existing(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardInsertResult result;

    memset(&settings, 0, sizeof(settings));
    fill_ascending_group(&settings, 4U);

    result = spinwin_insert_leaderboard_entry(
        &settings, 4U, 20, "TIE", 4U);

    assert(result.inserted);
    assert(result.rank == 2);
    assert(settings.leaderboard_scores[40] == 10);
    assert(settings.leaderboard_scores[41] == 20);
    assert(strcmp(settings.leaderboard_names[41], "P01") == 0);
    assert(settings.leaderboard_scores[42] == 20);
    assert(strcmp(settings.leaderboard_names[42], "TIE") == 0);
    assert(settings.leaderboard_scores[43] == 30);
}

static void test_last_rank_overwrites_without_shifting(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardInsertResult result;

    memset(&settings, 0, sizeof(settings));
    fill_descending_group(&settings, 2U);

    result = spinwin_insert_leaderboard_entry(
        &settings, 2U, 11, "LAST", 5U);

    assert(result.inserted);
    assert(result.rank == 9);
    assert(settings.leaderboard_scores[29] == 11);
    assert(strcmp(settings.leaderboard_names[29], "LAST") == 0);
}

static void test_unqualified_entry_does_not_mutate_table_or_rank(void)
{
    SpinWinSettings settings;
    SpinWinSettings before;
    SpinWinLeaderboardInsertResult result;

    memset(&settings, 0, sizeof(settings));
    fill_descending_group(&settings, 0U);
    settings.high_score_insert_rank = 1234;
    before = settings;

    result = spinwin_insert_leaderboard_entry(
        &settings, 0U, 5, "LOW", 4U);

    assert(result.status == SPINWIN_LEADERBOARD_NOT_QUALIFIED);
    assert(!result.inserted);
    assert(result.rank == SPINWIN_LEADERBOARD_INVALID_RANK);
    assert(memcmp(&settings, &before, sizeof(settings)) == 0);
}

static void test_empty_and_eleven_character_names_fit_slot(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardInsertResult result;
    const char eleven_chars[] = "12345678901";

    memset(&settings, 0, sizeof(settings));
    fill_descending_group(&settings, 0U);

    result = spinwin_insert_leaderboard_entry(
        &settings, 0U, 200, "", 1U);
    assert(result.inserted);
    assert(settings.leaderboard_names[0][0] == '\0');

    result = spinwin_insert_leaderboard_entry(
        &settings, 0U, 199, eleven_chars, sizeof(eleven_chars));
    assert(result.inserted);
    assert(result.rank == 1);
    assert(memcmp(settings.leaderboard_names[1], eleven_chars, 12U) == 0);
}

static void test_invalid_mode_and_unterminated_name_are_rejected(void)
{
    SpinWinSettings settings;
    SpinWinLeaderboardInsertResult result;
    const char unterminated[SPINWIN_SETTINGS_NAME_CAPACITY] = {
        '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '1', '2'
    };

    memset(&settings, 0, sizeof(settings));
    result = spinwin_insert_leaderboard_entry(
        &settings, 5U, 100, "BAD", 4U);
    assert(result.status == SPINWIN_LEADERBOARD_INVALID_MODE);

    result = spinwin_insert_leaderboard_entry(
        &settings, 0U, 100, unterminated, sizeof(unterminated));
    assert(result.status == SPINWIN_LEADERBOARD_UNTERMINATED_NAME);
    assert(!result.inserted);
}

static void test_name_callback_uses_credit_score_and_requests_fmod_sound(void)
{
    SpinWinSettings settings;
    SpinWinInputUpdateState input;
    SpinWinNameEntryCompletionState callback_state;
    SpinWinNameEntryCompletionResult result;
    uint8_t name[SPINWIN_SETTINGS_NAME_CAPACITY] = "PLAYER";

    memset(&settings, 0, sizeof(settings));
    memset(&input, 0, sizeof(input));
    fill_descending_group(&settings, 0U);
    settings.selected_game_mode = 0U;
    settings.current_score_credits = 95;
    input.text_buffer_8ecf48 = name;
    input.text_buffer_capacity = sizeof(name);
    callback_state.settings = &settings;
    callback_state.text_entry_guard_8eacf0 = UINT32_MAX;
    callback_state.sound_sample_8ea574 = UINT32_C(0x1234ABCD);

    result = spinwin_name_entry_complete(&callback_state, &input, 0);

    assert(result.status == SPINWIN_LEADERBOARD_INSERTED);
    assert(result.inserted);
    assert(result.rank == 1);
    assert(result.submitted_score == 95);
    assert(strcmp(settings.leaderboard_names[1], "PLAYER") == 0);
    assert(callback_state.text_entry_guard_8eacf0 == 0U);
    assert(result.text_entry_guard_cleared);
    assert(result.play_sound_requested);
    assert(result.sound_channel == -1);
    assert(result.sound_sample == UINT32_C(0x1234ABCD));
}

static void test_fortune_callback_uses_fortune_spin_count_and_ignores_cancel(void)
{
    SpinWinSettings settings;
    SpinWinInputUpdateState input;
    SpinWinNameEntryCompletionState callback_state;
    SpinWinNameEntryCompletionResult result;
    uint8_t name[SPINWIN_SETTINGS_NAME_CAPACITY] = "FORTUNE";

    memset(&settings, 0, sizeof(settings));
    memset(&input, 0, sizeof(input));
    fill_ascending_group(&settings, 4U);
    settings.selected_game_mode = 4U;
    settings.fortune_spin_count = 15U;
    input.text_buffer_8ecf48 = name;
    input.text_buffer_capacity = sizeof(name);
    callback_state.settings = &settings;
    callback_state.text_entry_guard_8eacf0 = 1U;
    callback_state.sound_sample_8ea574 = 77U;

    result = spinwin_name_entry_complete(&callback_state, &input, -1);

    assert(result.status == SPINWIN_LEADERBOARD_INSERTED);
    assert(result.inserted);
    assert(result.rank == 1);
    assert(result.submitted_score == 15);
    assert(settings.leaderboard_scores[41] == 15);
    assert(strcmp(settings.leaderboard_names[41], "FORTUNE") == 0);
    assert(result.text_entry_guard_cleared);
    assert(result.play_sound_requested);
    assert(result.sound_channel == -1);
    assert(result.sound_sample == 77U);
}

static void test_callback_clears_guard_and_plays_sound_even_without_record(void)
{
    SpinWinSettings settings;
    SpinWinInputUpdateState input;
    SpinWinNameEntryCompletionState callback_state;
    SpinWinNameEntryCompletionResult result;
    uint8_t name[SPINWIN_SETTINGS_NAME_CAPACITY] = "LOW";

    memset(&settings, 0, sizeof(settings));
    memset(&input, 0, sizeof(input));
    fill_descending_group(&settings, 2U);
    settings.selected_game_mode = 2U;
    settings.current_score_credits = -1;
    input.text_buffer_8ecf48 = name;
    input.text_buffer_capacity = sizeof(name);
    callback_state.settings = &settings;
    callback_state.text_entry_guard_8eacf0 = UINT32_MAX;
    callback_state.sound_sample_8ea574 = 9U;

    result = spinwin_name_entry_complete(&callback_state, &input, 0);

    assert(result.status == SPINWIN_LEADERBOARD_NOT_QUALIFIED);
    assert(!result.inserted);
    assert(callback_state.text_entry_guard_8eacf0 == 0U);
    assert(result.text_entry_guard_cleared);
    assert(result.play_sound_requested);
    assert(result.sound_channel == -1);
    assert(result.sound_sample == 9U);
}

static void test_callback_rejects_missing_host_buffer(void)
{
    SpinWinSettings settings;
    SpinWinInputUpdateState input;
    SpinWinNameEntryCompletionState callback_state;
    SpinWinNameEntryCompletionResult result;

    memset(&settings, 0, sizeof(settings));
    memset(&input, 0, sizeof(input));
    callback_state.settings = &settings;
    callback_state.text_entry_guard_8eacf0 = 3U;
    callback_state.sound_sample_8ea574 = 4U;

    result = spinwin_name_entry_complete(&callback_state, &input, 0);
    assert(result.status == SPINWIN_LEADERBOARD_INVALID_ARGUMENT);
    assert(!result.text_entry_guard_cleared);
    assert(callback_state.text_entry_guard_8eacf0 == 3U);
    assert(!result.play_sound_requested);
}

int main(void)
{
    test_descending_score_inserts_and_shifts_both_arrays();
    test_descending_tie_is_inserted_after_existing_equal_score();
    test_fortune_mode_is_ascending_and_places_ties_after_existing();
    test_last_rank_overwrites_without_shifting();
    test_unqualified_entry_does_not_mutate_table_or_rank();
    test_empty_and_eleven_character_names_fit_slot();
    test_invalid_mode_and_unterminated_name_are_rejected();
    test_name_callback_uses_credit_score_and_requests_fmod_sound();
    test_fortune_callback_uses_fortune_spin_count_and_ignores_cancel();
    test_callback_clears_guard_and_plays_sound_even_without_record();
    test_callback_rejects_missing_host_buffer();
    return 0;
}
