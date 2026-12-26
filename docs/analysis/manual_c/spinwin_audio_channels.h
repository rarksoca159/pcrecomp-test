#ifndef SPINWIN_AUDIO_CHANNELS_H
#define SPINWIN_AUDIO_CHANNELS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_AUDIO_PLAY_CHANNEL_AUTO (-1)
#define SPINWIN_AUDIO_PLAYEX_START_PAUSED (-1)
#define SPINWIN_AUDIO_PLAYEX_DEFAULT_DSP ((void *)0)
#define SPINWIN_AUDIO_NO_OVERRIDE (-1)
#define SPINWIN_AUDIO_MASTER_VOLUME_GLOBAL_41F070 0x0041F070u

/*
 * Function table for the FMOD 3.x imports used by the PE wrappers.
 * Every callback is required, matching the executable's linked import table.
 */
typedef struct SpinWinAudioApi {
    void *context;
    int32_t (*play_sound)(void *context, int32_t channel, const void *sample);
    int32_t (*play_sound_ex)(void *context,
                             int32_t channel,
                             const void *sample,
                             void *dsp,
                             int32_t start_paused);
    void (*set_frequency)(void *context, int32_t channel, int32_t frequency);
    void (*set_volume)(void *context, int32_t channel, int32_t volume);
    void (*set_pan)(void *context, int32_t channel, int32_t pan);
    void (*set_paused)(void *context, int32_t channel, int32_t paused);
    void (*stop_sound)(void *context, int32_t channel);
    void (*set_sfx_master_volume)(void *context, int32_t volume);
} SpinWinAudioApi;

typedef struct SpinWinAudioState {
    /* The guest global written by sub_00401000 before SetSFXMasterVolume. */
    int32_t last_sfx_master_volume_41f070;
} SpinWinAudioState;

/* sub_00401010: FSOUND_PlaySound(-1, sample). */
int32_t spinwin_audio_play_one_shot(const SpinWinAudioApi *api,
                                    const void *sample);

/*
 * sub_00401020: FSOUND_PlaySoundEx(-1, sample, NULL, -1), followed by
 * optional frequency, volume and pan setters (in that order), then
 * FSOUND_SetPaused(returned_channel, 0). A negative option means unchanged.
 */
int32_t spinwin_audio_play_configured(const SpinWinAudioApi *api,
                                      const void *sample,
                                      int32_t frequency,
                                      int32_t volume,
                                      int32_t pan);

/* sub_00401070: FSOUND_StopSound(channel). */
void spinwin_audio_stop_channel(const SpinWinAudioApi *api, int32_t channel);

/*
 * sub_00401000: save the integer to guest global 0x0041F070, then call
 * FSOUND_SetSFXMasterVolume(volume).
 */
void spinwin_audio_set_sfx_master_volume(const SpinWinAudioApi *api,
                                         SpinWinAudioState *state,
                                         int32_t volume);

#ifdef __cplusplus
}
#endif

#endif
