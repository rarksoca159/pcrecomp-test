# Spin & Win Android port plan

## Current state

The Android launcher imports the original game folder into app-private storage,
checks that the expected game files exist, and enables **PLAY SPIN & WIN** when
they are present.

The SDL Android activity passes the imported folder to the native entry point.
The native host maps that folder as the guest C: drive, initializes the Win32
HLE runtime, opens the SDL game display, loads `SpinWin.exe` with the
permissive PE/import loader, and runs the reconstructed C output.

## Implemented architecture

- Android launcher and game-folder import using the Storage Access Framework.
- SDL2 2.30.11 Android integration and SDL Java activity glue.
- JNI/native SDL entry point and imported-game-folder argument.
- Guest C: drive mapping to the imported game directory.
- Reconstructed SpinWin lifted C output and dispatch integration.
- Win32 HLE host initialization, PE loading, permissive import binding, and
  execution of the guest game.
- SDL display and Android touch/input path for gameplay.

## Remaining milestones

1. **Keyboard and text input**
   - Verify Android's on-screen keyboard appears at the correct time.
   - Deliver committed text to the game's high-score name-entry control.
   - Verify editing keys and Enter behavior.

2. **Window/dialog input**
   - Verify buttons and dialogs respond correctly to a single tap.

3. **Audio**
   - Verify the FMOD compatibility path used by Spin & Win with SDL2 audio.
   - Test music and sound effects on a physical Android device.

4. **Stability and release**
   - Retest asset paths, save/config writes, pause/resume, and activity
     recreation.
   - Verify display sizing and touch behavior on physical Android devices.
   - Produce and test a release APK after the remaining issues are resolved.

## Technical notes

The target executable is a 32-bit x86 Windows PE. Its lifted C runs as guest
code through the pcrecomp (https://github.com/sp00nznet/pcrecomp) runtime; it is not compiled as native ARM game code.
The Android host and SDL2 provide the platform integration.

The reconstructed C is machine-code lifting, not original developer source.
Some imported Windows/DLL behavior is provided by HLE shims or permissive
fallback stubs, so additional API compatibility work may be needed if new
gameplay paths expose unresolved behavior.
