#ifndef SPINWIN_HIGHSCORE_NAVIGATION_H
#define SPINWIN_HIGHSCORE_NAVIGATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Local, half-open hit rectangles relative to the object at 0x00917F84. */
#define SPINWIN_HIGHSCORE_RESUME_X 25
#define SPINWIN_HIGHSCORE_RESUME_Y 194
#define SPINWIN_HIGHSCORE_RESUME_WIDTH 142
#define SPINWIN_HIGHSCORE_RESUME_HEIGHT 115

#define SPINWIN_HIGHSCORE_NEW_GAME_X 55
#define SPINWIN_HIGHSCORE_NEW_GAME_Y 310
#define SPINWIN_HIGHSCORE_NEW_GAME_WIDTH 90
#define SPINWIN_HIGHSCORE_NEW_GAME_HEIGHT 20

#define SPINWIN_HIGHSCORE_EXIT_X 286
#define SPINWIN_HIGHSCORE_EXIT_Y 391
#define SPINWIN_HIGHSCORE_EXIT_WIDTH 249
#define SPINWIN_HIGHSCORE_EXIT_HEIGHT 12

#define SPINWIN_HIGHSCORE_TRIAL_LABEL_ADDRESS 0x00423744u
#define SPINWIN_HIGHSCORE_TITLE_LABEL_ADDRESS 0x004237F4u
#define SPINWIN_HIGHSCORE_SPIN_LABEL_ADDRESS 0x00423A38u
#define SPINWIN_HIGHSCORE_NO_SOUND_CHANNEL (-1)
#define SPINWIN_HIGHSCORE_MAX_EVENTS 5u

typedef enum SpinWinHighscoreNavigationAction {
    SPINWIN_HIGHSCORE_NAV_RESUME_SAVED_GAME = 0,
    SPINWIN_HIGHSCORE_NAV_START_NEW_GAME = 1,
    SPINWIN_HIGHSCORE_NAV_EXIT_TO_TITLE = 2
} SpinWinHighscoreNavigationAction;

typedef enum SpinWinHighscoreNavigationStatus {
    SPINWIN_HIGHSCORE_NAV_APPLIED = 0,
    SPINWIN_HIGHSCORE_NAV_NO_CHANGE = 1,
    SPINWIN_HIGHSCORE_NAV_NOT_AVAILABLE = 2,
    SPINWIN_HIGHSCORE_NAV_INVALID_ARGUMENT = 3,
    SPINWIN_HIGHSCORE_NAV_INVALID_ACTION = 4
} SpinWinHighscoreNavigationStatus;

typedef enum SpinWinHighscoreNavigationEventType {
    SPINWIN_HIGHSCORE_EVENT_CALL_RESUME_INITIALIZER = 0,
    SPINWIN_HIGHSCORE_EVENT_PLAY_SOUND = 1,
    SPINWIN_HIGHSCORE_EVENT_STOP_SOUND_CHANNEL = 2,
    SPINWIN_HIGHSCORE_EVENT_SET_SCREEN_LABEL = 3,
    SPINWIN_HIGHSCORE_EVENT_CALL_TRIAL_SCREEN = 4,
    SPINWIN_HIGHSCORE_EVENT_CLEAR_SAVE_MARKER = 5,
    SPINWIN_HIGHSCORE_EVENT_CLEAR_EXIT_FLAG = 6,
    SPINWIN_HIGHSCORE_EVENT_SCREEN_HOUSEKEEPING = 7
} SpinWinHighscoreNavigationEventType;

typedef struct SpinWinHighscoreNavigationState {
    uint32_t saved_game_marker_8ead10;
    int32_t start_path_value_41f5ac;
    uint32_t current_audio_channel_8ead00;
    uint32_t resume_sound_sample_8ea57c;
    uint32_t button_sound_sample_8ea5b0;
    uint32_t new_game_sound_sample_8ea5e8;
    uint32_t exit_screen_flag_8ea738;
} SpinWinHighscoreNavigationState;

typedef struct SpinWinHighscoreNavigationEvent {
    SpinWinHighscoreNavigationEventType type;
    uint32_t value;
    int32_t signed_value;
} SpinWinHighscoreNavigationEvent;

typedef struct SpinWinHighscoreNavigationResult {
    SpinWinHighscoreNavigationStatus status;
    SpinWinHighscoreNavigationAction action;
    bool activated;
    bool screen_housekeeping_requested;
    size_t event_count;
    SpinWinHighscoreNavigationEvent events[SPINWIN_HIGHSCORE_MAX_EVENTS];
} SpinWinHighscoreNavigationResult;

/*
 * Reconstructs the start/resume/new-game/exit action paths in sub_00409A00.
 * activated is the combined outcome of the original pointer-region test
 * (sub_0040B6B0) and button-state gate (sub_0040B680). Ordered requests are
 * returned; FMOD and guest UI/screen routines are not called.
 */
SpinWinHighscoreNavigationResult spinwin_highscore_navigation_step(
    SpinWinHighscoreNavigationState *state,
    SpinWinHighscoreNavigationAction action,
    bool activated);

#ifdef __cplusplus
}
#endif

#endif
