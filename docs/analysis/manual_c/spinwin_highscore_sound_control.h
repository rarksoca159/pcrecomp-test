#ifndef SPINWIN_HIGHSCORE_SOUND_CONTROL_H
#define SPINWIN_HIGHSCORE_SOUND_CONTROL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_HIGHSCORE_SOUND_CONTROL_X 104
#define SPINWIN_HIGHSCORE_SOUND_CONTROL_Y 398
#define SPINWIN_HIGHSCORE_SOUND_CONTROL_WIDTH 78
#define SPINWIN_HIGHSCORE_SOUND_CONTROL_HEIGHT 27

#define SPINWIN_HIGHSCORE_SOUND_CLEANUP_GATE_ADDRESS 0x004259D8u
#define SPINWIN_HIGHSCORE_SOUND_CHANNEL_SLOT_ADDRESS 0x008EAD00u
#define SPINWIN_HIGHSCORE_SOUND_PLAY_SLOT_ADDRESS 0x008EA5CCu
#define SPINWIN_HIGHSCORE_TEXT_STATE_MARKER_ADDRESS 0x008ED568u
#define SPINWIN_HIGHSCORE_TEXT_BUFFER_ADDRESS 0x008ECF4Cu
#define SPINWIN_HIGHSCORE_SAMPLE_FREE_IMPORT_ADDRESS 0x0041D1DCu
#define SPINWIN_HIGHSCORE_SOUND_CLOSE_IMPORT_ADDRESS 0x0041D1E0u

#define SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT 62u
#define SPINWIN_HIGHSCORE_SOUND_MAX_EVENTS \
    (SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT + 4u)
#define SPINWIN_HIGHSCORE_TEXT_MARKER_INVALID UINT32_MAX

/* Addresses of the sample-handle globals freed by sub_00401770, in call order. */
extern const uint32_t spinwin_highscore_sound_sample_slot_addresses[
    SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT];

typedef enum SpinWinHighscoreSoundEventType {
    SPINWIN_HIGHSCORE_SOUND_EVENT_STOP_CHANNEL = 0,
    SPINWIN_HIGHSCORE_SOUND_EVENT_PLAY_SAMPLE = 1,
    SPINWIN_HIGHSCORE_SOUND_EVENT_FREE_SAMPLE = 2,
    SPINWIN_HIGHSCORE_SOUND_EVENT_CLOSE_AUDIO = 3,
    SPINWIN_HIGHSCORE_SOUND_EVENT_WRITE_TEXT_MARKER = 4
} SpinWinHighscoreSoundEventType;

typedef struct SpinWinHighscoreSoundControlState {
    bool hit_test_passed;
    bool button_gate_passed;
    bool cleanup_gate_4259d8;
    uint32_t audio_channel_8ead00;
    uint32_t sample_handle_values[SPINWIN_HIGHSCORE_SOUND_SAMPLE_SLOT_COUNT];
    uint32_t text_state_marker_8ed568;
} SpinWinHighscoreSoundControlState;

typedef struct SpinWinHighscoreSoundEvent {
    SpinWinHighscoreSoundEventType type;
    /* Global slot or import address associated with this operation. */
    uint32_t source_address;
    /* Channel/sample value, close's zero argument, or marker write value. */
    uint32_t value;
} SpinWinHighscoreSoundEvent;

typedef struct SpinWinHighscoreSoundControlResult {
    bool activated;
    bool sample_cleanup_performed;
    size_t event_count;
    SpinWinHighscoreSoundEvent events[SPINWIN_HIGHSCORE_SOUND_MAX_EVENTS];
} SpinWinHighscoreSoundControlResult;

/*
 * Plans the activated auxiliary control inside sub_00409A00. The hit-test and
 * button gate are supplied as booleans because the guest helpers are not run.
 * When activated, event order is stop channel, play 0x8EA5CC, optional sample
 * frees + audio close (guarded by 0x4259D8), then write -1 to 0x8ED568.
 * A NULL argument to sub_0040F350 does not modify bytes at 0x8ECF4C.
 */
SpinWinHighscoreSoundControlResult spinwin_highscore_sound_control_step(
    SpinWinHighscoreSoundControlState *state);

#ifdef __cplusplus
}
#endif

#endif
