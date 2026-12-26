#include "spinwin_highscore_sound_control.h"

#include <string.h>

const uint32_t spinwin_highscore_sound_sample_slot_addresses[
    SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT] = {
    0x008EA5ACu, 0x008EA598u, 0x00425A14u, 0x008EA5E4u,
    0x008EA5BCu, 0x008EA5C4u, 0x008EA5B0u, 0x008EA568u,
    0x008EA56Cu, 0x008EA578u, 0x008EA5D8u, 0x008EA5CCu,
    0x008EA5B4u, 0x008EA5B8u, 0x008EA564u, 0x008EA59Cu,
    0x008EA584u, 0x004259CCu, 0x004259C4u, 0x008EA5C0u,
    0x004259E8u, 0x004259F4u, 0x004259F0u, 0x00425A00u,
    0x004259FCu, 0x00425A08u, 0x00425A04u, 0x00425A0Cu,
    0x00425A10u, 0x008EA5D0u, 0x008EA5F0u, 0x008EA5E0u,
    0x004259F8u, 0x008EA594u, 0x008EA588u, 0x008EA580u,
    0x008EA5F8u, 0x008EA5F4u, 0x008EA574u, 0x008EA570u,
    0x008EA5A0u, 0x008EA5DCu, 0x008EA5D4u, 0x008EA5A4u,
    0x008EA5ECu, 0x004259B8u, 0x004259BCu, 0x004259D0u,
    0x004259D4u, 0x004259E0u, 0x004259B4u, 0x004259B0u,
    0x004259C0u, 0x008EA57Cu, 0x008EA58Cu, 0x008EA5A8u,
    0x008EA55Cu, 0x008EA5C8u, 0x004259E4u, 0x008EA5E8u,
    0x008EA590u, 0x008EA560u
};

static void append_event(
    SpinWinHighscoreSoundControlResult *result,
    SpinWinHighscoreSoundEventType type,
    uint32_t source_address,
    uint32_t value)
{
    SpinWinHighscoreSoundEvent *event;

    if (result->event_count >= SPINWIN_HIGHSCORE_SOUND_MAX_EVENTS)
        return;

    event = &result->events[result->event_count++];
    event->type = type;
    event->source_address = source_address;
    event->value = value;
}

SpinWinHighscoreSoundControlResult spinwin_highscore_sound_control_step(
    SpinWinHighscoreSoundControlState *state)
{
    SpinWinHighscoreSoundControlResult result;
    size_t i;

    memset(&result, 0, sizeof(result));
    if (state == NULL || !state->hit_test_passed || !state->button_gate_passed)
        return result;

    result.activated = true;
    append_event(&result,
                 SPINWIN_HIGHSCORE_SOUND_EVENT_STOP_CHANNEL,
                 SPINWIN_HIGHSCORE_SOUND_CHANNEL_SLOT_ADDRESS,
                 state->audio_channel_8ead00);

    /* 0x008EA5CC is slot 11 in the cleanup list. */
    append_event(&result,
                 SPINWIN_HIGHSCORE_SOUND_EVENT_PLAY_SAMPLE,
                 SPINWIN_HIGHSCORE_SOUND_PLAY_SLOT_ADDRESS,
                 state->sample_handle_values[11]);

    if (state->cleanup_gate_4259d8) {
        result.sample_cleanup_performed = true;
        for (i = 0; i < SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT; ++i) {
            append_event(&result,
                         SPINWIN_HIGHSCORE_SOUND_EVENT_FREE_SAMPLE,
                         spinwin_highscore_sound_sample_slot_addresses[i],
                         state->sample_handle_values[i]);
        }
        append_event(&result,
                     SPINWIN_HIGHSCORE_SOUND_EVENT_CLOSE_AUDIO,
                     SPINWIN_HIGHSCORE_SOUND_CLOSE_IMPORT_ADDRESS,
                     0U);
    }

    /* sub_0040F350(NULL): skip the copy, but always write this marker. */
    state->text_state_marker_8ed568 = SPINWIN_HIGHSCORE_TEXT_MARKER_INVALID;
    append_event(&result,
                 SPINWIN_HIGHSCORE_SOUND_EVENT_WRITE_TEXT_MARKER,
                 SPINWIN_HIGHSCORE_TEXT_STATE_MARKER_ADDRESS,
                 SPINWIN_HIGHSCORE_TEXT_MARKER_INVALID);

    return result;
}
