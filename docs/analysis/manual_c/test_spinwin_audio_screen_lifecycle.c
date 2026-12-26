#include "spinwin_audio_screen_lifecycle.h"

#include <assert.h>
#include <stdio.h>

static void test_title_stops_ambience_before_intro(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_screen_dispatch_plan(
        SPINWIN_SCREEN_TITLE, 0);
    assert(p.event_count == 4U);
    assert(p.events[0].type == SPINWIN_AUDIO_SCREEN_STOP_CHANNEL);
    assert(p.events[0].address == SPINWIN_AUDIO_CHANNEL_BACK_AMBIENCE_1);
    assert(p.events[1].type == SPINWIN_AUDIO_SCREEN_STOP_CHANNEL);
    assert(p.events[1].address == SPINWIN_AUDIO_CHANNEL_BACK_AMBIENCE_2);
    assert(p.events[2].type == SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT);
    assert(p.events[2].address == SPINWIN_AUDIO_SAMPLE_INTRO);
    assert(p.events[3].type == SPINWIN_AUDIO_SCREEN_STORE_CHANNEL);
    assert(p.events[3].address == SPINWIN_AUDIO_CHANNEL_INTRO);
}

static void test_prices_stops_intro_before_trophy_loop(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_screen_dispatch_plan(
        SPINWIN_SCREEN_PRICES, 0);
    assert(p.event_count == 3U);
    assert(p.events[0].type == SPINWIN_AUDIO_SCREEN_STOP_CHANNEL);
    assert(p.events[0].address == SPINWIN_AUDIO_CHANNEL_INTRO);
    assert(p.events[1].type == SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT);
    assert(p.events[1].address == SPINWIN_AUDIO_SAMPLE_TROPHY_LOOP);
    assert(p.events[2].type == SPINWIN_AUDIO_SCREEN_STORE_CHANNEL);
    assert(p.events[2].address == SPINWIN_AUDIO_CHANNEL_TROPHY_LOOP);
}

static void test_trial_zero_uses_configured_full_board_jingle(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_screen_dispatch_plan(
        SPINWIN_SCREEN_TRIAL, 0);
    assert(p.event_count == 2U);
    assert(p.events[0].type == SPINWIN_AUDIO_SCREEN_PLAY_CONFIGURED);
    assert(p.events[0].address == SPINWIN_AUDIO_SAMPLE_TRIAL_FULL_BOARD);
    assert(p.events[0].frequency == -1);
    assert(p.events[0].volume == 200);
    assert(p.events[0].pan == -1);
    assert(p.events[1].type == SPINWIN_AUDIO_SCREEN_STORE_CHANNEL);
    assert(p.events[1].address == SPINWIN_AUDIO_CHANNEL_TRIAL_JINGLE);
}

static void test_trial_nonzero_uses_success_one(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_screen_dispatch_plan(
        SPINWIN_SCREEN_TRIAL, 2);
    assert(p.event_count == 2U);
    assert(p.events[0].type == SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT);
    assert(p.events[0].address == SPINWIN_AUDIO_SAMPLE_SUCCESS1);
    assert(p.events[1].type == SPINWIN_AUDIO_SCREEN_STORE_CHANNEL);
}

static void test_loading_spin_and_game_dispatch_no_direct_audio(void)
{
    int32_t state;
    for (state = SPINWIN_SCREEN_LOADING; state <= SPINWIN_SCREEN_GAME; ++state) {
        SpinWinAudioScreenPlan p = spinwin_audio_screen_dispatch_plan(state, 0);
        if (state == SPINWIN_SCREEN_TRIAL)
            continue;
        assert(p.event_count == 0U);
    }
}

static void test_trial_order_control_stops_jingle_and_sets_order_text(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_trial_order_control_plan(true);
    assert(p.event_count == 2U);
    assert(p.events[0].type == SPINWIN_AUDIO_SCREEN_STOP_CHANNEL);
    assert(p.events[0].address == SPINWIN_AUDIO_CHANNEL_TRIAL_JINGLE);
    assert(p.events[1].type == SPINWIN_AUDIO_SCREEN_SET_TEXT);
    assert(p.events[1].address == SPINWIN_AUDIO_TRIAL_ORDER_URL);
}

static void test_trial_order_control_does_nothing_without_activation(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_trial_order_control_plan(false);
    assert(p.event_count == 0U);
}

static void test_trial_control_requires_activation(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_trial_control_plan(false, 0);
    assert(p.event_count == 0U);
}

static void test_trial_state_zero_returns_to_title_without_fmod_close(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_trial_control_plan(true, 0);
    assert(p.event_count == 3U);
    assert(p.events[0].type == SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT);
    assert(p.events[0].address == SPINWIN_AUDIO_SAMPLE_TICK);
    assert(p.events[1].type == SPINWIN_AUDIO_SCREEN_STOP_CHANNEL);
    assert(p.events[1].address == SPINWIN_AUDIO_CHANNEL_TRIAL_JINGLE);
    assert(p.events[2].type == SPINWIN_AUDIO_SCREEN_SET_LABEL);
    assert(p.events[2].address == SPINWIN_AUDIO_SCREEN_LABEL_TITLE);
}

static void test_trial_states_one_and_two_cleanup_audio(void)
{
    int32_t state;
    for (state = 1; state <= 2; ++state) {
        SpinWinAudioScreenPlan p = spinwin_audio_trial_control_plan(true, state);
        assert(p.event_count == 3U);
        assert(p.events[0].type == SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT);
        assert(p.events[1].type == SPINWIN_AUDIO_SCREEN_STOP_CHANNEL);
        assert(p.events[2].type == SPINWIN_AUDIO_SCREEN_CALL_CLEANUP);
        assert(p.events[2].address == 0x00401770u);
    }
}

static void test_unknown_trial_state_emits_no_audio(void)
{
    SpinWinAudioScreenPlan p = spinwin_audio_trial_control_plan(true, 3);
    assert(p.event_count == 0U);
}

int main(void)
{
    test_title_stops_ambience_before_intro();
    test_prices_stops_intro_before_trophy_loop();
    test_trial_zero_uses_configured_full_board_jingle();
    test_trial_nonzero_uses_success_one();
    test_loading_spin_and_game_dispatch_no_direct_audio();
    test_trial_order_control_stops_jingle_and_sets_order_text();
    test_trial_order_control_does_nothing_without_activation();
    test_trial_control_requires_activation();
    test_trial_state_zero_returns_to_title_without_fmod_close();
    test_trial_states_one_and_two_cleanup_audio();
    test_unknown_trial_state_emits_no_audio();
    puts("spinwin_audio_screen_lifecycle: 11 tests passed");
    return 0;
}
