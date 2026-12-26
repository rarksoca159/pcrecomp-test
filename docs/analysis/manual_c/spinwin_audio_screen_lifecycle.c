#include "spinwin_audio_screen_lifecycle.h"

static void append(SpinWinAudioScreenPlan *plan,
                   SpinWinAudioScreenEventType type,
                   uint32_t address,
                   int32_t frequency,
                   int32_t volume,
                   int32_t pan)
{
    if (plan->event_count >= SPINWIN_AUDIO_SCREEN_MAX_EVENTS)
        return;

    plan->events[plan->event_count++] = (SpinWinAudioScreenEvent){
        type, address, frequency, volume, pan
    };
}

SpinWinAudioScreenPlan spinwin_audio_screen_dispatch_plan(
    int32_t screen_selector,
    int32_t trial_state_8ea72c)
{
    SpinWinAudioScreenPlan plan = {0};

    switch (screen_selector) {
    case SPINWIN_SCREEN_TRIAL:
        if (trial_state_8ea72c == 0) {
            append(&plan, SPINWIN_AUDIO_SCREEN_PLAY_CONFIGURED,
                   SPINWIN_AUDIO_SAMPLE_TRIAL_FULL_BOARD, -1, 200, -1);
        } else {
            append(&plan, SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT,
                   SPINWIN_AUDIO_SAMPLE_SUCCESS1, -1, -1, -1);
        }
        append(&plan, SPINWIN_AUDIO_SCREEN_STORE_CHANNEL,
               SPINWIN_AUDIO_CHANNEL_TRIAL_JINGLE, -1, -1, -1);
        break;

    case SPINWIN_SCREEN_PRICES:
        append(&plan, SPINWIN_AUDIO_SCREEN_STOP_CHANNEL,
               SPINWIN_AUDIO_CHANNEL_INTRO, -1, -1, -1);
        append(&plan, SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT,
               SPINWIN_AUDIO_SAMPLE_TROPHY_LOOP, -1, -1, -1);
        append(&plan, SPINWIN_AUDIO_SCREEN_STORE_CHANNEL,
               SPINWIN_AUDIO_CHANNEL_TROPHY_LOOP, -1, -1, -1);
        break;

    case SPINWIN_SCREEN_TITLE:
        append(&plan, SPINWIN_AUDIO_SCREEN_STOP_CHANNEL,
               SPINWIN_AUDIO_CHANNEL_BACK_AMBIENCE_1, -1, -1, -1);
        append(&plan, SPINWIN_AUDIO_SCREEN_STOP_CHANNEL,
               SPINWIN_AUDIO_CHANNEL_BACK_AMBIENCE_2, -1, -1, -1);
        append(&plan, SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT,
               SPINWIN_AUDIO_SAMPLE_INTRO, -1, -1, -1);
        append(&plan, SPINWIN_AUDIO_SCREEN_STORE_CHANNEL,
               SPINWIN_AUDIO_CHANNEL_INTRO, -1, -1, -1);
        break;

    case SPINWIN_SCREEN_LOADING:
    case SPINWIN_SCREEN_SPIN:
    case SPINWIN_SCREEN_GAME:
    default:
        break;
    }

    return plan;
}

SpinWinAudioScreenPlan spinwin_audio_trial_order_control_plan(bool activated)
{
    SpinWinAudioScreenPlan plan = {0};

    if (!activated)
        return plan;

    append(&plan, SPINWIN_AUDIO_SCREEN_STOP_CHANNEL,
           SPINWIN_AUDIO_CHANNEL_TRIAL_JINGLE, -1, -1, -1);
    append(&plan, SPINWIN_AUDIO_SCREEN_SET_TEXT,
           SPINWIN_AUDIO_TRIAL_ORDER_URL, -1, -1, -1);
    return plan;
}

SpinWinAudioScreenPlan spinwin_audio_trial_control_plan(
    bool activated,
    int32_t trial_state_8ea72c)
{
    SpinWinAudioScreenPlan plan = {0};

    if (!activated)
        return plan;

    if (trial_state_8ea72c != 0 &&
        trial_state_8ea72c != 1 &&
        trial_state_8ea72c != 2)
        return plan;

    append(&plan, SPINWIN_AUDIO_SCREEN_PLAY_ONE_SHOT,
           SPINWIN_AUDIO_SAMPLE_TICK, -1, -1, -1);
    append(&plan, SPINWIN_AUDIO_SCREEN_STOP_CHANNEL,
           SPINWIN_AUDIO_CHANNEL_TRIAL_JINGLE, -1, -1, -1);

    if (trial_state_8ea72c == 0) {
        append(&plan, SPINWIN_AUDIO_SCREEN_SET_LABEL,
               SPINWIN_AUDIO_SCREEN_LABEL_TITLE, -1, -1, -1);
    } else {
        append(&plan, SPINWIN_AUDIO_SCREEN_CALL_CLEANUP,
               0x00401770u, -1, -1, -1);
    }

    return plan;
}
