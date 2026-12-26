#include "spinwin_highscore_navigation.h"

#include <string.h>

static SpinWinHighscoreNavigationResult make_result(
    SpinWinHighscoreNavigationAction action,
    bool activated)
{
    SpinWinHighscoreNavigationResult result;

    memset(&result, 0, sizeof(result));
    result.status = SPINWIN_HIGHSCORE_NAV_INVALID_ARGUMENT;
    result.action = action;
    result.activated = activated;
    return result;
}

static void append_event(
    SpinWinHighscoreNavigationResult *result,
    SpinWinHighscoreNavigationEventType type,
    uint32_t value,
    int32_t signed_value)
{
    SpinWinHighscoreNavigationEvent *event;

    if (result->event_count >= SPINWIN_HIGHSCORE_MAX_EVENTS)
        return;

    event = &result->events[result->event_count++];
    event->type = type;
    event->value = value;
    event->signed_value = signed_value;
}

static void append_sound(
    SpinWinHighscoreNavigationResult *result,
    uint32_t sample)
{
    append_event(result, SPINWIN_HIGHSCORE_EVENT_PLAY_SOUND,
                 sample, SPINWIN_HIGHSCORE_NO_SOUND_CHANNEL);
}

static void append_stop_channel(
    SpinWinHighscoreNavigationResult *result,
    uint32_t channel)
{
    append_event(result, SPINWIN_HIGHSCORE_EVENT_STOP_SOUND_CHANNEL,
                 channel, 0);
}

static void append_screen_label(
    SpinWinHighscoreNavigationResult *result,
    uint32_t string_address)
{
    append_event(result, SPINWIN_HIGHSCORE_EVENT_SET_SCREEN_LABEL,
                 string_address, 0);
}

SpinWinHighscoreNavigationResult spinwin_highscore_navigation_step(
    SpinWinHighscoreNavigationState *state,
    SpinWinHighscoreNavigationAction action,
    bool activated)
{
    SpinWinHighscoreNavigationResult result = make_result(action, activated);

    if (state == NULL)
        return result;

    if (action < SPINWIN_HIGHSCORE_NAV_RESUME_SAVED_GAME ||
        action > SPINWIN_HIGHSCORE_NAV_EXIT_TO_TITLE) {
        result.status = SPINWIN_HIGHSCORE_NAV_INVALID_ACTION;
        return result;
    }

    /* sub_00402960 is reached on both sides of the exit-control branch. */
    if (action == SPINWIN_HIGHSCORE_NAV_EXIT_TO_TITLE) {
        result.screen_housekeeping_requested = true;
        if (!activated) {
            append_event(&result, SPINWIN_HIGHSCORE_EVENT_SCREEN_HOUSEKEEPING,
                         0U, 0);
            result.status = SPINWIN_HIGHSCORE_NAV_NO_CHANGE;
            return result;
        }

        state->exit_screen_flag_8ea738 = 0U;
        append_event(&result, SPINWIN_HIGHSCORE_EVENT_CLEAR_EXIT_FLAG,
                     0x008EA738u, 0);
        append_sound(&result, state->button_sound_sample_8ea5b0);
        append_screen_label(&result, SPINWIN_HIGHSCORE_TITLE_LABEL_ADDRESS);
        append_event(&result, SPINWIN_HIGHSCORE_EVENT_SCREEN_HOUSEKEEPING,
                     0U, 0);
        result.status = SPINWIN_HIGHSCORE_NAV_APPLIED;
        return result;
    }

    if (!activated) {
        result.status = SPINWIN_HIGHSCORE_NAV_NO_CHANGE;
        return result;
    }

    /* Both resume and the alternate new-game button exist only with a save. */
    if (state->saved_game_marker_8ead10 == 0U) {
        result.status = SPINWIN_HIGHSCORE_NAV_NOT_AVAILABLE;
        return result;
    }

    if (action == SPINWIN_HIGHSCORE_NAV_START_NEW_GAME) {
        /* 0x00409B68: click sound, clear resume marker, then button sound. */
        append_sound(&result, state->new_game_sound_sample_8ea5e8);
        state->saved_game_marker_8ead10 = 0U;
        append_event(&result, SPINWIN_HIGHSCORE_EVENT_CLEAR_SAVE_MARKER,
                     0x008EAD10u, 0);
        append_sound(&result, state->button_sound_sample_8ea5b0);
        result.status = SPINWIN_HIGHSCORE_NAV_APPLIED;
        return result;
    }

    /* Resume region: 0x00409A8A, followed by its pressed-state test. */
    if (state->start_path_value_41f5ac > 0) {
        /* Original order: init(0), play, stop stored channel, set Spin label. */
        append_event(&result,
                     SPINWIN_HIGHSCORE_EVENT_CALL_RESUME_INITIALIZER,
                     0U, 0);
        append_sound(&result, state->resume_sound_sample_8ea57c);
        append_stop_channel(&result, state->current_audio_channel_8ead00);
        append_screen_label(&result, SPINWIN_HIGHSCORE_SPIN_LABEL_ADDRESS);
    } else {
        /* The non-positive branch routes through sub_00401ED0 (Trial). */
        append_stop_channel(&result, state->current_audio_channel_8ead00);
        append_sound(&result, state->button_sound_sample_8ea5b0);
        append_event(&result, SPINWIN_HIGHSCORE_EVENT_CALL_TRIAL_SCREEN,
                     SPINWIN_HIGHSCORE_TRIAL_LABEL_ADDRESS, 2);
    }

    result.status = SPINWIN_HIGHSCORE_NAV_APPLIED;
    return result;
}
