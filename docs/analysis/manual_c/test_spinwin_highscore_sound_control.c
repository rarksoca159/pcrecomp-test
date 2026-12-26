#include "spinwin_highscore_sound_control.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static SpinWinHighscoreSoundControlState make_state(void)
{
    SpinWinHighscoreSoundControlState state;
    size_t i;

    memset(&state, 0, sizeof(state));
    state.hit_test_passed = true;
    state.button_gate_passed = true;
    state.audio_channel_8ead00 = 77U;
    state.text_state_marker_8ed568 = 5U;
    for (i = 0; i < SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT; ++i)
        state.sample_handle_values[i] = 0x2000u + (uint32_t)i;
    return state;
}

static void test_hit_test_failure_does_nothing(void)
{
    SpinWinHighscoreSoundControlState state = make_state();
    SpinWinHighscoreSoundControlResult result;

    state.hit_test_passed = false;
    result = spinwin_highscore_sound_control_step(&state);
    assert(!result.activated);
    assert(result.event_count == 0U);
    assert(state.text_state_marker_8ed568 == 5U);
}

static void test_button_gate_failure_does_nothing(void)
{
    SpinWinHighscoreSoundControlState state = make_state();
    SpinWinHighscoreSoundControlResult result;

    state.button_gate_passed = false;
    result = spinwin_highscore_sound_control_step(&state);
    assert(!result.activated);
    assert(result.event_count == 0U);
    assert(state.text_state_marker_8ed568 == 5U);
}

static void test_cleanup_guard_false_stops_plays_and_sets_marker(void)
{
    SpinWinHighscoreSoundControlState state = make_state();
    SpinWinHighscoreSoundControlResult result =
        spinwin_highscore_sound_control_step(&state);

    assert(result.activated);
    assert(!result.sample_cleanup_performed);
    assert(result.event_count == 3U);
    assert(result.events[0].type == SPINWIN_HIGHSCORE_SOUND_EVENT_STOP_CHANNEL);
    assert(result.events[0].source_address == 0x008EAD00u);
    assert(result.events[0].value == 77U);
    assert(result.events[1].type == SPINWIN_HIGHSCORE_SOUND_EVENT_PLAY_SAMPLE);
    assert(result.events[1].source_address == 0x008EA5CCu);
    assert(result.events[1].value == state.sample_handle_values[11]);
    assert(result.events[2].type == SPINWIN_HIGHSCORE_SOUND_EVENT_WRITE_TEXT_MARKER);
    assert(result.events[2].source_address == 0x008ED568u);
    assert(result.events[2].value == UINT32_MAX);
    assert(state.text_state_marker_8ed568 == UINT32_MAX);
}

static void test_cleanup_guard_frees_all_slots_then_closes_audio(void)
{
    SpinWinHighscoreSoundControlState state = make_state();
    SpinWinHighscoreSoundControlResult result;
    size_t i;
    size_t close_index = 2U + SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT;
    size_t marker_index = close_index + 1U;

    state.cleanup_gate_4259d8 = true;
    result = spinwin_highscore_sound_control_step(&state);

    assert(result.activated);
    assert(result.sample_cleanup_performed);
    assert(result.event_count == SPINWIN_HIGHSCORE_SOUND_MAX_EVENTS);
    assert(result.events[0].type == SPINWIN_HIGHSCORE_SOUND_EVENT_STOP_CHANNEL);
    assert(result.events[1].type == SPINWIN_HIGHSCORE_SOUND_EVENT_PLAY_SAMPLE);
    for (i = 0; i < SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT; ++i) {
        const SpinWinHighscoreSoundEvent *event = &result.events[i + 2U];
        assert(event->type == SPINWIN_HIGHSCORE_SOUND_EVENT_FREE_SAMPLE);
        assert(event->source_address ==
               spinwin_highscore_sound_sample_slot_addresses[i]);
        assert(event->value == state.sample_handle_values[i]);
    }
    assert(result.events[close_index].type ==
           SPINWIN_HIGHSCORE_SOUND_EVENT_CLOSE_AUDIO);
    assert(result.events[close_index].source_address ==
           SPINWIN_HIGHSCORE_SOUND_CLOSE_IMPORT_ADDRESS);
    assert(result.events[close_index].value == 0U);
    assert(result.events[marker_index].type ==
           SPINWIN_HIGHSCORE_SOUND_EVENT_WRITE_TEXT_MARKER);
    assert(state.text_state_marker_8ed568 == UINT32_MAX);
}

static void test_played_sample_is_also_freed_later(void)
{
    SpinWinHighscoreSoundControlState state = make_state();
    SpinWinHighscoreSoundControlResult result;
    size_t i;

    state.cleanup_gate_4259d8 = true;
    result = spinwin_highscore_sound_control_step(&state);
    assert(result.events[1].source_address == 0x008EA5CCu);

    for (i = 0; i < SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT; ++i) {
        if (spinwin_highscore_sound_sample_slot_addresses[i] == 0x008EA5CCu) {
            assert(i == 11U);
            assert(result.events[i + 2U].type ==
                   SPINWIN_HIGHSCORE_SOUND_EVENT_FREE_SAMPLE);
            assert(result.events[i + 2U].value == result.events[1].value);
            return;
        }
    }
    assert(!"played sample slot missing from cleanup list");
}

static void test_null_text_input_preserves_buffer_and_sets_marker_contract(void)
{
    SpinWinHighscoreSoundControlState state = make_state();
    SpinWinHighscoreSoundControlResult result =
        spinwin_highscore_sound_control_step(&state);
    size_t i;

    assert(result.events[result.event_count - 1U].source_address ==
           SPINWIN_HIGHSCORE_TEXT_STATE_MARKER_ADDRESS);
    assert(state.text_state_marker_8ed568 == SPINWIN_HIGHSCORE_TEXT_MARKER_INVALID);
    for (i = 0; i < result.event_count; ++i)
        assert(result.events[i].source_address !=
               SPINWIN_HIGHSCORE_TEXT_BUFFER_ADDRESS);
}

static void test_cleanup_list_has_exact_size_and_control_geometry(void)
{
    assert(SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT == 62U);
    assert(SPINWIN_HIGHSCORE_SOUND_CONTROL_X == 104);
    assert(SPINWIN_HIGHSCORE_SOUND_CONTROL_Y == 398);
    assert(SPINWIN_HIGHSCORE_SOUND_CONTROL_WIDTH == 78);
    assert(SPINWIN_HIGHSCORE_SOUND_CONTROL_HEIGHT == 27);
    assert(SPINWIN_HIGHSCORE_SOUND_CLEANUP_GATE_ADDRESS == 0x004259D8u);
}

static void test_null_state_is_safe(void)
{
    SpinWinHighscoreSoundControlResult result =
        spinwin_highscore_sound_control_step(NULL);
    assert(!result.activated);
    assert(result.event_count == 0U);
}

int main(void)
{
    test_hit_test_failure_does_nothing();
    test_button_gate_failure_does_nothing();
    test_cleanup_guard_false_stops_plays_and_sets_marker();
    test_cleanup_guard_frees_all_slots_then_closes_audio();
    test_played_sample_is_also_freed_later();
    test_null_text_input_preserves_buffer_and_sets_marker_contract();
    test_cleanup_list_has_exact_size_and_control_geometry();
    test_null_state_is_safe();
    puts("spinwin_highscore_sound_control: 8 tests passed");
    return 0;
}
