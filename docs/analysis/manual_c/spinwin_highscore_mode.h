#ifndef SPINWIN_HIGHSCORE_MODE_H
#define SPINWIN_HIGHSCORE_MODE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_HIGHSCORE_MODE_COUNT 5u
#define SPINWIN_HIGHSCORE_BASIC_MODE_COUNT 3u
#define SPINWIN_HIGHSCORE_INVALID_RANK (-1)
#define SPINWIN_HIGHSCORE_NO_SOUND_CHANNEL (-1)

typedef enum SpinWinHighscoreMode {
    SPINWIN_HIGHSCORE_MODE_ORIGINAL_CLASSIC = 0,
    SPINWIN_HIGHSCORE_MODE_STAIRWAY = 1,
    SPINWIN_HIGHSCORE_MODE_MEMORY = 2,
    SPINWIN_HIGHSCORE_MODE_MARATHON = 3,
    SPINWIN_HIGHSCORE_MODE_FORTUNE = 4
} SpinWinHighscoreMode;

typedef enum SpinWinHighscoreModeAction {
    /* Click the three-choice selector at 0x00409C04. */
    SPINWIN_HIGHSCORE_ACTION_CYCLE_BASIC_MODE = 0,
    /* Click the confirmation region at 0x00409B8E. */
    SPINWIN_HIGHSCORE_ACTION_CONFIRM_BASIC_MODE = 1,
    /* Click the Marathon row at 0x00409CA4. */
    SPINWIN_HIGHSCORE_ACTION_SELECT_MARATHON = 2,
    /* Click the Fortune row at 0x00409D3F. */
    SPINWIN_HIGHSCORE_ACTION_SELECT_FORTUNE = 3
} SpinWinHighscoreModeAction;

typedef enum SpinWinHighscoreModeStatus {
    SPINWIN_HIGHSCORE_MODE_APPLIED = 0,
    SPINWIN_HIGHSCORE_MODE_NO_CHANGE = 1,
    SPINWIN_HIGHSCORE_MODE_INVALID_ARGUMENT = 2,
    SPINWIN_HIGHSCORE_MODE_INVALID_ACTION = 3
} SpinWinHighscoreModeStatus;

/*
 * The six fields mirror the globals touched by the mode controls in
 * sub_00409A00. The names retain their guest addresses to avoid overclaiming
 * meanings for the two raw UI-state fields.
 */
typedef struct SpinWinHighscoreModeState {
    int32_t basic_mode_index_8eaf50;
    int32_t selected_mode_8ea718;
    int32_t mode_transition_guard_8ea714;
    int32_t pending_mode_selection_8eae84;
    int32_t action_result_41f5a0;
    int32_t high_score_insert_rank_41f5a8;
    uint32_t selection_sound_sample_8ea5e4;
} SpinWinHighscoreModeState;

typedef struct SpinWinHighscoreModeResult {
    SpinWinHighscoreModeStatus status;
    SpinWinHighscoreModeAction action;
    int32_t previous_mode;
    int32_t selected_mode;
    int32_t basic_mode_index;

    bool transition_requested;
    uint32_t transition_description_address;
    const char *transition_description;

    uint32_t sound_request_count;
    int32_t sound_channel;
    uint32_t sound_sample;
} SpinWinHighscoreModeResult;

/*
 * Applies one already-activated mode-control action from sub_00409A00.
 *
 * `activated` represents the combined result of the guest's hover-region
 * test (sub_0040B6B0) and button-state gate (sub_0040B680). This function
 * does not inspect pointer state or call the original rendering/audio APIs.
 */
SpinWinHighscoreModeResult spinwin_highscore_mode_apply_action(
    SpinWinHighscoreModeState *state,
    SpinWinHighscoreModeAction action,
    bool activated);

/* Returns the embedded description and original guest VA for mode 0..4. */
const char *spinwin_highscore_mode_description(
    uint32_t mode,
    uint32_t *guest_address);

#ifdef __cplusplus
}
#endif

#endif
