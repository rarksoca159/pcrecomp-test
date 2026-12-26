#include "spinwin_audio_init_guard.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_nonzero_guard_skips_initialization(void)
{
    SpinWinAudioInitState state = {7U, 3.8f, true};
    SpinWinAudioInitResult result = spinwin_audio_init_guard_step(&state);

    assert(!result.initialization_attempted);
    assert(!result.sample_loading_started);
    assert(result.event_count == 0U);
    assert(result.final_guard_value == 7U);
    assert(state.cleanup_guard_4259d8 == 7U);
}

static void test_version_below_371_rejects_and_writes_zero(void)
{
    SpinWinAudioInitState state = {0U, 3.70f, true};
    SpinWinAudioInitResult result = spinwin_audio_init_guard_step(&state);

    assert(result.initialization_attempted);
    assert(!result.sample_loading_started);
    assert(result.event_count == 3U);
    assert(result.events[0].type == SPINWIN_AUDIO_INIT_EVENT_GET_VERSION);
    assert(result.events[0].source_address == SPINWIN_AUDIO_GET_VERSION_IMPORT);
    assert(result.events[1].type == SPINWIN_AUDIO_INIT_EVENT_LOG_MESSAGE);
    assert(result.events[1].source_address ==
           SPINWIN_AUDIO_VERSION_ERROR_STRING);
    assert(result.events[2].type == SPINWIN_AUDIO_INIT_EVENT_WRITE_GUARD);
    assert(result.events[2].arguments[0] == 0U);
    assert(state.cleanup_guard_4259d8 == 0U);
}

static void test_unordered_version_rejects_like_x87_path(void)
{
    SpinWinAudioInitState state = {0U, NAN, true};
    SpinWinAudioInitResult result = spinwin_audio_init_guard_step(&state);

    assert(result.initialization_attempted);
    assert(!result.sample_loading_started);
    assert(result.event_count == 3U);
    assert(result.events[0].type == SPINWIN_AUDIO_INIT_EVENT_GET_VERSION);
    assert(result.events[1].source_address ==
           SPINWIN_AUDIO_VERSION_ERROR_STRING);
    assert(state.cleanup_guard_4259d8 == 0U);
}

static void test_init_failure_resets_guard_after_memory_setup(void)
{
    SpinWinAudioInitState state = {0U, 3.71f, false};
    SpinWinAudioInitResult result = spinwin_audio_init_guard_step(&state);

    assert(result.initialization_attempted);
    assert(!result.sample_loading_started);
    assert(result.event_count == 5U);
    assert(result.events[0].type == SPINWIN_AUDIO_INIT_EVENT_GET_VERSION);
    assert(result.events[0].source_address == SPINWIN_AUDIO_GET_VERSION_IMPORT);
    assert(result.events[1].type ==
           SPINWIN_AUDIO_INIT_EVENT_SET_MEMORY_SYSTEM);
    assert(result.events[1].source_address ==
           SPINWIN_AUDIO_SET_MEMORY_SYSTEM_IMPORT);
    assert(result.events[1].arguments[0] == SPINWIN_AUDIO_MEMORY_BLOCK_ADDRESS);
    assert(result.events[1].arguments[1] == 5000000U);
    assert(result.events[1].arguments[2] == 0U);
    assert(result.events[1].arguments[3] == 0U);
    assert(result.events[1].arguments[4] == 0U);
    assert(result.events[2].type == SPINWIN_AUDIO_INIT_EVENT_CALL_INIT);
    assert(result.events[2].source_address == SPINWIN_AUDIO_INIT_IMPORT);
    assert(result.events[2].arguments[0] == 44100U);
    assert(result.events[2].arguments[1] == 64U);
    assert(result.events[2].arguments[2] == 0U);
    assert(result.events[3].type == SPINWIN_AUDIO_INIT_EVENT_LOG_MESSAGE);
    assert(result.events[3].source_address ==
           SPINWIN_AUDIO_INIT_FAILURE_STRING);
    assert(result.events[4].type == SPINWIN_AUDIO_INIT_EVENT_WRITE_GUARD);
    assert(result.events[4].arguments[0] == 0U);
    assert(state.cleanup_guard_4259d8 == 0U);
}

static void test_init_success_sets_guard_before_62_sample_loads(void)
{
    SpinWinAudioInitState state = {0U, 3.71f, true};
    SpinWinAudioInitResult result = spinwin_audio_init_guard_step(&state);

    assert(result.initialization_attempted);
    assert(result.sample_loading_started);
    assert(result.event_count == 6U);
    assert(result.events[0].type == SPINWIN_AUDIO_INIT_EVENT_GET_VERSION);
    assert(result.events[0].source_address == SPINWIN_AUDIO_GET_VERSION_IMPORT);
    assert(result.events[3].source_address ==
           SPINWIN_AUDIO_INIT_SUCCESS_STRING);
    assert(result.events[4].type == SPINWIN_AUDIO_INIT_EVENT_WRITE_GUARD);
    assert(result.events[4].source_address ==
           SPINWIN_AUDIO_CLEANUP_GUARD_ADDRESS);
    assert(result.events[4].arguments[0] == UINT32_MAX);
    assert(result.events[5].type == SPINWIN_AUDIO_INIT_EVENT_LOAD_SAMPLES);
    assert(result.events[5].source_address ==
           SPINWIN_AUDIO_SAMPLE_LOAD_IMPORT);
    assert(result.events[5].arguments[0] == 62U);
    assert(state.cleanup_guard_4259d8 == UINT32_MAX);
}

static void test_cleanup_guard_prevents_later_reinitialization(void)
{
    SpinWinAudioInitState state = {0U, 3.8f, true};
    SpinWinAudioInitResult first = spinwin_audio_init_guard_step(&state);
    SpinWinAudioInitResult second;

    assert(first.final_guard_value == UINT32_MAX);

    /* sub_00401770 does not clear the guard after freeing/closing audio. */
    second = spinwin_audio_init_guard_step(&state);
    assert(!second.initialization_attempted);
    assert(second.event_count == 0U);
    assert(second.final_guard_value == UINT32_MAX);
}

static void test_null_state_is_safe(void)
{
    SpinWinAudioInitResult result = spinwin_audio_init_guard_step(NULL);

    assert(!result.initialization_attempted);
    assert(!result.sample_loading_started);
    assert(result.event_count == 0U);
    assert(result.final_guard_value == 0U);
}

int main(void)
{
    test_nonzero_guard_skips_initialization();
    test_version_below_371_rejects_and_writes_zero();
    test_unordered_version_rejects_like_x87_path();
    test_init_failure_resets_guard_after_memory_setup();
    test_init_success_sets_guard_before_62_sample_loads();
    test_cleanup_guard_prevents_later_reinitialization();
    test_null_state_is_safe();
    puts("spinwin_audio_init_guard: 7 tests passed");
    return 0;
}
