#include "spinwin_audio_lifecycle.h"

SpinWinAudioPausePlan spinwin_audio_lifecycle_plan(
    SpinWinAudioLifecycleEvent event,
    int32_t activation_wparam)
{
    SpinWinAudioPausePlan plan = {false, 0, 0};

    switch (event) {
    case SPINWIN_AUDIO_EVENT_WM_KILLFOCUS:
    case SPINWIN_AUDIO_EVENT_DISPLAY_MODE_BEGIN:
        plan.call_set_paused = true;
        plan.channel = SPINWIN_AUDIO_SYSTEM_CHANNEL;
        plan.paused_argument = SPINWIN_AUDIO_PAUSE_ARGUMENT;
        break;

    case SPINWIN_AUDIO_EVENT_WM_ACTIVATEAPP:
        plan.call_set_paused = true;
        plan.channel = SPINWIN_AUDIO_SYSTEM_CHANNEL;
        plan.paused_argument = activation_wparam != 0
                                  ? SPINWIN_AUDIO_RESUME_ARGUMENT
                                  : SPINWIN_AUDIO_PAUSE_ARGUMENT;
        break;

    case SPINWIN_AUDIO_EVENT_DISPLAY_MODE_END:
        plan.call_set_paused = true;
        plan.channel = SPINWIN_AUDIO_SYSTEM_CHANNEL;
        plan.paused_argument = SPINWIN_AUDIO_RESUME_ARGUMENT;
        break;

    case SPINWIN_AUDIO_EVENT_UNRELATED:
    default:
        break;
    }

    return plan;
}
