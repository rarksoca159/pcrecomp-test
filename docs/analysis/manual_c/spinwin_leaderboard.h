#ifndef SPINWIN_LEADERBOARD_H
#define SPINWIN_LEADERBOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "spinwin_input_update.h"
#include "spinwin_settings_file.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_LEADERBOARD_COUNT_PER_MODE 10U
#define SPINWIN_LEADERBOARD_MODE_COUNT 5U
#define SPINWIN_LEADERBOARD_INVALID_RANK (-1)

typedef enum SpinWinLeaderboardStatus {
    SPINWIN_LEADERBOARD_INSERTED = 0,
    SPINWIN_LEADERBOARD_NOT_QUALIFIED = 1,
    SPINWIN_LEADERBOARD_INVALID_ARGUMENT = 2,
    SPINWIN_LEADERBOARD_INVALID_MODE = 3,
    SPINWIN_LEADERBOARD_UNTERMINATED_NAME = 4
} SpinWinLeaderboardStatus;

typedef struct SpinWinLeaderboardInsertResult {
    SpinWinLeaderboardStatus status;
    bool inserted;
    int32_t rank;
} SpinWinLeaderboardInsertResult;

/*
 * Reconstructs the ranking-table operation in sub_00402110.
 *
 * The original scans ten signed 32-bit values for the selected mode, inserts
 * the name at the first qualifying rank, shifts lower entries down, and
 * stores the new score. The original helper receives an unbounded C string;
 * this host model requires a NUL within name_capacity and within the original
 * 12-byte destination slot.
 */
SpinWinLeaderboardInsertResult spinwin_insert_leaderboard_entry(
    SpinWinSettings *settings,
    uint32_t mode,
    int32_t score,
    const char *name,
    size_t name_capacity);

typedef struct SpinWinNameEntryCompletionState {
    SpinWinSettings *settings;
    uint32_t text_entry_guard_8eacf0;
    uint32_t sound_sample_8ea574;
} SpinWinNameEntryCompletionState;

typedef struct SpinWinNameEntryCompletionResult {
    SpinWinLeaderboardStatus status;
    bool inserted;
    int32_t rank;
    int32_t submitted_score;

    bool text_entry_guard_cleared;
    bool play_sound_requested;
    int32_t sound_channel;
    uint32_t sound_sample;
} SpinWinNameEntryCompletionResult;

/*
 * Reconstructs sub_004022C0. callback_argument is deliberately ignored by
 * the original function. The name comes from the buffer held by the text
 * input state. Sound playback is returned as a request; no FMOD API is called.
 */
SpinWinNameEntryCompletionResult spinwin_name_entry_complete(
    SpinWinNameEntryCompletionState *state,
    const SpinWinInputUpdateState *text_input,
    int32_t callback_argument);

#ifdef __cplusplus
}
#endif

#endif
