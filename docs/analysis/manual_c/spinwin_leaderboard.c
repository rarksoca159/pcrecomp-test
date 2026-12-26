#include "spinwin_leaderboard.h"

#include <string.h>

static int32_t uint32_bits_to_int32(uint32_t bits)
{
    int32_t value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

static SpinWinLeaderboardInsertResult make_insert_result(
    SpinWinLeaderboardStatus status)
{
    SpinWinLeaderboardInsertResult result;

    result.status = status;
    result.inserted = false;
    result.rank = SPINWIN_LEADERBOARD_INVALID_RANK;
    return result;
}

SpinWinLeaderboardInsertResult spinwin_insert_leaderboard_entry(
    SpinWinSettings *settings,
    uint32_t mode,
    int32_t score,
    const char *name,
    size_t name_capacity)
{
    SpinWinLeaderboardInsertResult result = make_insert_result(
        SPINWIN_LEADERBOARD_INVALID_ARGUMENT);
    size_t mode_base;
    size_t name_length;
    size_t rank;
    size_t entry_index;
    const char *terminator;

    if (settings == NULL || name == NULL || name_capacity == 0U) {
        return result;
    }
    if (mode >= SPINWIN_LEADERBOARD_MODE_COUNT) {
        result.status = SPINWIN_LEADERBOARD_INVALID_MODE;
        return result;
    }

    /* Each original name slot is exactly 12 bytes, including its NUL. */
    terminator = (const char *)memchr(
        name, '\0',
        name_capacity < SPINWIN_SETTINGS_NAME_CAPACITY
            ? name_capacity
            : SPINWIN_SETTINGS_NAME_CAPACITY);
    if (terminator == NULL) {
        result.status = SPINWIN_LEADERBOARD_UNTERMINATED_NAME;
        return result;
    }
    name_length = (size_t)(terminator - name);

    mode_base = (size_t)mode * SPINWIN_LEADERBOARD_COUNT_PER_MODE;
    for (rank = 0U; rank < SPINWIN_LEADERBOARD_COUNT_PER_MODE; ++rank) {
        const int32_t existing =
            settings->leaderboard_scores[mode_base + rank];
        const bool qualifies = mode == 4U
            ? score < existing
            : score > existing;

        if (qualifies) {
            break;
        }
    }

    if (rank == SPINWIN_LEADERBOARD_COUNT_PER_MODE) {
        result.status = SPINWIN_LEADERBOARD_NOT_QUALIFIED;
        return result;
    }

    entry_index = mode_base + rank;

    /* Keep rank 9 as the final slot; earlier ranks shift the tail down. */
    if (rank + 1U < SPINWIN_LEADERBOARD_COUNT_PER_MODE) {
        const size_t entries_to_move =
            SPINWIN_LEADERBOARD_COUNT_PER_MODE - rank - 1U;
        memmove(&settings->leaderboard_scores[entry_index + 1U],
                &settings->leaderboard_scores[entry_index],
                entries_to_move * sizeof(settings->leaderboard_scores[0]));
        memmove(&settings->leaderboard_names[entry_index + 1U],
                &settings->leaderboard_names[entry_index],
                entries_to_move * sizeof(settings->leaderboard_names[0]));
    }

    memcpy(settings->leaderboard_names[entry_index], name, name_length + 1U);
    settings->leaderboard_scores[entry_index] = score;
    settings->high_score_insert_rank = (int32_t)rank;

    result.status = SPINWIN_LEADERBOARD_INSERTED;
    result.inserted = true;
    result.rank = (int32_t)rank;
    return result;
}

SpinWinNameEntryCompletionResult spinwin_name_entry_complete(
    SpinWinNameEntryCompletionState *state,
    const SpinWinInputUpdateState *text_input,
    int32_t callback_argument)
{
    SpinWinNameEntryCompletionResult result;
    SpinWinLeaderboardInsertResult insert_result;
    SpinWinSettings *settings;
    uint32_t mode;
    int32_t score;

    (void)callback_argument;

    result.status = SPINWIN_LEADERBOARD_INVALID_ARGUMENT;
    result.inserted = false;
    result.rank = SPINWIN_LEADERBOARD_INVALID_RANK;
    result.submitted_score = 0;
    result.text_entry_guard_cleared = false;
    result.play_sound_requested = false;
    result.sound_channel = -1;
    result.sound_sample = 0U;

    if (state == NULL || state->settings == NULL || text_input == NULL ||
        text_input->text_buffer_8ecf48 == NULL ||
        text_input->text_buffer_capacity == 0U) {
        return result;
    }

    settings = state->settings;
    mode = settings->selected_game_mode;
    score = mode == 4U
        ? uint32_bits_to_int32(settings->fortune_spin_count)
        : settings->current_score_credits;

    insert_result = spinwin_insert_leaderboard_entry(
        settings,
        mode,
        score,
        (const char *)text_input->text_buffer_8ecf48,
        text_input->text_buffer_capacity);

    /* The PE performs these operations regardless of the insert result. */
    state->text_entry_guard_8eacf0 = 0U;
    result.text_entry_guard_cleared = true;
    result.play_sound_requested = true;
    result.sound_channel = -1;
    result.sound_sample = state->sound_sample_8ea574;

    result.status = insert_result.status;
    result.inserted = insert_result.inserted;
    result.rank = insert_result.rank;
    result.submitted_score = score;
    return result;
}
