#ifndef SPINWIN_AUDIO_SCREEN_LIFECYCLE_H
#define SPINWIN_AUDIO_SCREEN_LIFECYCLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_SCREEN_LOADING 0
#define SPINWIN_SCREEN_TRIAL 1
#define SPINWIN_SCREEN_SPIN 2
#define SPINWIN_SCREEN_GAME 3
#define SPINWIN_SCREEN_TITLE 4
#define SPINWIN_SCREEN_PRICES 5

#define SPINWIN_AUDIO_CHANNEL_BACK_AMBIENCE_1 0x008EAC54u
#define SPINWIN_AUDIO_CHANNEL_BACK_AMBIENCE_2 0x008EACD4u
#define SPINWIN_AUDIO_CHANNEL_INTRO 0x008EAD00u
#define SPINWIN_AUDIO_CHANNEL_TRIAL_JINGLE 0x008EAF4Cu
#define SPINWIN_AUDIO_CHANNEL_TROPHY_LOOP 0x008EA748u

#define SPINWIN_AUDIO_SAMPLE_SUCCESS1 0x004259B4u
#define SPINWIN_AUDIO_SAMPLE_INTRO 0x008EA5C0u
#define SPINWIN_AUDIO_SAMPLE_TICK 0x008EA5B0u
#define SPINWIN_AUDIO_SAMPLE_TRIAL_FULL_BOARD 0x008EA5B4u
#define SPINWIN_AUDIO_SAMPLE_TROPHY_LOOP 0x008EA58Cu
#define SPINWIN_AUDIO_TRIAL_ORDER_URL 0x00423718u
#define SPINWIN_AUDIO_SCREEN_LABEL_TITLE 0x00423A0Cu

#define SPINWIN_AUDIO_SCREEN_MAX_EVENTS 4u

typedef enum SpinWinAudioScreenEventType {
    SPINWIN_AUDIO_SCREEN_STOP_CHANNEL = 0,
    SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT = 1,
    SPINWIN_AUDIO_SCREEN_PLAY_CONFIGURED = 2,
    SPINWIN_AUDIO_SCREEN_STORE_CHANNEL = 3,
    SPINWIN_AUDIO_SCREEN_CALL_CLEANUP = 4,
    SPINWIN_AUDIO_SCREEN_SET_LABEL = 5,
    SPINWIN_AUDIO_SCREEN_SET_TEXT = 6
} SpinWinAudioScreenEventType;

typedef struct SpinWinAudioScreenEvent {
    SpinWinAudioScreenEventType type;
    uint32_t address;
    int32_t frequency;
    int32_t volume;
    int32_t pan;
} SpinWinAudioScreenEvent;

typedef struct SpinWinAudioScreenPlan {
    size_t event_count;
    SpinWinAudioScreenEvent events[SPINWIN_AUDIO_SCREEN_MAX_EVENTS];
} SpinWinAudioScreenPlan;

/* Audio side-effects of sub_0040A600 for a resolved screen selector. */
SpinWinAudioScreenPlan spinwin_audio_screen_dispatch_plan(
    int32_t screen_selector,
    int32_t trial_state_8ea72c);

/* First Trial-screen action: stop the jingle and set the order-link text. */
SpinWinAudioScreenPlan spinwin_audio_trial_order_control_plan(bool activated);

/* Audio/screen side-effects of the second activated Trial-screen control. */
SpinWinAudioScreenPlan spinwin_audio_trial_control_plan(
    bool activated,
    int32_t trial_state_8ea72c);

#ifdef __cplusplus
}
#endif

#endif
