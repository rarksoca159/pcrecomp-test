# Spin & Win manual decompilation notes

These are analysis-only reconstructions from the supplied `SpinWin.exe` and the matching instruction-level recomp output. They are not original source code, are not produced by Ghidra, and are not part of the Android build.

- [Entry-point startup](SPINWIN_ENTRYPOINT.md) — PE identity, CRT startup wrapper at `0x00415264`, and the handoff to the game-facing routine.
- [Main window and message loop](SPINWIN_MAIN_LOOP.md) — window creation, `GetMessageA` / `PeekMessageA`, frame cadence, and the WinMain-like function at `0x0040F9D0`.
- [Keyboard and mouse messages](SPINWIN_INPUT.md) — WNDPROC cases, key-state bytes, mouse buttons, double-click flags, and reference-counted mouse capture.
- [Per-frame input](SPINWIN_FRAME_INPUT.md) — cursor sampling, frame-side keyboard-state consumption, text translation, and relative-mouse recentering.
- [DirectDraw display setup](SPINWIN_DISPLAY_SETUP.md) — desktop color-depth branch, exclusive fullscreen flip chain, windowed off-screen surface, and HWND clipper.
- [Named resources and surface lifetime](SPINWIN_RESOURCE_OBJECTS.md) — 256-entry resource registry, 64-slot DirectDraw surface pool creation, mode-change release/recreation, missing-surface creation and magenta source-key setup, and registry-wide upload pass.
- [Active-resource animation and viewport lifecycle](SPINWIN_RESOURCE_DRAWING_AND_VIEWPORT.md) — timestamp-based list reordering, affine/masked/indexed frame renderers, viewport clipping, and the active-record draw pass.
- [Image loading and pixel operations](SPINWIN_IMAGE_PIPELINE.md) — BMP and indexed ILBM reader behavior, GFX chunk parsing, 8-bpp-to-RGB24 loading, and raw-depth pass-through, BMP/ILBM/GFX loader dispatch, indexed-color expansion, magenta masks, horizontal mirroring, and the reconstructed surface-upload coordinator.
- [Win32 file-open mode parser](SPINWIN_FILE_MODE.md) — recovered `r`/`w`/`a` and `+` flags, CRT share selector conversion, `CreateFileA` arguments, and the PE-confirmed `rb` image-read / `wb` settings-write strings.
- [Win32 descriptor and stream I/O](SPINWIN_STREAM_IO.md) — descriptor-table layout, low-level ReadFile, SetFilePointer error handling, close behavior, and the mode-dependent text translation path.
- [Settings-file serialization](SPINWIN_SETTINGS_FORMAT.md) — the exact `settings.bin` load/save field order, primitive encodings, 50 string/value records, and file-size accounting.
- [Leaderboard insertion and name-entry callback](SPINWIN_LEADERBOARD.md) — five ten-entry ranking groups, higher-score and lower-Fortune-spin ordering, stable tie placement, and the text-completion callback.
- [Leaderboard score/name display](SPINWIN_LEADERBOARD_DISPLAY.md) — the ten-row drawing loop, decimal score formatting, right-aligned score text, row spacing, and inserted-row blink rule.
- [High-score screen mode selector](SPINWIN_HIGHSCORE_MODE.md) — five selectable game modes, the three-mode cycle/confirm interaction, Marathon and Fortune direct selection, transition descriptions, and sound-request behavior.
- [High-score start, resume, and exit controls](SPINWIN_HIGHSCORE_NAVIGATION.md) — saved-session resume branches, alternate new-game selection, sound and screen-label requests, and exit-to-Title handling.
- [High-score auxiliary sound and text-state control](SPINWIN_HIGHSCORE_SOUND_CONTROL.md) — the gated click action, ordered FMOD sample cleanup, audio close, and nullable text-helper marker write.
- [FMOD initialization guard lifecycle](SPINWIN_AUDIO_INIT_GUARD.md) — the `0x004259D8` version/init/failure/success state transitions, 62 sample loads, and both cleanup call sites.
- [FMOD sample-load catalog](SPINWIN_AUDIO_SAMPLE_CATALOG.md) — all 62 sample filenames, handle destinations, load flags, and cross-check against cleanup.
- [Audio trigger and event map](SPINWIN_AUDIO_TRIGGER_MAP.md) — the verified game/UI events and state gates that trigger playback, grouped by subsystem.
- [FMOD channels and volume control](SPINWIN_AUDIO_CHANNELS.md) — the four playback/stop/master-volume wrappers, per-channel ambience gain, retained channel IDs, and loop cleanup paths.
- [FMOD audio lifecycle](SPINWIN_AUDIO_LIFECYCLE.md) — focus and display-mode mixer pause/resume, screen-transition music ordering, ambience restart paths, and retained-channel lifetime notes.
- [Screen dispatcher and Trial audio lifecycle](SPINWIN_AUDIO_SCREEN_LIFECYCLE.md) — selector-to-callback audio starts, Prices/Trophy entry, Trial button paths, deferred FMOD initialization, and cleanup split.
- [Screen state machine and resource flow](SPINWIN_SCREEN_STATE_MACHINE.md) — screen-name parsing, GFX file selection, screen-entry object creation, the Loading FMOD attempt gate, and the two per-frame dispatch phases.
- [Shared Spin/Game hover animation](SPINWIN_SCREEN_HOVER_ANIMATION.md) — mode-specific sprite slide-in, exact draw coordinates, root-object hit-test gate, and the two progress-control regions.
- [Sprite-frame selection and primary-surface draw](SPINWIN_SPRITE_DRAW.md) — 0x28-byte frame lookup, index/surface gates, anchor/origin math, and the primary BltFast handoff.
- [Extended DirectDraw blitter](SPINWIN_EXTENDED_BLIT.md) — wrap flags, one-step screen-edge correction, and source-preserving splitting into up to four BltFast rectangles.
- [Complete sprite-drawing pipeline](SPINWIN_SPRITE_PIPELINE.md) — integrates sprite-frame selection, primary/secondary surface choice, wrap splitting, viewport clipping, and BltFast execution in original call order.
- [Saved settings and game-state meanings](SPINWIN_SETTINGS_GLOBALS.md) — the five game modes, screen-state selector, credits/spin counters, leaderboards, display/audio options, the 2× prize-multiplier flag, fresh-game counter, and the prize-wheel sector/rotation animation state.
- [Saved grid and matching-card arrays](SPINWIN_SETTINGS_GAME_ARRAYS.md) — the shuffled 16-position matching values, per-position state, and the two 5-by-5 cell arrays.
- [Prize-wheel spin update](SPINWIN_WHEEL_SPIN.md) — oscillator-to-step calculation, eased rotation offset, progress, final sector wrapping, and the boundaries of the readable C extraction.
- [Prize-result dispatch and mode tables](SPINWIN_PRIZE_RESULT_DISPATCH.md) — all five 28-sector distributions, the 16-result jump table, resource selection, and the separate reward callbacks.
- [Game01–Game12 callback catalog](SPINWIN_MINIGAME_CALLBACKS.md) — the eight side-game instruction messages, callback entry points, stated payout rules, and four special reward/matching handlers.
- [Game01 Bonus Ladder](SPINWIN_BONUS_LADDER.md) — lamp phase timing, strict green-window click rule, five-rung 3,100-credit total, and phase-speed increase.
- [Game02 Golden Star](SPINWIN_GOLDEN_STAR.md) — hidden target selection, two door-state arrays, one-door-per-update reveals, and the 100-credit-per-covered-door reward.
- [Game03 Scratch Cards](SPINWIN_SCRATCH_CARDS.md) — 16-card value setup, the 128-swap shuffle, permanent reveal behavior, ascending-index pair matching, five prize tiers, and result timing.
- [Game12 Matching Doors](SPINWIN_MATCHING_DOORS.md) — 16 paired values, 128 random swaps, mismatch recovery, the special +2 pair, and the three-option spin/credit rewards.
- [Game09 Spin Reward](SPINWIN_SPIN_REWARD.md) — exact +1/+2/−1 selector outcomes, shared counter updates, the negative clamp, and the event-1 completion gate.
- [Game10 Bonus Prize Pick](SPINWIN_BONUS_PRIZE_PICK.md) — four credit awards, their original text and UI refresh pointers, and the event-1 label trigger.
- [Game11 2× Prize Multiplier](SPINWIN_DOUBLE_PRIZE.md) — first-time ownership, already-owned behavior, the positive-only Fortune spin decrement, and the update-event label gate.
- [2× Prize multiplier countdown](SPINWIN_DOUBLE_PRIZE_TIMER.md) — countdown gating, 64-step ownership-flag phase, and the one-time doubling transition at 320.
- [2× Prize animation and payout](SPINWIN_DOUBLE_PRIZE_ANIMATION.md) — the full `sub_004043A0` frame state machine, 3-pass credit transfer, helper conditions, and completion UI requests.
- [2× Prize frame callback and progress timer](SPINWIN_DOUBLE_PRIZE_FRAME_CALLBACK.md) — event dispatch, the independent 0.4 progress tick, and direct glyph-width measurement through `sub_004121B0`.
- [2× Prize event-2 frame rendering](SPINWIN_DOUBLE_PRIZE_FRAME_RENDER.md) — ordered background/glyph/text requests, 28-glyph ring geometry, and four menu hit regions.
- [2× Prize fourth-control decision and new-record path](SPINWIN_DOUBLE_PRIZE_SPECIAL_CONTROL.md) — score qualification, input-reset/status branches, cleanup ordering, and the conditional “Prices” banner.
- [Game04 Horse Race movement and prizes](SPINWIN_HORSE_RACE.md) — four-horse progress/speed updates, random speed changes, global slowdown rule, finish ordering, and 4,000/750/250/0-credit prizes.
- [Question Quiz data and interaction](SPINWIN_QUIZ_DATA.md) — all 62 embedded questions, random selection, 32-swap answer order, clicked-answer correctness check, and 2,000-credit award.
- [Four Spades board generation](SPINWIN_FOUR_SPADES.md) — the 4×4 tile initialization, reserved spade value, and random row/column placement.
- [Cherry Triple reel strip and shuffle](SPINWIN_CHERRY_TRIPLE.md) — the original 30-symbol/three-reel matrix, 128 same-reel row swaps, and five-play countdown.
- [Dice Game roll and reward logic](SPINWIN_DICE_GAME.md) — three independent die phases/speeds, the 0.995 slowdown, 1–6 face conversion, and weighted 3,600-credit maximum.
- [DirectDraw pixel conversion](SPINWIN_PIXEL_CONVERSION.md) — pitch-aware same-depth copies, the complete format matrix, and the recovered serpentine 24-to-15/16-bpp error-diffusion kernel.
- [DirectDraw rendering](SPINWIN_RENDERING.md) — Flip/Blt presentation, lost-surface recovery, device teardown, and viewport bounds.
- [DirectDraw surface restoration](SPINWIN_SURFACE_RESTORE.md) — the ordered sub_0040DDE0 restore pass across the two display surfaces and 64-record pool.
- [DirectDraw display teardown](SPINWIN_DISPLAY_TEARDOWN.md) — the different cleanup orders and pointer conditions in sub_0040D700 and sub_0040DA70.
- [DirectDraw surface-pool release](SPINWIN_SURFACE_POOL_RELEASE.md) — the 64-slot scan, record eligibility marker, COM Release call, and exact clear order.
- [DirectDraw CreateSurface adapter](SPINWIN_DIRECTDRAW_CREATE_SURFACE.md) — original COM arguments, descriptor layout, existing HLE implementation, and host/guest output-pointer bridge.
- [Interaction objects](SPINWIN_OBJECT_INPUT.md) — 32-entry object table, pointer hit-testing, current-target update, and per-frame object processing.
- [Bitmap-font text rendering](SPINWIN_TEXT_RENDERING.md) — glyph records, signed-byte character lookup, text measurement, per-glyph drawing, centered text, source-preserving clipping, and the composed text pipeline.
- [DirectDraw BltFast execution](SPINWIN_BLIT_EXECUTION.md) — recovered call arguments, the `DDBLTFAST_SRCCOLORKEY` flag, busy retry, the original `-1` success value, and deferred lost-surface recovery.
- [DirectDraw HLE and SDL presentation](SPINWIN_DDRAW_HLE.md) — the actual software `BltFast`/`Blt` path, color-key handling, surface pixel storage, and SDL primary-surface presentation.
- [DirectDraw surface Lock and memory access](SPINWIN_SURFACE_ACCESS.md) — original guest Lock/Unlock/pitch/color-key wrappers, resource upload flow, and the Android HLE surface-memory lifecycle.

