# Spin & Win — audio lifecycle across focus, display and screens

This note tracks how the original PE pauses the audio output and how retained music/loop channels change during screen transitions. It complements [FMOD channel ownership](SPINWIN_AUDIO_CHANNELS.md), [playback triggers](SPINWIN_AUDIO_TRIGGER_MAP.md), and [sample loading](SPINWIN_AUDIO_SAMPLE_CATALOG.md).

## System output is not the same as all channels

The executable calls the FMOD FSOUND_SetPaused import through thunk 0x00414252 with channel argument -1000. In FMOD 3.x headers this is FSOUND_SYSTEMCHANNEL, the special channel ID for the global software-mixing output. FSOUND_ALL is a different constant (-3). So this path pauses/resumes the mixer output; it does not issue a stop or a pause request against each individual retained sample channel.

The relevant arguments are consistent:

- Pause: FSOUND_SetPaused(-1000, -1).
- Resume: FSOUND_SetPaused(-1000, 0).

## Window focus and application activation

WndProc sub_0040F660 has these directly verified event paths:

| Windows message | PE address | FMOD request | Effect |
|---|---:|---|---|
| WM_KILLFOCUS (0x0008) | 0x0040F6D5 → 0x0040F6DC | FSOUND_SetPaused(-1000, -1) | Pauses the system software-mixer output when the window loses keyboard focus. |
| WM_ACTIVATEAPP, wParam != 0 | 0x0040F6FC → 0x0040F703 | FSOUND_SetPaused(-1000, 0) | Resumes the mixer output when the application becomes active. |
| WM_ACTIVATEAPP, wParam == 0 | 0x0040F714 → 0x0040F71B | FSOUND_SetPaused(-1000, -1) | Pauses the mixer output when the application becomes inactive. |

These branches also call the window/input housekeeping helpers after the FMOD request. The pause parameter is the integer -1 in the original executable, not a boolean 1.

## Display-mode changes

sub_0040F520 brackets its display transition with the same system-output calls:

1. At 0x0040F523/0x0040F525, it pushes -1 (pause) and -1000 (system channel); the call at 0x0040F52A pauses the mixer output.
2. It releases/rebuilds the display resources and performs the display-mode branch.
3. It runs the resource and input cleanup helpers at 0x0040F5B2 and 0x0040F5B7.
4. At 0x0040F5BC/0x0040F5BE, it pushes 0 (resume) and -1000; the call at 0x0040F5C3 resumes the mixer output.

The settings-panel display toggle reaches this function at 0x00403C8B only after the display-depth capability gate passes. The initial window/display setup can also reach it from sub_0040F5D0 at 0x0040F5E7.

A critical separation: this routine does not stop and recreate the ambience, intro, trophy, horse, or counter channels. It temporarily pauses the system mixer output while the graphics mode changes.

## Screen-transition audio lifecycle

For the full selector-to-callback map and Trial-screen button branches, see [SPINWIN_AUDIO_SCREEN_LIFECYCLE.md](SPINWIN_AUDIO_SCREEN_LIFECYCLE.md).

### Return to the Title/intro handler

The screen dispatcher sub_0040A600 calls sub_004099A0 on its selector-4 path. The helper executes this order:

1. Stops the retained BackAmb1 channel (0x008EAC54) at 0x004099A6.
2. Stops BackAmb2 (0x008EACD4) at 0x004099B2.
3. Starts Intro.ogg through the ordinary automatic-channel wrapper at 0x004099BE.
4. Stores the returned channel ID to 0x008EAD00 at 0x004099CA.

This is an explicit replacement sequence: ambience stops before the intro sample is started.

### Prices-screen entry and Trophy loop

The dispatcher calls sub_00408310 on its selector-5 Prices-screen path. Its audio prelude is:

1. Stop the retained Intro channel (0x008EAD00) at 0x00408344.
2. Start TrophyLoop.ogg at 0x00408350.
3. Store its returned channel ID in 0x008EA748 at 0x00408355.

The Trophy exit branch in sub_00409690, when its state test at 0x008EA71C passes the Title-return path, stops the TrophyLoop channel at 0x0040970A, plays CountTick.ogg at 0x00409716, and requests the Title label at 0x00409720. The Intro track is started by the separate selector-4 Title handler, not by that Trophy exit block itself.

### Resume branches and ambience recreation

The high-score navigation code has two distinct branches controlled by the signed value at 0x0041F5AC:

- When it is positive, the path calls sub_004031C0(0) at 0x00409AEF or 0x00409F1B. That zero-argument mode starts BackAmb1 and BackAmb2, stores their channel IDs at 0x008EAC54 and 0x008EACD4, and applies the current background volume to each channel. The caller then plays Tick.ogg and stops the retained Intro channel (0x008EAD00).
- When it is zero or negative, the alternative path stops Intro and plays CountTick.ogg (0x00409AD4/0x00409ADF, or 0x00409F0B/0x00409F13). It does not call the zero-argument ambience-start branch there.

sub_004031C0(0) itself does not first stop old ambience channel IDs. The callers' screen/state ordering therefore matters; it should not be treated as a self-contained idempotent “replace ambience” helper.

### Game-over and terminal spin paths

In sub_004029B0, the no-spins-left/terminal Fortune branches start GameOver.ogg and save its channel at 0x008EAF5C (0x00402A10 or 0x00402A6C). They then stop the two ambience channels (0x00402A16/0x00402A21 or 0x00402A77/0x00402A83). On the qualifying later 2×-bonus branches the code stops the retained GameOver channel (0x00402B32/0x00402BB1) before starting X2Bonus.ogg.

Other retained-loop stops are summarized in [SPINWIN_AUDIO_CHANNELS.md](SPINWIN_AUDIO_CHANNELS.md): CountLoop completes/stops at 0x004045A5; HorseLoop channels stop in the race finish paths; Slot2 stops at the Cherry Triple stage transition; and three shared transition branches stop the same CountLoop/HorseLoop1/HorseLoop2/Slot2 set.

## Retained IDs are not cleared by the stop calls

For the ten channel globals catalogued in SPINWIN_AUDIO_CHANNELS.md, the direct PE references show stores of returned playback-channel IDs and later reads passed to FSOUND_StopSound. No explicit zero-store follows those stop calls in the listed paths. The global therefore remains a stale channel number after a stop until a later play overwrites it. Do not assume that a nonzero stored value guarantees the channel is currently playing.

This matters when changing transitions: preserve each stop-before-replacement edge, and do not use the retained integer as a reliable “currently active” flag without checking the original state/flow.

## Readable C lifecycle planner and tests

spinwin_audio_lifecycle.c/.h is a small analysis-only planner for the focus and display-mode pause calls. It returns the exact FMOD channel/paused arguments as data; it does not call FMOD or modify runtime behavior.

Build and run from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_audio_lifecycle.c test_spinwin_audio_lifecycle.c \
  -o test_spinwin_audio_lifecycle
./test_spinwin_audio_lifecycle
~~~

Six tests cover kill-focus pause, application activation/deactivation, display-transition pause/resume, and unrelated/unknown messages.
