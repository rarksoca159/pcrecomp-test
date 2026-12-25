# Spin & Win manual decompilation notes

These are analysis-only reconstructions from the supplied `SpinWin.exe` and the matching instruction-level recomp output. They are not original source code, are not produced by Ghidra, and are not part of the Android build.

- [Entry-point startup](SPINWIN_ENTRYPOINT.md) — PE identity, CRT startup wrapper at `0x00415264`, and the handoff to the game-facing routine.
- [Main window and message loop](SPINWIN_MAIN_LOOP.md) — window creation, `GetMessageA` / `PeekMessageA`, frame cadence, and the WinMain-like function at `0x0040F9D0`.
- [Keyboard and mouse messages](SPINWIN_INPUT.md) — WNDPROC cases, key-state bytes, mouse buttons, double-click flags, and reference-counted mouse capture.
- [Per-frame input](SPINWIN_FRAME_INPUT.md) — cursor sampling, frame-side keyboard-state consumption, text translation, and relative-mouse recentering.
- [DirectDraw display setup](SPINWIN_DISPLAY_SETUP.md) — desktop color-depth branch, exclusive fullscreen flip chain, windowed off-screen surface, and HWND clipper.
- [Named resources and surface lifetime](SPINWIN_RESOURCE_OBJECTS.md) — 256-entry resource registry, 64-slot DirectDraw surface pool, and mode-change release/recreation.
- [Image loading and pixel operations](SPINWIN_IMAGE_PIPELINE.md) — BMP/ILBM/GFX loader dispatch, indexed-color expansion, magenta masks, and horizontal mirroring.
- [DirectDraw pixel conversion](SPINWIN_PIXEL_CONVERSION.md) — pitch-aware same-depth copies, the format-conversion dispatcher, and specialized 24-to-15/16-bpp paths.
- [DirectDraw rendering](SPINWIN_RENDERING.md) — Flip/Blt presentation, lost-surface recovery, device teardown, and viewport bounds.
- [Interaction objects](SPINWIN_OBJECT_INPUT.md) — 32-entry object table, pointer hit-testing, current-target update, and per-frame object processing.
- [Bitmap-font text rendering](SPINWIN_TEXT_RENDERING.md) — glyph records, signed-byte character lookup, text-width measurement, and centered text drawing.
- [Bitmap-font text rendering](SPINWIN_TEXT_RENDERING.md) — glyph records, signed-byte character lookup, text width measurement, and centered text drawing.

## Readable C experiments

- [Manual C module](manual_c/README.md) — standalone, testable C reconstructions of object/input behavior, the DirectDraw display-path decision, resource-surface cleanup, and tested pixel-memory operations including pitch-aware copying, RGB24 conversion, and bitmap-font text measurement. It is analysis-only and is not linked into the Android build.

## Evidence and naming

An address name such as `sub_0040F000` is the recovered function's address-based name, not a guessed original symbol. Descriptive aliases such as `g_app_active_8ED558` are analysis labels based on the observed read/write behavior. Where a global's complete meaning is not yet proven, the notes keep the address visible.

The branch's `android/app/src/main/cpp/reconstructed/c/recomp_0000_split/` files remain the instruction-level runtime build inputs. These notes are intended to guide a future normal-C/C++ reimplementation without changing that known-working path prematurely.
