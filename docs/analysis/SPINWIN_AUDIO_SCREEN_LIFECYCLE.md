# Spin & Win — screen dispatcher and Trial-screen audio lifecycle

This note fills in the audio side-effects of the screen dispatcher and the Trial-screen controls. It is based on the PE32 executable at image base 0x00400000. The C reconstruction in manual_c is an analysis-only planner: it does not call FMOD, open links, alter guest memory, or participate in the Android runtime.

## Screen selector and direct audio dispatch

The global screen selector is 0x008EAC50. The dispatcher at sub_0040A600 first resolves the current resource/name through sub_00407E60, resets four per-entry state globals, and then makes these direct screen-specific calls:

| Selector | Screen | Dispatcher branch | Direct audio behavior |
|---:|---|---|---|
| 0 | Loading | 0x0040A629 | Resets the loading counter through sub_00407F50. Initialization is requested later by the per-frame update path. |
| 1 | Trial | 0x0040A637 | Calls sub_00407FE0: plays FullBoardJingle or Success1 depending on 0x008EA72C, then stores the returned channel at 0x008EAF4C. |
| 2 | Spin | No direct audio helper in this dispatcher | No direct channel start/stop here; spin/result callbacks request their own effects. |
| 3 | Game/board | No direct audio helper in this dispatcher | No direct channel start/stop here; game and prize callbacks request their own effects. |
| 4 | Title | 0x0040A65D | Calls sub_004099A0: stops both ambience channels and starts Intro, storing its channel. |
| 5 | Prices | 0x0040A645 | Calls sub_00408310: stops Intro, starts TrophyLoop, and stores its channel. |

The dispatcher is called from resource/screen setup paths at 0x004128C8 and 0x004136DE. The selector-5 branch is the Prices screen, not the Trial screen; the TrophyLoop belongs to that Prices/trophy display. This distinction corrects the heading in the earlier lifecycle note.

### Trial screen entry

sub_00407FE0 branches on the raw global 0x008EA72C:

- If it is zero, the game requests FullBoardJingle.ogg through sub_00401020, the configured PlaySoundEx wrapper, with frequency -1, volume 200, and pan -1. The returned channel is stored in 0x008EAF4C.
- If it is nonzero, the game requests Success1.ogg through sub_00401010. The returned channel is stored in the same global.

The code uses a zero/nonzero test for this entry sound. It does not limit the second branch to values 1 or 2.

## Trial-screen controls

The per-frame screen updater sub_0040A890 calls sub_00408020 when the selector is 1, at 0x0040AA0F. That callback has two distinct button hit regions, both checked against the UI root at 0x00917F84:

| Control | Local rectangle (x, y, width, height) | Hit-test call |
|---|---:|---:|
| Order-link control | (171, 435, 140, 34) | 0x0040805F |
| Continue/exit control | (324, 435, 140, 34) | 0x004080E1 |

### Order-link control

When the first region is activated, the callback stops the retained Trial-jingle channel at 0x004080A1, then calls sub_00401EC0 at 0x004080A9. That helper passes the string at 0x00423718 to sub_0040F350. The string is the original URL:

http://www.arcadelab.com/order_spinwin.html

sub_0040F350 copies the NUL-terminated text into 0x008ECF4C and writes 0xFFFFFFFF to the associated marker 0x008ED568. The executable path analyzed here stores the URL as UI text; this call chain does not itself prove that it launches a browser. The order-link interaction does not call FSOUND_Close.

### Continue/exit control and the cleanup split

When the second region is activated, the code branches on 0x008EA72C:

| Raw state | Ordered requests | Outcome |
|---:|---|---|
| 0 | Play CountTick at 0x00408130; stop the channel in 0x008EAF4C at 0x0040813B; pass the Title string (0x00423A0C) to sub_004136B0 at 0x00408145. | Switches to Title; no FMOD cleanup call in this branch. |
| 1 | Play CountTick at 0x00408163; stop 0x008EAF4C at 0x0040816F; call sub_00401770 at 0x00408174; call sub_0040F350(NULL) at 0x0040817B. | Runs guarded cleanup: if the FMOD guard is nonzero, frees the 62 samples and closes FMOD. |
| 2 | Same sequence as state 1. | Same guarded FMOD cleanup path. |
| Other values | No CountTick/stop/cleanup sequence in these state-specific branches. | No action from this branch. |

The FMOD cleanup helper does not reset its guard (0x004259D8); see SPINWIN_AUDIO_INIT_GUARD.md. The NULL text-helper call writes the marker but does not clear the existing text buffer. Do not model either behavior as a simple “stop music” operation.

## Deferred FMOD initialization during Loading

The screen's per-frame update at sub_0040A890 calls sub_00407F60 at 0x0040A8A4 only while the selector is 0 (Loading). That helper returns while the completed-resource counter 0x008EADCC is less than or equal to 4. Once it is greater than 4:

1. If the one-shot attempt marker 0x008EACDC is zero, it calls sub_00401080 to initialize FMOD.
2. It then writes 0xFFFFFFFF to 0x008EACDC whether the initializer succeeded or failed.
3. If the signed frame/progress value 0x008ED618 is greater than 0x4E2 (1250), it requests the Title string through sub_004136B0.

The marker is an attempt/one-shot gate, not the FMOD success guard. FMOD success is separately recorded at 0x004259D8 inside sub_00401080. The Loading entry helper at 0x0040A600 calls sub_00407F50, which resets 0x008EADCC to zero.

## Readable C extraction and tests

manual_c/spinwin_audio_screen_lifecycle.c reconstructs the direct screen-dispatch requests and both Trial-screen control paths as ordered event plans. The planner leaves hit testing, resource creation, text copying, FMOD calls and global writes to the caller; it contains no FMOD dependency.

Build and run from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_audio_screen_lifecycle.c test_spinwin_audio_screen_lifecycle.c \
  -o test_spinwin_audio_screen_lifecycle
./test_spinwin_audio_screen_lifecycle
~~~

Eleven tests cover Title and Prices channel replacement, both Trial-entry sounds, screen paths without direct dispatcher audio, the order-link stop/text action, and the two different continue/exit outcomes.
