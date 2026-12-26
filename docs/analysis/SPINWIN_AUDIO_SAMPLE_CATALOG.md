# Spin & Win — FMOD sample-load catalog

The catalog is reconstructed from the successful branch of `sub_00401080` in the Library copy of `SpinWin.exe` (PE image base `0x00400000`). Each row corresponds to one call to the import thunk `0x00414276`, which jumps through `0x0041D1F0` (`_FSOUND_Sample_Load@20`). The executable contains 62 calls in this sequence. The `filename_address` values below point to the original NUL-terminated strings in the PE data image.

## Common call arguments

Every call uses the same five arguments, in the original stack order after reversing the push sequence: `index = -2`, `filename`, `mode`, `offset = 0`, `length = 0`. The `-2` value is `FSOUND_UNMANAGED` in the FMOD 3.x API, so the sample handles are explicitly tracked by the game and later freed by `sub_00401770`.

| Raw mode | FMOD 3.x flags | Count | Meaning |
|---:|---|---:|---|
| `0x130` | `FSOUND_NORMAL` (`16BITS | SIGNED | MONO`) | 54 | Standard sample mode. |
| `0x132` | `FSOUND_NORMAL | FSOUND_LOOP_NORMAL` | 7 | Forward-looping sample. |
| `0x150` | `16BITS | SIGNED | STEREO` | 1 | Stereo sample mode. |

These bit names and values match the FMOD 3.x `FSOUND_MODES` definitions; for encoded formats, FMOD documents that the source file format may override sample-format bits, while the loop bit remains a meaningful loading behavior.

## All 62 original loads

