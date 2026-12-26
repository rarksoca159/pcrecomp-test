#include "spinwin_audio_lifecycle.h"

#include <assert.h>
#include <stdio.h>

static void assert_pause(SpinWinAudioLifecycleEvent event, int32_t wparam)
{
    SpinWinAudioPausePlan plan = spinwin_audio_lifecycle_plan(event, wparam);
    assert(plan.call_set_paused);
    assert(plan.channel == SPINWIN_AUDIO_SYSTEM_CHANNEL);
    assert(plan.paused_argument == SPINWIN_AUDIO_PAUSE_ARGUMENT);
}

static void assert_resume(SpinWinAudioLifecycleEvent event, int32_t wparam)
{
    SpinWinAudioPausePlan plan = spinwin_audio_lifecycle_plan(event, wparam);
    assert(plan.call_set_paused);
    assert(plan.channel == SPINWIN_AUDIO_SYSTEM_CHANNEL);
    assert(plan.paused_argument == SPINWIN_AUDIO_RESUME_ARGUMENT);
}

static void test_kill_focus_pauses_system_output(void)
{
    assert_pause(SPINWIN_AUDIO_EVENT_WM_KILLFOCUS, 0);
}

static void test_app_deactivation_pauses_system_output(void)
{
    assert_pause(SPINWIN_AUDIO_EVENT_WM_ACTIVATEAPP, 0);
}

static void test_app_activation_resumes_system_output(void)
{
    assert_resume(SPINWIN_AUDIO_EVENT_WM_ACTIVATEAPP, 1);
}

static void test_display_transition_brackets_mode_change(void)
{
    assert_pause(SPINWIN_AUDIO_EVENT_DISPLAY_MODE_BEGIN, 0);
    assert_resume(SPINWIN_AUDIO_EVENT_DISPLAY_MODE_END, 0);
}

static void test_unrelated_event_emits_no_fmod_call(void)
{
    SpinWinAudioPausePlan plan =
        spinwin_audio_lifecycle_plan(SPINWIN_AUDIO_EVENT_UNRELATED, 1);
    assert(!plan.call_set_paused);
    assert(plan.channel == 0);
    assert(plan.paused_argument == 0);
}

static void test_unknown_event_emits_no_fmod_call(void)
{
    SpinWinAudioPausePlan plan =
        spinwin_audio_lifecycle_plan((SpinWinAudioLifecycleEvent)99, 1);
    assert(!plan.call_set_paused);
}

int main(void)
{
    test_kill_focus_pauses_system_output();
    test_app_deactivation_pauses_system_output();
    test_app_activation_resumes_system_output();
    test_display_transition_brackets_mode_change();
    test_unrelated_event_emits_no_fmod_call();
    test_unknown_event_emits_no_fmod_call();
    puts("spinwin_audio_lifecycle: 6 tests passed");
    return 0;
}