## Readable C experiments

- [Manual C module](manual_c/README.md) — standalone, testable C reconstructions of object/input behavior, DirectDraw display planning, BltFast execution, surface Lock/Unlock and pitch access, common image-resource name lookup/registration, mark-and-sweep refresh, destruction and 256-slot registry teardown, BMP/ILBM/GFX decoder-to-resource ownership transfer, resource-surface cleanup, the 64-slot surface pool, deferred 64-record DirectDraw Restore pass, pool-wide record release, display teardown, the DirectDraw CreateSurface adapter boundary, missing-surface creation and uploads, image-loader dispatch, the resource-level transparency-mask adapter, integrated BMP/ILBM/GFX resource dispatch and file callback, the endian-aware memory-stream reader, the readable `settings.bin` serializer/deserializer with bounds tests, the prize-wheel spin math, five-mode prize-result dispatch, and Game01–Game12 callback catalog and Game04 Horse Race movement/finish/payout, 62-question quiz data/shuffle, Four Spades board-generation, Cherry Triple reel-shuffle, and Dice Game roll/reward modules with their own tests, the Win32 file API adapter, the BMP and ILBM readers, GFX chunk parsing, indexed-rectangle expansion and both GFX output-depth paths, pixel-memory operations, surface-format conversion and error diffusion, bitmap-font text measurement/drawing, centered placement, clipping, and the composed text pipeline. It is analysis-only and is not linked into the Android build.

## Evidence and naming

An address name such as `sub_0040F000` is the recovered function's address-based name, not a guessed original symbol. Descriptive aliases such as `g_app_active_8ED558` are analysis labels based on the observed read/write behavior. Where a global's complete meaning is not yet proven, the notes keep the address visible.

The branch's `android/app/src/main/cpp/reconstructed/c/recomp_0000_split/` files remain the instruction-level runtime build inputs. These notes are intended to guide a future normal-C/C++ reimplementation without changing that known-working path prematurely.