| # | Load call | Filename string VA | Handle global | Filename | Mode |
|---:|---:|---:|---:|---|---:|
| 1 | `0x0040111D` | `0x0041F540` | `0x008EA5AC` | `Audio/BackAmb1.ogg` | `0x132` |
| 2 | `0x00401137` | `0x0041F52C` | `0x008EA598` | `Audio/BackAmb2.ogg` | `0x132` |
| 3 | `0x00401151` | `0x0041F514` | `0x00425A14` | `Audio/ButtonFlash.ogg` | `0x130` |
| 4 | `0x0040116B` | `0x0041F504` | `0x008EA5E4` | `Audio/Click.ogg` | `0x130` |
| 5 | `0x00401185` | `0x0041F4F0` | `0x008EA5BC` | `Audio/CountDone.ogg` | `0x130` |
| 6 | `0x0040119F` | `0x0041F4DC` | `0x008EA5C4` | `Audio/CountLoop.ogg` | `0x132` |
| 7 | `0x004011B9` | `0x0041F4C8` | `0x008EA5B0` | `Audio/CountTick.ogg` | `0x130` |
| 8 | `0x004011D3` | `0x0041F4B8` | `0x008EA568` | `Audio/Dice1.ogg` | `0x130` |
| 9 | `0x004011ED` | `0x0041F4A8` | `0x008EA56C` | `Audio/Dice2.ogg` | `0x130` |
| 10 | `0x00401207` | `0x0041F498` | `0x008EA578` | `Audio/Dice3.ogg` | `0x130` |
| 11 | `0x00401221` | `0x0041F484` | `0x008EA5D8` | `Audio/Fanfare.ogg` | `0x130` |
| 12 | `0x0040123B` | `0x0041F470` | `0x008EA5CC` | `Audio/FlipCard.ogg` | `0x130` |
| 13 | `0x00401255` | `0x0041F454` | `0x008EA5B4` | `Audio/FUllBoardJingle.ogg` | `0x130` |
| 14 | `0x0040126F` | `0x0041F440` | `0x008EA5B8` | `Audio/GameOver.ogg` | `0x130` |
| 15 | `0x00401289` | `0x0041F430` | `0x008EA564` | `Audio/Gun.ogg` | `0x130` |
| 16 | `0x004012A3` | `0x0041F418` | `0x008EA59C` | `Audio/HorseApplause.ogg` | `0x130` |
| 17 | `0x004012BD` | `0x0041F404` | `0x008EA584` | `Audio/HorseGoal.ogg` | `0x130` |
| 18 | `0x004012D7` | `0x0041F3EC` | `0x004259CC` | `Audio/HorseLoop1.ogg` | `0x132` |
| 19 | `0x004012F1` | `0x0041F3D4` | `0x004259C4` | `Audio/HorseLoop2.ogg` | `0x132` |
| 20 | `0x0040130B` | `0x0041F3C4` | `0x008EA5C0` | `Audio/Intro.ogg` | `0x130` |
| 21 | `0x00401325` | `0x0041F3B0` | `0x004259E8` | `Audio/Jingle01.ogg` | `0x130` |
| 22 | `0x0040133F` | `0x0041F39C` | `0x004259F4` | `Audio/Jingle02.ogg` | `0x130` |
| 23 | `0x00401359` | `0x0041F388` | `0x004259F0` | `Audio/Jingle03.ogg` | `0x130` |
| 24 | `0x00401373` | `0x0041F374` | `0x00425A00` | `Audio/Jingle04.ogg` | `0x130` |
| 25 | `0x0040138D` | `0x0041F360` | `0x004259FC` | `Audio/Jingle05.ogg` | `0x130` |
| 26 | `0x004013A7` | `0x0041F34C` | `0x00425A08` | `Audio/Jingle06.ogg` | `0x130` |
| 27 | `0x004013C1` | `0x0041F338` | `0x00425A04` | `Audio/Jingle07.ogg` | `0x130` |
| 28 | `0x004013DB` | `0x0041F324` | `0x00425A0C` | `Audio/Jingle08.ogg` | `0x130` |
| 29 | `0x004013F5` | `0x0041F310` | `0x00425A10` | `Audio/Jingle09.ogg` | `0x130` |
| 30 | `0x0040140F` | `0x0041F2FC` | `0x008EA5D0` | `Audio/Jingle10a.ogg` | `0x130` |
| 31 | `0x00401429` | `0x0041F2E8` | `0x008EA5F0` | `Audio/Jingle10b.ogg` | `0x130` |
| 32 | `0x00401443` | `0x0041F2D4` | `0x008EA5E0` | `Audio/Jingle10c.ogg` | `0x130` |
| 33 | `0x0040145D` | `0x0041F2C0` | `0x004259F8` | `Audio/Jingle11.ogg` | `0x130` |
| 34 | `0x00401477` | `0x0041F2AC` | `0x008EA594` | `Audio/Ladder1.ogg` | `0x130` |
| 35 | `0x00401491` | `0x0041F298` | `0x008EA588` | `Audio/Ladder2.ogg` | `0x130` |
| 36 | `0x004014AB` | `0x0041F284` | `0x008EA580` | `Audio/Ladder3.ogg` | `0x130` |
| 37 | `0x004014C5` | `0x0041F270` | `0x008EA5F8` | `Audio/Ladder4.ogg` | `0x130` |
| 38 | `0x004014DF` | `0x0041F25C` | `0x008EA5F4` | `Audio/Ladder5.ogg` | `0x130` |
| 39 | `0x004014F9` | `0x0041F244` | `0x008EA574` | `Audio/MemTableCombo.ogg` | `0x130` |
| 40 | `0x00401513` | `0x0041F22C` | `0x008EA570` | `Audio/MemTableFlip.ogg` | `0x130` |
| 41 | `0x0040152D` | `0x0041F214` | `0x008EA5A0` | `Audio/MemTableNo.ogg` | `0x130` |
| 42 | `0x00401547` | `0x0041F200` | `0x008EA5DC` | `Audio/MenuClose.ogg` | `0x130` |
| 43 | `0x00401561` | `0x0041F1EC` | `0x008EA5D4` | `Audio/MenuOpen.ogg` | `0x130` |
| 44 | `0x0040157B` | `0x0041F1D8` | `0x008EA5A4` | `Audio/Scratch.ogg` | `0x130` |
| 45 | `0x00401595` | `0x0041F1C8` | `0x008EA5EC` | `Audio/Slot1.ogg` | `0x130` |
| 46 | `0x004015AF` | `0x0041F1B8` | `0x004259B8` | `Audio/Slot2.ogg` | `0x132` |
| 47 | `0x004015C9` | `0x0041F1A8` | `0x004259BC` | `Audio/Slot3.ogg` | `0x130` |
| 48 | `0x004015E3` | `0x0041F198` | `0x004259D0` | `Audio/Spin1.ogg` | `0x130` |
| 49 | `0x004015FD` | `0x0041F188` | `0x004259D4` | `Audio/Spin2.ogg` | `0x130` |
| 50 | `0x00401617` | `0x0041F178` | `0x004259E0` | `Audio/Spin3.ogg` | `0x150` |
| 51 | `0x00401631` | `0x0041F164` | `0x004259B4` | `Audio/Success1.ogg` | `0x130` |
| 52 | `0x0040164B` | `0x0041F150` | `0x004259B0` | `Audio/Success2.ogg` | `0x130` |
| 53 | `0x00401665` | `0x0041F13C` | `0x004259C0` | `Audio/Success3.ogg` | `0x130` |
| 54 | `0x0040167F` | `0x0041F12C` | `0x008EA57C` | `Audio/Tick.ogg` | `0x130` |
| 55 | `0x00401699` | `0x0041F114` | `0x008EA58C` | `Audio/TrophyLoop.ogg` | `0x132` |
| 56 | `0x004016B3` | `0x0041F0FC` | `0x008EA5A8` | `Audio/TrophyPick.ogg` | `0x130` |
| 57 | `0x004016CD` | `0x0041F0E8` | `0x008EA55C` | `Audio/TrophyPut.ogg` | `0x130` |
| 58 | `0x004016E7` | `0x0041F0D0` | `0x008EA5C8` | `Audio/TrophyReceive.ogg` | `0x130` |
| 59 | `0x00401701` | `0x0041F0B8` | `0x004259E4` | `Audio/TrophyTrash.ogg` | `0x130` |
| 60 | `0x0040171B` | `0x0041F0A4` | `0x008EA5E8` | `Audio/Wrong1.ogg` | `0x130` |
| 61 | `0x00401735` | `0x0041F090` | `0x008EA590` | `Audio/Wrong2.ogg` | `0x130` |
| 62 | `0x0040174F` | `0x0041F07C` | `0x008EA560` | `Audio/X2Bonus.ogg` | `0x130` |

