#ifndef SPINWIN_AUDIO_INIT_GUARD_H
#define SPINWIN_AUDIO_INIT_GUARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_AUDIO_CLEANUP_GUARD_ADDRESS 0x004259D8u
#define SPINWIN_AUDIO_VERSION_MINIMUM 3.71f
#define SPINWIN_AUDIO_MEMORY_BLOCK_ADDRESS 0x00425A1Cu
#define SPINWIN_AUDIO_MEMORY_BLOCK_SIZE 5000000u
#define SPINWIN_AUDIO_SAMPLE_LOAD_COUNT 62u

#define SPINWIN_AUDIO_GET_VERSION_IMPORT 0x0041D1E4u
#define SPINWIN_AUDIO_SET_MEMORY_SYSTEM_IMPORT 0x0041D1E8u
#define SPINWIN_AUDIO_INIT_IMPORT 0x0041D1ECu
#define SPINWIN_AUDIO_SAMPLE_LOAD_IMPORT 0x0041D1F0u

#define SPINWIN_AUDIO_VERSION_ERROR_STRING 0x0041F580u
#define SPINWIN_AUDIO_INIT_FAILURE_STRING 0x0041F568u
#define SPINWIN_AUDIO_INIT_SUCCESS_STRING 0x0041F554u

#define SPINWIN_AUDIO_INIT_MAX_EVENTS 6u

/* Ordered operations emitted by the initialization routine at 0x00401080. */
typedef enum SpinWinAudioInitEventType {
    SPINWIN_AUDIO_INIT_EVENT_GET_VERSION = 0,
    SPINWIN_AUDIO_INIT_EVENT_SET_MEMORY_SYSTEM = 1,
    SPINWIN_AUDIO_INIT_EVENT_CALL_INIT = 2,
    SPINWIN_AUDIO_INIT_EVENT_LOG_MESSAGE = 3,
    SPINWIN_AUDIO_INIT_EVENT_WRITE_GUARD = 4,
    SPINWIN_AUDIO_INIT_EVENT_LOAD_SAMPLES = 5
} SpinWinAudioInitEventType;

typedef struct SpinWinAudioInitEvent {
    SpinWinAudioInitEventType type;
    uint32_t source_address;
    /* Original call arguments in left-to-right order. */
    uint32_t arguments[5];
} SpinWinAudioInitEvent;

typedef struct SpinWinAudioInitState {
    uint32_t cleanup_guard_4259d8;
    float fmod_version;
    bool fsound_init_succeeded;
} SpinWinAudioInitState;

typedef struct SpinWinAudioInitResult {
    bool initialization_attempted;
    bool sample_loading_started;
    size_t event_count;
    uint32_t final_guard_value;
    SpinWinAudioInitEvent events[SPINWIN_AUDIO_INIT_MAX_EVENTS];
} SpinWinAudioInitResult;

/*
 * Plans the state transitions and external calls in sub_00401080.
 * A nonzero guard makes the routine return immediately. Otherwise FMOD
 * versions below 3.71 are rejected; accepted versions configure the memory
 * system and call FSOUND_Init(44100, 64, 0). Only a successful init writes
 * UINT32_MAX to the guard and starts the 62 sample-load calls. The supplied
 * version value represents the return from FSOUND_GetVersion.
 *
 * This is an analysis-only planner: it does not call FMOD or load samples.
 */
SpinWinAudioInitResult spinwin_audio_init_guard_step(
    SpinWinAudioInitState *state);

#ifdef __cplusplus
}
#endif

#endif
