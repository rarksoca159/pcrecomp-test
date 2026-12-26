#include "spinwin_audio_channels.h"

int32_t spinwin_audio_play_one_shot(const SpinWinAudioApi *api,
                                    const void *sample)
{
    return api->play_sound(api->context,
                           SPINWIN_AUDIO_PLAY_CHANNEL_AUTO,
                           sample);
}

int32_t spinwin_audio_play_configured(const SpinWinAudioApi *api,
                                      const void *sample,
                                      int32_t frequency,
                                      int32_t volume,
                                      int32_t pan)
{
    int32_t channel = api->play_sound_ex(api->context,
                                         SPINWIN_AUDIO_PLAY_CHANNEL_AUTO,
                                         sample,
                                         SPINWIN_AUDIO_PLAYEX_DEFAULT_DSP,
                                         SPINWIN_AUDIO_PLAYEX_START_PAUSED);

    if (frequency >= 0)
        api->set_frequency(api->context, channel, frequency);
    if (volume >= 0)
        api->set_volume(api->context, channel, volume);
    if (pan >= 0)
        api->set_pan(api->context, channel, pan);

    api->set_paused(api->context, channel, 0);
    return channel;
}

void spinwin_audio_stop_channel(const SpinWinAudioApi *api, int32_t channel)
{
    api->stop_sound(api->context, channel);
}

void spinwin_audio_set_sfx_master_volume(const SpinWinAudioApi *api,
                                         SpinWinAudioState *state,
                                         int32_t volume)
{
    state->last_sfx_master_volume_41f070 = volume;
    api->set_sfx_master_volume(api->context, volume);
}