## Cross-check against cleanup

Every one of the 62 destination globals appears exactly once in the cleanup list used by `sub_00401770`; the set of loaded handle globals and the set freed by cleanup are identical. The load order and cleanup order are not identical, so the table preserves the PE load order rather than sorting by global address. The C test compares both sets.

Notable links to already recovered behavior:
- `0x008EA5CC` is `Audio/FlipCard.ogg`; the high-score auxiliary control at `0x00409F44` plays this handle before calling the guarded cleanup routine.
- `0x008EA5DC` is `Audio/MenuClose.ogg`.
- `0x008EA5D4` is `Audio/MenuOpen.ogg`.
- `0x008EA5B0` is `Audio/CountTick.ogg`.
- The only stereo-mode load is `Audio/Spin3.ogg`, stored at `0x004259E0`.
- The seven forward-loop mode loads are `BackAmb1`, `BackAmb2`, `CountLoop`, `HorseLoop1`, `HorseLoop2`, `Slot2`, and `TrophyLoop`.

## Readable C catalog and tests

`manual_c/spinwin_audio_sample_catalog.c` is a data-only transcription. Each entry records the original call address, string VA, handle global, filename, sample index, mode flags, offset, and length. It does not invoke FMOD or load audio.

Build and run with strict C11 from `docs/analysis/manual_c`:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_audio_sample_catalog.c test_spinwin_audio_sample_catalog.c \
  -o test_spinwin_audio_sample_catalog
./test_spinwin_audio_sample_catalog
```

Five tests verify all 62 unique entries, the full 62-slot match against the cleanup list, the exact mode distribution, important sample-to-global mappings, and the load-call/string-address bounds.
