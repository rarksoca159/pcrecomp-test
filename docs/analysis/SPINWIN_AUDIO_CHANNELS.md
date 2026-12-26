# Spin & Win — FMOD channels, stopping and volume control

This is a static reconstruction of the FMOD channel-management layer in the supplied PE32 executable. It complements the [sample catalog](SPINWIN_AUDIO_SAMPLE_CATALOG.md) and [playback trigger map](SPINWIN_AUDIO_TRIGGER_MAP.md). The C extraction is analysis-only: it does not call FMOD and is not linked into the Android runtime.

## Four shared wrappers

The PE's wrappers at 0x00401000–0x00401070 keep most FMOD call conventions out of the game logic.

| Guest wrapper | Readable behavior |
|---|---|
| sub_00401000 | Writes the requested integer to global 0x0041F070, then calls FSOUND_SetSFXMasterVolume(volume). |
| sub_00401010 | Calls FSOUND_PlaySound(-1, sample); returns the channel chosen by FMOD. |
| sub_00401020 | Calls FSOUND_PlaySoundEx(-1, sample, NULL, -1), applies optional frequency, volume, and pan overrides in that order, then calls FSOUND_SetPaused(channel, 0). Returns the channel. |
| sub_00401070 | Calls FSOUND_StopSound(channel) with the supplied channel unchanged. |

For the configured-play wrapper, a negative frequency, volume, or pan argument means “do not change that property”. The channel is initially requested paused; it is unpaused after any selected overrides. This ordering is visible in the wrapper itself, not inferred from the call sites.

The only verified configured-play call in the event map is the Trial-screen branch at 0x00407FF8: it requests FullBoardJingle.ogg with frequency -1, volume 200, and pan -1. Therefore only per-channel volume is overridden there. The alternate branch plays Success1.ogg through the ordinary one-shot wrapper.

## System mixer output pause

Focus and display-mode paths call FSOUND_SetPaused(-1000, -1) to pause and FSOUND_SetPaused(-1000, 0) to resume. In FMOD 3.x, -1000 is FSOUND_SYSTEMCHANNEL, the special channel for global software-mixing output; FSOUND_ALL is -3. These calls affect the mixer output, not each retained sample channel individually. See [SPINWIN_AUDIO_LIFECYCLE.md](SPINWIN_AUDIO_LIFECYCLE.md) for the exact WndProc and display-transition addresses.

## Two independent volume controls

The game maintains separate settings:

- SFX master: normalized float at 0x0041F5B4.
- Background ambience: normalized float at 0x0041F5B8.

Both are multiplied by the float constant 255.0 at 0x0041D208, then passed through sub_004142EC. That conversion temporarily sets the x87 rounding-control bits to round toward zero before its integer store, so the value supplied to FMOD is the positive product truncated toward zero.

The SFX setting is passed to sub_00401000 at 0x00401C89 when the saved setting is applied and at 0x00403A81 when the settings control changes. The wrapper stores the converted integer in 0x0041F070 before calling FSOUND_SetSFXMasterVolume. At the end of successful sample initialization, sub_00401080 reads 0x0041F070 at 0x00401759 and applies it again through the FMOD import.

The background setting is not sent to the master-volume API. When the two ambience channels are created in sub_004031C0(0), the game calls FSOUND_SetVolume on each returned channel at 0x004032A7 and 0x004032C4. A live change repeats the two per-channel calls at 0x00403B9C and 0x00403BB9. There is no fade in these paths: the current integer volume is applied directly to both channels.

## Retained channel IDs

Only sounds that need later stopping or replacement have their returned channel IDs saved. Most short effects use FSOUND_PlaySound(-1, sample) and discard the returned ID.

| Channel global | Started from | Sample | Relevant stop/replacement sites |
|---|---|---|---|
| 0x008EAC54 | 0x0040326A | BackAmb1.ogg | 0x004099A6; game-over transitions at 0x00402A16, 0x00402A77 |
| 0x008EACD4 | 0x00403275 | BackAmb2.ogg | 0x004099B2; game-over transitions at 0x00402A21, 0x00402A83 |
| 0x008EAD00 | 0x004099BE | Intro.ogg | High-score/navigation exits at 0x00409AD4, 0x00409B07, 0x00409F0B, 0x00409F32, 0x00409F92; stopped before TrophyLoop at 0x00408344 |
| 0x008EAF5C | 0x00402A05, 0x00402A67 | GameOver.ogg | Stopped before the qualifying X2Bonus.ogg playback at 0x00402B32, 0x00402BB1 |
| 0x008EAD24 | 0x004044D5 | CountLoop.ogg | CountDone completion at 0x004045A5; shared transition cleanup below |
| 0x008EACFC | 0x00405DC0 | HorseLoop1.ogg | Horse finish paths at 0x00405A8D, 0x00405B28, 0x00405BC7, 0x00405C41 |
| 0x008EAD04 | 0x00405DCE | HorseLoop2.ogg | Horse finish paths at 0x00405A99, 0x00405C4D |
| 0x008EAC40 | 0x00406582 | Slot2.ogg | Cherry Triple stage transition at 0x004066BC |
| 0x008EAF4C | 0x00407FF8 or 0x0040800D | FullBoardJingle.ogg or Success1.ogg | Trial-screen exits/branch changes at 0x004080A1, 0x0040813B, 0x0040816F |
| 0x008EA748 | 0x00408350 | TrophyLoop.ogg | Trophy-to-Title path at 0x0040970A |

The horse-race finish code stops both retained horse channels when a race completes. The exact branch varies with which horse reaches the finish first; the listed addresses are the actual stop calls for the corresponding channels.

### Shared four-channel cleanup

Three separate control paths stop the same group of retained channels:

| Path | Channel stop calls, in order |
|---|---|
| 0x00404162 branch | CountLoop 0x00404169; HorseLoop1 0x00404174; HorseLoop2 0x00404180; Slot2 0x0040418C |
| 0x0040421D branch | CountLoop 0x00404224; HorseLoop1 0x0040422F; HorseLoop2 0x0040423B; Slot2 0x00404247 |
| 0x00404A3C branch | CountLoop 0x00404A3C; HorseLoop1 0x00404A47; HorseLoop2 0x00404A53; Slot2 0x00404A5F |

These are grouped as shared cleanup because their channel sequence is identical. Their exact higher-level UI/state meaning is intentionally left to the surrounding callback reconstructions rather than guessed from audio calls alone.

## Looping sample modes

The catalog's seven samples loaded with mode 0x132 have FSOUND_LOOP_NORMAL set:

- BackAmb1.ogg, BackAmb2.ogg
- CountLoop.ogg
- HorseLoop1.ogg, HorseLoop2.ogg
- Slot2.ogg
- TrophyLoop.ogg

A retained channel ID and a looping sample are related but not interchangeable facts. The catalog proves which samples are loop-enabled; the channel table proves which returned IDs are retained and later stopped. All other loaded sounds can still have their own playback channel, but the code does not keep a dedicated channel global for them in these call paths.

## Readable C extraction and tests

spinwin_audio_channels.c/.h reconstructs the four wrappers as a small function-table adapter. It preserves the call order and returned channel values; tests use fake FMOD callbacks and do not load the DLL.

Build and run from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_audio_channels.c test_spinwin_audio_channels.c \
  -o test_spinwin_audio_channels
./test_spinwin_audio_channels
~~~

Six tests cover automatic-channel playback, paused configured playback, setter order, independent option omission, unchanged stop-channel forwarding, and the global-write-before-master-volume order.
