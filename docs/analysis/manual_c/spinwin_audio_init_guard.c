#include "spinwin_audio_init_guard.h"

#include <string.h>

static void append_event(
    SpinWinAudioInitResult *result,
    SpinWinAudioInitEventType type,
    uint32_t source_address,
    const uint32_t arguments[5])
{
    SpinWinAudioInitEvent *event;

    if (result->event_count >= SPINWIN_AUDIO_INIT_MAX_EVENTS)
        return;

    event = &result->events[result->event_count++];
    event->type = type;
    event->source_address = source_address;
    memcpy(event->arguments, arguments, sizeof(event->arguments));
}

SpinWinAudioInitResult spinwin_audio_init_guard_step(
    SpinWinAudioInitState *state)
{
    SpinWinAudioInitResult result;

    memset(&result, 0, sizeof(result));
    if (state == NULL) {
        result.final_guard_value = 0U;
        return result;
    }

    result.final_guard_value = state->cleanup_guard_4259d8;

    /* sub_00401080 returns immediately when the cleanup guard is nonzero. */
    if (state->cleanup_guard_4259d8 != 0U)
        return result;

    result.initialization_attempted = true;
    append_event(&result,
                 SPINWIN_AUDIO_INIT_EVENT_GET_VERSION,
                 SPINWIN_AUDIO_GET_VERSION_IMPORT,
                 (const uint32_t[5]){0U, 0U, 0U, 0U, 0U});

    /* The x87 comparison accepts ordered values >= the 3.71f constant. */
    if (!(state->fmod_version >= SPINWIN_AUDIO_VERSION_MINIMUM)) {
        append_event(&result,
                     SPINWIN_AUDIO_INIT_EVENT_LOG_MESSAGE,
                     SPINWIN_AUDIO_VERSION_ERROR_STRING,
                     (const uint32_t[5]){0U, 0U, 0U, 0U, 0U});
        append_event(&result,
                     SPINWIN_AUDIO_INIT_EVENT_WRITE_GUARD,
                     SPINWIN_AUDIO_CLEANUP_GUARD_ADDRESS,
                     (const uint32_t[5]){0U, 0U, 0U, 0U, 0U});
        state->cleanup_guard_4259d8 = 0U;
        result.final_guard_value = 0U;
        return result;
    }

    append_event(&result,
                 SPINWIN_AUDIO_INIT_EVENT_SET_MEMORY_SYSTEM,
                 SPINWIN_AUDIO_SET_MEMORY_SYSTEM_IMPORT,
                 (const uint32_t[5]){
                     SPINWIN_AUDIO_MEMORY_BLOCK_ADDRESS,
                     SPINWIN_AUDIO_MEMORY_BLOCK_SIZE,
                     0U, 0U, 0U});
    append_event(&result,
                 SPINWIN_AUDIO_INIT_EVENT_CALL_INIT,
                 SPINWIN_AUDIO_INIT_IMPORT,
                 (const uint32_t[5]){44100U, 64U, 0U, 0U, 0U});

    if (!state->fsound_init_succeeded) {
        append_event(&result,
                     SPINWIN_AUDIO_INIT_EVENT_LOG_MESSAGE,
                     SPINWIN_AUDIO_INIT_FAILURE_STRING,
                     (const uint32_t[5]){0U, 0U, 0U, 0U, 0U});
        append_event(&result,
                     SPINWIN_AUDIO_INIT_EVENT_WRITE_GUARD,
                     SPINWIN_AUDIO_CLEANUP_GUARD_ADDRESS,
                     (const uint32_t[5]){0U, 0U, 0U, 0U, 0U});
        state->cleanup_guard_4259d8 = 0U;
        result.final_guard_value = 0U;
        return result;
    }

    append_event(&result,
                 SPINWIN_AUDIO_INIT_EVENT_LOG_MESSAGE,
                 SPINWIN_AUDIO_INIT_SUCCESS_STRING,
                 (const uint32_t[5]){0U, 0U, 0U, 0U, 0U});
    append_event(&result,
                 SPINWIN_AUDIO_INIT_EVENT_WRITE_GUARD,
                 SPINWIN_AUDIO_CLEANUP_GUARD_ADDRESS,
                 (const uint32_t[5]){UINT32_MAX, 0U, 0U, 0U, 0U});
    state->cleanup_guard_4259d8 = UINT32_MAX;
    result.final_guard_value = UINT32_MAX;

    append_event(&result,
                 SPINWIN_AUDIO_INIT_EVENT_LOAD_SAMPLES,
                 SPINWIN_AUDIO_SAMPLE_LOAD_IMPORT,
                 (const uint32_t[5]){
                     SPINWIN_AUDIO_SAMPLE_LOAD_COUNT, 0U, 0U, 0U, 0U});
    result.sample_loading_started = true;
    return result;
}
