#include "spinwin_highscore_navigation.h"

#include <assert.h>
#include <stdio.h>

static SpinWinHighscoreNavigationState make_state(void)
{
    SpinWinHighscoreNavigationState state;

    state.saved_game_marker_8ead10 = 0xFFFFFFFFu;
    state.start_path_value_41f5ac = 1;
    state.current_audio_channel_8ead00 = 7U;
    state.resume_sound_sample_8ea57c = 0x1001U;
    state.button_sound_sample_8ea5b0 = 0x1002U;
    state.new_game_sound_sample_8ea5e8 = 0x1003U;
    state.exit_screen_flag_8ea738 = 9U;
    return state;
}

static void test_resume_positive_value_preserves_request_order(void)
{
    SpinWinHighscoreNavigationState state = make_state();
    SpinWinHighscoreNavigationResult result = spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_RESUME_SAVED_GAME, true);

    assert(result.status == SPINWIN_HIGHSCORE_NAV_APPLIED);
    assert(result.activated);
    assert(result.event_count == 4U);
    assert(result.events[0].type == SPINWIN_HIGHSCORE_EVENT_CALL_RESUME_INITIALIZER);
    assert(result.events[0].value == 0U);
    assert(result.events[1].type == SPINWIN_HIGHSCORE_EVENT_PLAY_SOUND);
    assert(result.events[1].value == 0x1001U);
    assert(result.events[1].signed_value == -1);
    assert(result.events[2].type == SPINWIN_HIGHSCORE_EVENT_STOP_SOUND_CHANNEL);
    assert(result.events[2].value == 7U);
    assert(result.events[3].type == SPINWIN_HIGHSCORE_EVENT_SET_SCREEN_LABEL);
    assert(result.events[3].value == SPINWIN_HIGHSCORE_SPIN_LABEL_ADDRESS);
    assert(state.saved_game_marker_8ead10 == 0xFFFFFFFFu);
}

static void test_resume_zero_value_routes_to_trial(void)
{
    SpinWinHighscoreNavigationState state = make_state();
    SpinWinHighscoreNavigationResult result;

    state.start_path_value_41f5ac = 0;
    result = spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_RESUME_SAVED_GAME, true);

    assert(result.status == SPINWIN_HIGHSCORE_NAV_APPLIED);
    assert(result.event_count == 3U);
    assert(result.events[0].type == SPINWIN_HIGHSCORE_EVENT_STOP_SOUND_CHANNEL);
    assert(result.events[1].type == SPINWIN_HIGHSCORE_EVENT_PLAY_SOUND);
    assert(result.events[1].value == 0x1002U);
    assert(result.events[2].type == SPINWIN_HIGHSCORE_EVENT_CALL_TRIAL_SCREEN);
    assert(result.events[2].value == SPINWIN_HIGHSCORE_TRIAL_LABEL_ADDRESS);
    assert(result.events[2].signed_value == 2);
}

static void test_negative_start_path_value_also_routes_to_trial(void)
{
    SpinWinHighscoreNavigationState state = make_state();

    state.start_path_value_41f5ac = -3;
    assert(spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_RESUME_SAVED_GAME, true).events[2].type ==
        SPINWIN_HIGHSCORE_EVENT_CALL_TRIAL_SCREEN);
}

static void test_new_game_clears_marker_between_two_sounds(void)
{
    SpinWinHighscoreNavigationState state = make_state();
    SpinWinHighscoreNavigationResult result = spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_START_NEW_GAME, true);

    assert(result.status == SPINWIN_HIGHSCORE_NAV_APPLIED);
    assert(result.event_count == 3U);
    assert(result.events[0].type == SPINWIN_HIGHSCORE_EVENT_PLAY_SOUND);
    assert(result.events[0].value == 0x1003U);
    assert(result.events[1].type == SPINWIN_HIGHSCORE_EVENT_CLEAR_SAVE_MARKER);
    assert(result.events[1].value == 0x008EAD10u);
    assert(result.events[2].type == SPINWIN_HIGHSCORE_EVENT_PLAY_SOUND);
    assert(result.events[2].value == 0x1002U);
    assert(state.saved_game_marker_8ead10 == 0U);
}

static void test_resume_and_new_game_are_unavailable_without_saved_marker(void)
{
    SpinWinHighscoreNavigationState state = make_state();

    state.saved_game_marker_8ead10 = 0U;
    assert(spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_RESUME_SAVED_GAME, true).status ==
        SPINWIN_HIGHSCORE_NAV_NOT_AVAILABLE);
    assert(spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_START_NEW_GAME, true).status ==
        SPINWIN_HIGHSCORE_NAV_NOT_AVAILABLE);
}

