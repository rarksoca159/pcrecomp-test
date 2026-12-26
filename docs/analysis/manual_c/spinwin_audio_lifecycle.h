#ifndef SPINWIN_AUDIO_LIFECYCLE_H
#define SPINWIN_AUDIO_LIFECYCLE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* FMOD 3.x special software-mixer output channel, not FSOUND_ALL. */
#define SPINWIN_AUDIO_SYSTEM_CHANNEL (-1000)
#define SPINWIN_AUDIO_PAUSE_ARGUMENT (-1)
#define SPINWIN_AUDIO_RESUME_ARGUMENT 0

typedef enum SpinWinAudioLifecycleEvent {
    SPINWIN_AUDIO_EVENT_WM_KILLFOCUS = 0,
    SPINWIN_AUDIO_EVENT_WM_ACTIVATEAPP = 1,
    SPINWIN_AUDIO_EVENT_DISPLAY_MODE_BEGIN = 2,
    SPINWIN_AUDIO_EVENT_DISPLAY_MODE_END = 3,
    SPINWIN_AUDIO_EVENT_UNRELATED = 4
} SpinWinAudioLifecycleEvent;

typedef struct SpinWinAudioPausePlan {
    bool call_set_paused;
    int32_t channel;
    int32_t paused_argument;
} SpinWinAudioPausePlan;

/* Returns the FSOUND_SetPaused request emitted by the original event path. */
SpinWinAudioPausePlan spinwin_audio_lifecycle_plan(
    SpinWinAudioLifecycleEvent event,
    int32_t activation_wparam);

#ifdef __cplusplus
}
#endif

#endif
