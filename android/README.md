# Spin & Win Android port

The Android port launches Spin & Win through the reconstructed Win32 runtime
and SDL2. Game files remain in shared device storage; the launcher does not
copy them into the app's private directory.

## Game files

Place the extracted game folder at:

```text
/storage/emulated/0/Download/Spin & Win
```

The folder must contain `SpinWin.exe`, `Graphics/`, and `Audio/`.
On Android 11 and newer, grant **Allow access to manage all files** when
prompted. The launcher can also select another folder on shared device storage.
The selected folder is passed directly to SDL/native runtime as its working
directory, so the game reads its assets and writes `settings.bin` there.

The launcher provides save import/export and the **PLAY SPIN & WIN** action.
It has no separate graphics test screen.

## Runtime

- SDL 2.30.11 is built from the official source and linked into the native JNI
  library. SDL's Android Java glue is included from the same pinned release.
- The native entry point changes its working directory to the selected game
  folder, maps it as the guest C: drive, initializes the Win32 HLE host, opens
  the game display, loads `SpinWin.exe` through the permissive PE/import
  loader, and runs the reconstructed game code.

## Known issues / TODO

1. **Android keyboard and text entry** — verify the high-score name-entry
   prompt on physical Android devices.
2. **Game dialog input** — verify that dialogs respond correctly to a single
   tap.
3. **Game audio** — verify music and sound effects with the FMOD compatibility
   layer.
4. Retest gameplay, pause/resume, screen sizing, save behavior, and stability
   on physical Android devices.
5. Produce and test a release APK after the remaining issues are resolved.

## Build

Open this directory as an Android Gradle project, or run:

```sh
gradle :app:assembleDebug
```

CMake uses FetchContent to clone the official SDL repository at the pinned
`release-2.30.11` tag. The first native build therefore needs network access.

See [PORTING_PLAN.md](PORTING_PLAN.md) for the architecture and progress notes.
The SDL2 license is included in [SDL-LICENSE.txt](SDL-LICENSE.txt).
