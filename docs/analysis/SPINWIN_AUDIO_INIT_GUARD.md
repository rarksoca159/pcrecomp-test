# Spin & Win — FMOD initialization guard lifecycle

This analysis uses the original `SpinWin.exe` (PE32, image base `0x00400000`) stored in the Library. The recovered state planner is `manual_c/spinwin_audio_init_guard.c`; it is analysis-only and does not call FMOD or participate in the Android build.

## Guard references

A full disassembly search of the original executable finds exactly five direct references to `0x004259D8`:

| Instruction address | Operation | Meaning |
|---|---|---|
| `0x00401080` | read | `sub_00401080` returns immediately when the guard is nonzero. |
| `0x004010AC` | write `0` | Rejects an FMOD DLL version below 3.71. |
| `0x004010EB` | write `0` | Records a failed `FSOUND_Init` call. |
| `0x00401103` | write `0xFFFFFFFF` | Records successful FMOD initialization. |
| `0x00401770` | read | `sub_00401770` skips cleanup when zero; otherwise it frees the sample handles and closes FMOD. |

The initial DWORD in the PE data image is zero. The cleanup helper at `0x00401770` contains no write to `0x004259D8`.

## Initialization (`sub_00401080`)

The entry guard is checked first. When nonzero, no FMOD calls or sample loads are attempted. When zero, the routine performs this sequence:

1. Calls `FSOUND_GetVersion` through import slot `0x0041D1E4`.
2. Compares the returned `float` with the PE constant at `0x0041D200`, which is exactly `3.71f`. The x87 condition path accepts ordered values greater than or equal to 3.71; lower or unordered values fail.
3. On version failure, logs `FMOD Error: Wrong DLL Version` (string at `0x0041F580`), writes zero to the guard at `0x004010AC`, and returns.
4. On version success, calls `FSOUND_SetMemorySystem` through import slot `0x0041D1E8`. The five stack arguments resolve to memory block `0x00425A1C`, size `5,000,000` (`0x004C4B40`), and three zero callback arguments.
5. Calls `FSOUND_Init` through import slot `0x0041D1EC` with `(44100, 64, 0)`.
6. If `FSOUND_Init` returns zero, logs `FSOUND Init: Failed` (string at `0x0041F568`), writes zero at `0x004010EB`, and returns.
7. If initialization succeeds, logs `FSOUND Init: Ok` (string at `0x0041F554`), writes `0xFFFFFFFF` to the guard at `0x00401103`, and then makes 62 `FSOUND_Sample_Load` calls through import slot `0x0041D1F0`.

The successful guard write occurs **before** the first sample-load call at `0x0040110D`. Thus the flag records successful FMOD system initialization, not successful completion of all 62 sample loads.

## When initialization is requested

The only direct call to `sub_00401080` found in the executable is at `0x00407F72`. Its caller checks that `0x008EADCC` is greater than 4 and `0x008EACDC` is zero. After the call returns, it writes `0xFFFFFFFF` to `0x008EACDC` regardless of whether FMOD initialization succeeded. This caller-side one-shot marker is separate from the FMOD cleanup guard at `0x004259D8`.

## When cleanup runs (`sub_00401770`)

The cleanup helper begins by testing `0x004259D8`. A zero value returns immediately. A nonzero value runs the verified 62-slot `FSOUND_Sample_Free` sequence and then calls `FSOUND_Close` through import slot `0x0041D1E0`.

Two direct callers were found:

- `0x00408174`, in a scene/control path entered when the state at `0x008EA72C` is 1 or 2.
- `0x00409FA3`, in the high-score auxiliary-control branch reconstructed in [SPINWIN_HIGHSCORE_SOUND_CONTROL.md](SPINWIN_HIGHSCORE_SOUND_CONTROL.md).

Neither the cleanup helper nor these call sites reset `0x004259D8`. Therefore, after successful initialization, cleanup leaves the flag nonzero. A subsequent call to `sub_00401080` will be skipped by its entry guard, while a subsequent call to `sub_00401770` will still pass its nonzero guard and issue the free/close sequence again. Whether those two cleanup paths can occur consecutively in normal game flow is a caller-state question; the static code does not make the cleanup helper itself idempotent.

## The 62 sample-load calls

The successful initialization path issues 62 calls through the `FSOUND_Sample_Load@20` import thunk. Their full load order, filename string addresses, destination handle globals, and mode flags are transcribed in [SPINWIN_AUDIO_SAMPLE_CATALOG.md](SPINWIN_AUDIO_SAMPLE_CATALOG.md). All calls pass sample index `-2` (`FSOUND_UNMANAGED`), offset 0, and length 0. Mode `0x130` occurs 54 times, `0x132` occurs seven times, and `0x150` occurs once.

The high-score control's played handle `0x008EA5CC` maps to `Audio/FlipCard.ogg`. The set of loaded handle globals matches the 62 addresses freed by `sub_00401770`, although their orders differ.

## Readable C model and tests

`spinwin_audio_init_guard_step` models the `FSOUND_GetVersion` call, guard decision, version check, full memory-system setup arguments, init arguments, status message, guard write, and the 62-sample-load request as ordered events. It intentionally does not recreate individual sample filenames or invoke any external API.

Build and run with strict C11:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_audio_init_guard.c test_spinwin_audio_init_guard.c \
  -o test_spinwin_audio_init_guard
./test_spinwin_audio_init_guard
```

Seven tests cover the already-set early return, version rejection (including the x87 unordered case), initialization failure, successful initialization and sample-load ordering/count, persistent guard behavior after cleanup, exact memory-system arguments, and NULL input.