static void test_unactivated_action_does_not_mutate_state(void)
{
    SpinWinHighscoreNavigationState state = make_state();
    SpinWinHighscoreNavigationState before = state;
    SpinWinHighscoreNavigationResult result = spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_START_NEW_GAME, false);

    assert(result.status == SPINWIN_HIGHSCORE_NAV_NO_CHANGE);
    assert(result.event_count == 0U);
    assert(state.saved_game_marker_8ead10 == before.saved_game_marker_8ead10);
}

static void test_exit_to_title_clears_flag_plays_sound_and_sets_title(void)
{
    SpinWinHighscoreNavigationState state = make_state();
    SpinWinHighscoreNavigationResult result = spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_EXIT_TO_TITLE, true);

    assert(result.status == SPINWIN_HIGHSCORE_NAV_APPLIED);
    assert(result.screen_housekeeping_requested);
    assert(state.exit_screen_flag_8ea738 == 0U);
    assert(result.event_count == 4U);
    assert(result.events[0].type == SPINWIN_HIGHSCORE_EVENT_CLEAR_EXIT_FLAG);
    assert(result.events[0].value == 0x008EA738u);
    assert(result.events[1].type == SPINWIN_HIGHSCORE_EVENT_PLAY_SOUND);
    assert(result.events[1].value == 0x1002U);
    assert(result.events[2].type == SPINWIN_HIGHSCORE_EVENT_SET_SCREEN_LABEL);
    assert(result.events[2].value == SPINWIN_HIGHSCORE_TITLE_LABEL_ADDRESS);
    assert(result.events[3].type == SPINWIN_HIGHSCORE_EVENT_SCREEN_HOUSEKEEPING);
}

static void test_exit_housekeeping_occurs_without_click(void)
{
    SpinWinHighscoreNavigationState state = make_state();
    SpinWinHighscoreNavigationResult result = spinwin_highscore_navigation_step(
        &state, SPINWIN_HIGHSCORE_NAV_EXIT_TO_TITLE, false);

    assert(result.status == SPINWIN_HIGHSCORE_NAV_NO_CHANGE);
    assert(result.screen_housekeeping_requested);
    assert(result.event_count == 1U);
    assert(result.events[0].type == SPINWIN_HIGHSCORE_EVENT_SCREEN_HOUSEKEEPING);
    assert(state.exit_screen_flag_8ea738 == 9U);
}

static void test_hit_rectangles_are_the_recovered_local_values(void)
{
    assert(SPINWIN_HIGHSCORE_RESUME_X == 25);
    assert(SPINWIN_HIGHSCORE_RESUME_Y == 194);
    assert(SPINWIN_HIGHSCORE_RESUME_WIDTH == 142);
    assert(SPINWIN_HIGHSCORE_RESUME_HEIGHT == 115);
    assert(SPINWIN_HIGHSCORE_NEW_GAME_X == 55);
    assert(SPINWIN_HIGHSCORE_NEW_GAME_Y == 310);
    assert(SPINWIN_HIGHSCORE_NEW_GAME_WIDTH == 90);
    assert(SPINWIN_HIGHSCORE_NEW_GAME_HEIGHT == 20);
    assert(SPINWIN_HIGHSCORE_EXIT_X == 286);
    assert(SPINWIN_HIGHSCORE_EXIT_Y == 391);
    assert(SPINWIN_HIGHSCORE_EXIT_WIDTH == 249);
    assert(SPINWIN_HIGHSCORE_EXIT_HEIGHT == 12);
}

static void test_invalid_arguments_are_rejected(void)
{
    SpinWinHighscoreNavigationState state = make_state();

    assert(spinwin_highscore_navigation_step(
        NULL, SPINWIN_HIGHSCORE_NAV_EXIT_TO_TITLE, true).status ==
        SPINWIN_HIGHSCORE_NAV_INVALID_ARGUMENT);
    assert(spinwin_highscore_navigation_step(
        &state, (SpinWinHighscoreNavigationAction)99, true).status ==
        SPINWIN_HIGHSCORE_NAV_INVALID_ACTION);
}

int main(void)
{
    test_resume_positive_value_preserves_request_order();
    test_resume_zero_value_routes_to_trial();
    test_negative_start_path_value_also_routes_to_trial();
    test_new_game_clears_marker_between_two_sounds();
    test_resume_and_new_game_are_unavailable_without_saved_marker();
    test_unactivated_action_does_not_mutate_state();
    test_exit_to_title_clears_flag_plays_sound_and_sets_title();
    test_exit_housekeeping_occurs_without_click();
    test_hit_rectangles_are_the_recovered_local_values();
    test_invalid_arguments_are_rejected();
    puts("spinwin_highscore_navigation: 10 tests passed");
    return 0;
}
