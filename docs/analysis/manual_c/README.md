# Spin & Win manual C recovery (analysis-only)

These small C files convert a few well-understood instruction-level functions into ordinary C so their behavior can be modified and tested independently.

They are **not** the original source, are not Ghidra output, and are not included in the Android build. The production recomp still uses the generated files under `android/app/src/main/cpp/reconstructed/c/recomp_0000_split/`.

## Recovered functions

| Manual C function | Original guest function | Evidence |
|---|---:|---|
| `spinwin_hit_test` | `sub_0040AB20` | Reverse scans 32 object pointers; rectangle fields at `+0x10`, `+0x14`, `+0x18`, `+0x1C`; returns first hit. |
| `spinwin_ui_object_initialize` / `spinwin_ui_object_register` / `spinwin_ui_object_unregister` / `spinwin_ui_manager_build_dispatch_plan` | `sub_0040B480` / `sub_0040B4D0` / `sub_0040B570` / `sub_0040B880` | Reconstructs base-object initialization, 32-slot registration and ordering, rectangle clamping, unregister compaction, snapshot callback dispatch, clip bounds, focused-object lock toggles, and per-frame field reset. |
| `spinwin_ui_constructor_catalog_find` / `spinwin_ui_constructor_catalog_at` | Constructor bodies at `0x004038B0`, `0x00403DD0`, `0x00403FA0`, `0x0040ADF0`, `0x0040B190`, `0x0040B2E0`, `0x0040B480`, and `0x00413EE0` | Catalogs eight verified base/derived constructor families, static storage addresses, vtable pointers, first/secondary vtable entries, popup openers, and known initialization offsets. |
| `spinwin_advance_key_states` | part of `sub_0040F000` | Key state 1 becomes 2; key state 3 becomes 0. |
| `spinwin_is_new_key_press` | `sub_0040EE60` | Returns true only for state 1, unless interaction gate or text-input mode is set. |
| `spinwin_update_clip_bounds` | `sub_0040D310` | Applies negative-edge filtering and client-bound clamping. |
| `spinwin_key_down` / `spinwin_key_up` | WNDPROC at `sub_0040F660` | Writes the new-key/new-release states and keyboard-changed flag; Escape can request shutdown. |
| `spinwin_capture_acquire` / `spinwin_capture_release` | `sub_0040D2C0` / `sub_0040D2F0` | Preserves the original reference-counted SetCapture/ReleaseCapture behavior. |
| `spinwin_left_*` / `spinwin_right_*` | WNDPROC at `sub_0040F660` | Writes left/right pressed and double-click state values. |
| `spinwin_choose_display_plan` | part of `sub_0040D750` | Reconstructs the desktop BITSPIXEL threshold, 16-bit fullscreen fallback, and surface/clipper setup constants. |
| `spinwin_choose_display_toggle` | part of `sub_00403C6E` / `sub_0040F520` | Reconstructs the fullscreen-to-windowed 24-bpp and windowed-to-fullscreen 16-bpp toggle requests. |
| `spinwin_plan_display_transition` | `sub_0040F520` | Reconstructs FMOD pause/resume, old-mode teardown, saved window origin, requested global writes, DirectDraw setup selection, the low-color fallback, exact-flag `ShowCursor` gating, and the final resource/input cleanup calls. |
| `spinwin_input_reset` | `sub_0040EED0` | Clears the 256-byte virtual-key state table at `0x008ECD74` and nine address-named transient DWORD globals. |
| `spinwin_translate_virtual_key` | `sub_0040EF10` | Reconstructs `GetKeyboardLayout(0)` → `GetKeyboardState` → `MapVirtualKeyExA(vk, 0, hkl)` → `ToAsciiEx`, including early-failure and WORD-to-byte filtering. | See [`SPINWIN_KEY_TRANSLATION.md`](../SPINWIN_KEY_TRANSLATION.md) for full API call and result details.
| `spinwin_text_input_setup` | `sub_0040EF80` | Stores the input buffer, maximum length, completion callback, maximum character and finish-on-mouse-move option; computes the existing NUL-terminated text length. | See [`SPINWIN_TEXT_INPUT_SETUP.md`](../SPINWIN_TEXT_INPUT_SETUP.md) for the five original parameters and the verified caller. |
| `spinwin_leaderboard` / `spinwin_name_entry_complete` | `sub_00402110` / `sub_004022C0` | Reconstructs five ten-entry leaderboards, descending score and ascending fortune-spin ordering, equal-value tie placement, stable name/score shifting, the name-entry callback, guard clearing, and the FMOD sound-play request. | See [SPINWIN_LEADERBOARD.md](../SPINWIN_LEADERBOARD.md) for the exact table layout and callback sequence. |
| `spinwin_build_leaderboard_display_plan` | Tail of `sub_00409A00` (`0x00409FB1`–`0x0040A083`) | Reconstructs all ten score/name draw rows, decimal score formatting, font-metric right alignment, 104 + 28×rank baselines, and the 0x008ED618 inserted-row blink gate. | See [SPINWIN_LEADERBOARD_DISPLAY.md](../SPINWIN_LEADERBOARD_DISPLAY.md) for the exact draw requests and phase rule. |
| `spinwin_highscore_mode_apply_action` / `spinwin_highscore_mode_description` | Mode-control blocks in `sub_00409A00` (`0x00409B8E`, `0x00409C04`, `0x00409CA4`, `0x00409D3F`) | Reconstructs the three-mode cycle/confirm path, Marathon and Fortune direct choices, five embedded descriptions, mode-transition state writes, and click/audio request counts. | See [SPINWIN_HIGHSCORE_MODE.md](../SPINWIN_HIGHSCORE_MODE.md) for hit rectangles, state rules, and guest string addresses. |
| `spinwin_highscore_navigation_step` | Start/resume/new-game/exit controls in `sub_00409A00` (`0x00409A8A`, `0x00409B2A`, `0x0040A09A`) | Reconstructs saved-session resume branches, alternate new-game marker clearing, Trial/Spin/Title label requests, sound ordering, exit-flag clearing, and common screen housekeeping. | See [SPINWIN_HIGHSCORE_NAVIGATION.md](../SPINWIN_HIGHSCORE_NAVIGATION.md) for hit rectangles, branch conditions, and guest call/string addresses. |
| `spinwin_highscore_sound_control_step` | Auxiliary control in `sub_00409A00` (`0x00409F44`–`0x00409FA9`), `sub_00401770`, and `sub_0040F350` | Reconstructs the 78×27 click region, stop/play ordering, 62 guarded sample frees followed by `FSOUND_Close`, and the NULL text-helper marker write. | See [SPINWIN_HIGHSCORE_SOUND_CONTROL.md](../SPINWIN_HIGHSCORE_SOUND_CONTROL.md) for the ordered sample slots and verified helper effects. |
| `spinwin_audio_init_guard_step` | `sub_00401080` and `sub_00401770` | Reconstructs the `0x004259D8` guard, FMOD 3.71 version gate, full five-argument memory-pool setup, `FSOUND_Init(44100, 64, 0)`, failure/success writes, 62 sample-load calls, and the non-resetting cleanup guard. | See [SPINWIN_AUDIO_INIT_GUARD.md](../SPINWIN_AUDIO_INIT_GUARD.md) for the direct references and both cleanup callers. |
| `spinwin_audio_sample_load_at` / `spinwin_audio_sample_load_count` | 62 `FSOUND_Sample_Load` calls in `sub_00401080` (`0x0040111D`–`0x0040174F`) | Catalogs all 62 exact filenames, call VAs, destination globals, `-2` unmanaged index, zero offset/length, and raw FMOD mode flags; tests the destination set against the cleanup list. | See [SPINWIN_AUDIO_SAMPLE_CATALOG.md](../SPINWIN_AUDIO_SAMPLE_CATALOG.md) for all mappings. |
| `spinwin_audio_play_one_shot` / `spinwin_audio_play_configured` / `spinwin_audio_stop_channel` / `spinwin_audio_set_sfx_master_volume` | `sub_00401000`, `sub_00401010`, `sub_00401020`, and `sub_00401070` | Reconstructs automatic-channel playback, paused/configured/unpaused PlaySoundEx, optional frequency/volume/pan setters, direct channel stopping, and the SFX master-volume global write. | See [SPINWIN_AUDIO_CHANNELS.md](../SPINWIN_AUDIO_CHANNELS.md) for channel ownership and volume call sites. |
| `spinwin_audio_lifecycle_plan` | Focus and display event branches in `sub_0040F660` and `sub_0040F520` | Reconstructs the `FSOUND_SetPaused(-1000, -1/0)` system-mixer pause/resume requests for `WM_KILLFOCUS`, `WM_ACTIVATEAPP`, and display-mode changes. | See [SPINWIN_AUDIO_LIFECYCLE.md](../SPINWIN_AUDIO_LIFECYCLE.md) for the distinction between `FSOUND_SYSTEMCHANNEL` and `FSOUND_ALL`, plus screen and channel lifetime paths. |
| `spinwin_audio_screen_dispatch_plan` / `spinwin_audio_trial_order_control_plan` / `spinwin_audio_trial_control_plan` | Screen dispatcher `sub_0040A600` and Trial callback `sub_00408020` | Reconstructs Title/Prices/Trial channel changes, Trial order-link text action, and the different Title-return versus FMOD-close branches. | See [SPINWIN_AUDIO_SCREEN_LIFECYCLE.md](../SPINWIN_AUDIO_SCREEN_LIFECYCLE.md) for the exact screen selector and callback conditions. |
| `spinwin_screen_resolve_name` / `spinwin_screen_entry_plan` / `spinwin_screen_loading_step_plan` / frame planners | `sub_00407E60`, `sub_0040A500`, `sub_0040A600`, `sub_00407F60`, `sub_0040A890`, and the callback tail of `sub_0040A910` | Reconstructs the five named screen selectors, unvalidated GameNN board-index arithmetic, nine GFX file/handle mappings, ordered entry resets and object requests, the separate Spin gate, the one-shot Loading/FMOD attempt marker, and both frame-dispatch phases. | See [SPINWIN_SCREEN_STATE_MACHINE.md](../SPINWIN_SCREEN_STATE_MACHINE.md) for the exact state mapping and documented limits.
| `spinwin_shared_screen_hover_step` | Shared preliminary block in `sub_0040A910` | Reconstructs the mode+65 sprite request, progress-to-X formula, draw-before-update ordering, root-object hover gate, two exact half-open pointer regions, and original 0.1 increment/hold/decrement behavior including x87 unordered branches. | See [SPINWIN_SCREEN_HOVER_ANIMATION.md](../SPINWIN_SCREEN_HOVER_ANIMATION.md) for the verified coordinates and state rules.
| `spinwin_sprite_draw_primary_surface_plan` | Ordinary surface branch of `sub_00413120` and `sub_0040E0E0` | Reconstructs signed frame-index validation, `resource + 0x40 + index * 0x28` lookup, primary-surface gate, x87 truncation, frame-anchor/global-origin position math, and the four unmodified rectangle words passed to the DirectDraw helper. | See [SPINWIN_SPRITE_DRAW.md](../SPINWIN_SPRITE_DRAW.md) for exact fields, formulas, and optional-path limits.
| `spinwin_input_update_step` | `sub_0040F000` | Reconstructs cursor polling/conversion, the normal 256-key state transition, text-entry Return/Escape/Backspace priority, buffer length and printable-byte filtering, and the callback requests. |
| `spinwin_release_registered_surfaces` | `sub_0040CB80` / `sub_0040DC60` | Releases each named resource object's two surface-record references across the 256-entry registry, preserving release order and clearing record/object fields. |
| `spinwin_pack_rgb_for_depth` | `sub_00410200` | Packs RGB into 15-bpp RGB555, 16-bpp RGB565, or 24/32-bpp `0xRRGGBB`, preserving the helper's fallback values. |
| `spinwin_mirror_rect_horizontal` | `sub_0040C5F0` | Mirrors 15/16-, 24-, or 32-bpp pixel rectangles one row at a time while respecting row stride. |
| `spinwin_build_magenta_transparency_mask` / `spinwin_build_image_resource_mask` | `sub_0040C9C0` | Builds 8/16/24-bpp one-byte magenta masks, allocates and attaches the common resource's `+0x24` buffer, derives the RGB565 key, and exposes a registry-refresh callback. |
| `spinwin_copy_rows_same_format` | same-depth branch of `sub_004102B0` | Copies active pixel bytes row-by-row using independent source/destination pitches and leaves row padding untouched. |
| `spinwin_convert_rgb24_to_15_or_16` | 24-bpp conversion branch of `sub_004102B0` | Converts RGB24 rows to 15-bpp RGB555 or 16-bpp RGB565 with independent source/destination pitches. |
| `spinwin_convert_surface_pixels` | `sub_004102B0` | Reconstructs the complete conversion dispatcher, including indexed and packed formats, same-depth row copy, and the option-controlled 24-to-15/16 error-diffusion path. |
| `spinwin_error_diffuse_rgb24_to_15_or_16` | `sub_00410890` / `sub_00410CB0` | Reconstructs 12.4 fixed-point scanline conversion, RGB555/RGB565 masks, the 5/16-3/16-5/16-3/16 error kernel, and alternating row direction. |
| `spinwin_measure_bitmap_text_width` | `sub_004121B0` | Measures NUL-terminated single-byte text using 0x28-byte glyph records and per-glyph advance widths. |
| `spinwin_visit_bitmap_glyph_draws` | `sub_00412200` | Emits callback draw requests with the glyph source rectangle, truncated destination position, and per-glyph pen advance. |
| `spinwin_visit_centered_bitmap_glyph_draws` | `sub_004122A0` | Measures text, subtracts signed half-width from center X, then emits glyph draw requests. |
| `spinwin_clip_blit_rect` | clipping portion of `sub_0040E0E0` | Clips destination rectangles to inclusive bounds and offsets the source rectangle to match. |
| `spinwin_direct_blit` | complete `sub_0040E0E0` | Composes inclusive viewport clipping, source-rectangle construction, the destination/source DirectDraw surface selection, BltFast arguments, busy retry, and deferred surface-loss request. |
| `spinwin_teardown_display_mode` / `spinwin_shutdown_directdraw` | `sub_0040D700` / `sub_0040DA70` | Reconstructs display-mode restoration, ordered surface and clipper cleanup, DirectDraw release, and the original asymmetric null-pointer gates. |
| `spinwin_directdraw_create_surface_adapter` | `sub_0040DBB0` COM call boundary | Pins DirectDraw this token, vtable offset +0x18, descriptor, output record field, null outer object, and HRESULT forwarding. |
| `spinwin_release_surface_pool` | `sub_0040DC80` / `sub_0040DC60` | Scans all 64 surface-pool entries, releases occupied records in order, and clears only the interface token and marker. |
| `spinwin_restore_surfaces` | `sub_0040DDE0` | Restores the two display-surface pointers and the marked surfaces in the 64-record pool, then clears the deferred restore flag. |
| `spinwin_sprite_render` | `sub_00413120` → `sub_0040E5E0` / `sub_0040E0E0` | Integrates frame/surface selection, anchor and scale math, direct versus wrap-aware dispatch, one-to-four source-preserving pieces, per-piece clipping, and BltFast result handling. |
| `spinwin_visit_clipped_bitmap_glyph_draws` | `sub_00412200` + `sub_0040E0E0` | Combines glyph placement with source-preserving clipping, forwarding only visible requests. |
| `spinwin_visit_clipped_centered_bitmap_glyph_draws` | `sub_004122A0` + `sub_0040E0E0` | Combines text centering, glyph placement, and viewport clipping. |
| `spinwin_execute_bltfast` / `spinwin_bltfast_glyph_draw_callback` | call/result portion of `sub_0040E0E0` | Calls a host BltFast adapter with the original `DDBLTFAST_SRCCOLORKEY` flag, retries busy results, requests deferred restoration on surface loss, and returns `-1` on success. |
| `spinwin_lock_surface_rect` / `spinwin_get_surface_pitch_pixels` / `spinwin_unlock_surface` / `spinwin_set_source_color_key` | `sub_0040DCB0` / `sub_0040DD50` / `sub_0040DD30` / `sub_0040DDA0` | Reconstructs rectangular Lock with busy retry, descriptor lpSurface return, pitch in pixels, Unlock(NULL), and source color-key setup. |
| `spinwin_upload_resource_surfaces` | `sub_0040C790` | Reconstructs both full-surface Lock/convert/Unlock paths, source/destination pitch arguments, the +0x18 conversion option, and flagged auxiliary-rectangle mirroring on the secondary surface. |
| `spinwin_upload_registered_resources` | `sub_0040C8E0` | Scans the 256-entry named-resource registry in order and invokes the upload coordinator only for objects with a non-null +0x1C primary surface. |
| `spinwin_dispatch_image_loader` / `spinwin_load_image_resource_data` / `spinwin_image_resource_load_callback` | `sub_0040C490` | Connects BMP → ILBM → GFX probes to the real readable decoders and ownership adapters; preserves registry metadata and exposes a file-backend callback compatible with the resource registry. |
| `spinwin_memory_stream_*` | `sub_0040FC50` / `sub_0040FF30` / `sub_0040FEF0` / `sub_0040FE90` / `sub_004101xx` | Reconstructs the memory-stream sentinel path, little/big-endian numeric reads, raw DWORD reads, byte-block copies, and cursor skips with host bounds checks. |
| `spinwin_settings_decode` / `spinwin_settings_encode` | `sub_00401A60` / `sub_00401CA0` | Reconstructs the headerless `settings.bin` field order, little-endian words and floats, 50 NUL-terminated leaderboard names/score pairs, and bounded 12-byte in-memory name slots while retaining unknown fields by address. |
| `spinwin_prize_selection_for_sector` | Final sector lookup and jump table at `0x00402D42` / `0x00402DCB` | Reconstructs all five reversed 28-sector result tables and maps each of the 16 result codes to its `GameNN` resource plus the exact conditional write to the transient selector at `0x008EA734`. |
| `spinwin_activity_catalog` / `spinwin_activity_find` | UI-object setup registration and callbacks `0x00404C90`–`0x004075A0` | Catalogs all twelve `GameNN` resource callback addresses, the exact embedded instruction strings where present, analysis labels, callback categories, and whether each resource is selected by the wheel's 16-way dispatch. It describes callbacks; it does not implement their game mechanics. |
| `spinwin_quiz_questions` / `spinwin_quiz_select_index` / `spinwin_quiz_build_answer_order` / `spinwin_quiz_resolve_answer` | Game05 callback `0x00406180` | Contains all 62 original Question Quiz records and reconstructs question selection, 32 answer-order swaps, click-position-to-source-slot mapping, source-slot-0 correctness, result phases 1.0/2.0, and the 2,000-credit correct-answer award. Text rendering, hit-testing, sound and object scheduling remain separate. |
| `spinwin_four_spades_build_board` / `spinwin_four_spades_init_game` / `spinwin_four_spades_pick` / `spinwin_four_spades_update` | Game08 callback `0x00406F20` | Reconstructs the 4×4 board and all eight spade lines, player-picked cell states, the four-spade trigger, and the one-remaining-button-per-update sequence that awards 150 credits per unlit cell. Hit-testing, rendering, and sound remain separate. |
| `spinwin_matching_doors_init` / `spinwin_matching_doors_pick` / `spinwin_matching_doors_resolve_pair` / `spinwin_matching_doors_select_option` / `spinwin_matching_doors_update_option` | Game12 callback `0x004075A0` | Reconstructs the 16-value pair deck, 128 independent swaps, mode-specific value-13 pair, match/mismatch state transitions, value-2 +2-spin outcome, and the three-option spin/credit reward timer. Hit-testing, animation, and audio remain separate. |
| `spinwin_spin_reward_step` | Game09 callback `0x00407270` | Reconstructs selector values 0/1/2, the exact +1/+2/−1 counter writes, the `0x008EAD34` negative clamp, object `+0x7C` selector copy, and event-1 progress-400 completion marker. Display helpers remain separate. |
| `spinwin_bonus_prize_pick_step` | Game10 callback `0x00407370` | Reconstructs selector values 0–3, exact +100/+250/+500/+750 additions to `0x008EAC4C`, object `+0x7C` selector copy, selector-specific UI refresh-source globals, original credit-text addresses, and the event-1 progress-500 label request. |
| `spinwin_double_prize_step` | Game11 callback `0x00407480` | Reconstructs the persistent 2× ownership flag, first-time award message, already-owned message, unconditional `0x008EAD38` marker write, positive-only decrement of Fortune spin count `0x008EAD34`, and event-1 progress-400 label request. |
| `spinwin_double_prize_timer_step` | Multiplier countdown slice of `sub_004043A0` | Reconstructs the active gate, delay countdown, positive `0x008EA7A8` timer, 64-step `0x008EA7C0` flag phase, and the one-time unsigned doubling of `0x008EAD08` at countdown 320. Other animation branches remain outside the extraction. |
| `spinwin_double_prize_animation_init` / `spinwin_double_prize_animation_step` | Initialization `sub_00404370` and full callback `sub_004043A0` | Reconstructs entry gates, embedded multiplier timer, frame milestones, counting/no-credit messages, three-pass pending-credit payout, `sub_0040B690` context-gated extra payout, final handle refresh, and Spin-label delay. UI/object helpers are returned as requests. |
| `spinwin_double_prize_frame_callback_step` | Frame callback `sub_004045C0` and progress timer `sub_00402810` | Reconstructs event 0 object-field clearing and event 1 animation/progress ordering; calls `spinwin_measure_bitmap_text_width` directly with the original text/font inputs, glyph base `0x57`, and zero spacing. The separate event-2 planner is listed below. |
| `spinwin_double_prize_result_qualifies_as_record` / `spinwin_double_prize_resolve_special_control` / `spinwin_double_prize_popup_open_request` / `spinwin_double_prize_popup_callback_step` | Helper `sub_004020B0`, fourth event-2 control, and popup callbacks `sub_00403DF0` / `sub_00403FC0` | Reconstructs the mode 0–3 strictly-higher / mode 4 strictly-lower ten-score check, status and input-reset branches, three distinct popup creation descriptors, notice-panel dismissal, title-row hover/close, three row actions, four-object cleanup, and conditional `Prices` / `Title` message requests. It returns action/global-write requests; it does not free guest memory or invoke guest callbacks. |
| `spinwin_info_panel_control_rect` / `spinwin_info_panel_hit_test` / `spinwin_info_panel_callback_step` | Glyph-0x46 info-panel callback `sub_004038D0` | Reconstructs five hit regions, exact origins for the base/close/display/accept glyphs, close/accept and outside/Escape dismissal, both volume sliders, the BITSPIXEL-gated display-depth toggle, slider marker positions, progress reset, and FMOD playback/volume requests. It returns requests and does not play audio, switch display modes, or mutate guest memory. |
| `spinwin_double_prize_transition_render` | Shared transition renderer `sub_004035E0` | Reconstructs x87 progress normalization, sine easing, truncated scaled dimensions, centering, and six ordered colored outline requests. Each outline becomes four one-pixel color-fill edges; clipping and DirectDraw execution remain separate. |
| `spinwin_double_prize_frame_render_plan` | Deterministic rendering path in event 2 of `sub_004045C0` | Reconstructs the background blit request, variant glyph layers, 28-glyph rotating ring, ticker, badge, mode marker, four menu hit regions, status labels, and balance text. It resolves the fourth-control decision and emits structured popup-creation requests for menu buttons 1 and 2, including already-open suppression; DirectDraw and host-side action execution remain separate. |
| `spinwin_cherry_triple_init_strip` / `spinwin_cherry_triple_shuffle` / `spinwin_cherry_triple_get_symbol` / `spinwin_cherry_triple_evaluate_payout` | Game06 callback `0x004064A0` | Reconstructs the 30-symbol 10×3 strip, the original 128 same-reel row-pair swaps, and the complete 3-symbol payout table (2,500 / 1,500 / 1,000 / 500 / 0 credits). Reel animation and UI/audio effects remain separate. |
| `spinwin_dice_start_speed` / `spinwin_dice_step` / `spinwin_dice_face_award` | Game07 callback `0x00406BA0` | Reconstructs three independently started die phases, speed initialization, 6-unit phase wrap, 0.995 slowdown, strict-positive `<0.01` stop condition, face conversion, and weighted 100×face×die-index reward. It does not implement UI hit testing, drawing, or sound. |
| `spinwin_bonus_ladder_init` / `spinwin_bonus_ladder_advance_frame` / `spinwin_bonus_ladder_is_lamp_green` / `spinwin_bonus_ladder_click` | Game01 callback `0x00404C90` | Reconstructs the 0.99 initial lamp phase, 0.004 base phase step, phase wrapping, strict green-window test, five rung awards (100/250/500/750/1,500), and faster phase stepping after each successful rung. Three PE data constants remain explicit inputs. |
| `spinwin_golden_star_init` / `spinwin_golden_star_pick` / `spinwin_golden_star_update` | Game02 callback `0x00404F80` | Reconstructs random target indexing, the separate player-picked and post-win reveal arrays, wrong/correct picks, and one 100-credit award per remaining covered door. The PE scale constant at `0x0041D2D8` remains an explicit input. |
| `spinwin_scratch_cards_init` / `spinwin_scratch_cards_reveal` / `spinwin_scratch_cards_update` / `spinwin_scratch_cards_prize_for_value` | Game03 callback `0x00405290` | Reconstructs the 16-card value deck, four initial overrides, 128 random pair swaps, permanent scratch/reveal state, ascending-index matching, all five 10/250/1,250/2,500/5,000-credit prizes, and the 150/381 result-update milestones. Rendering and scratch animation remain separate. |
| `spinwin_horse_race_init` / `spinwin_horse_race_select` / `spinwin_horse_race_step` / `spinwin_horse_race_award_for_place` | Game04 callback `0x00405930` | Reconstructs the four-horse clocks, progress-before-speed-update order, random speed walk and clamps, lower-progress correction, global all-horse slowdown above +100, finish order, and 4,000/750/250/0-credit place awards. Race drawing, selection hit testing, and audio remain separate. |
| `spinwin_wheel_compute_advance` / `spinwin_wheel_compute_interpolation_offset` / `spinwin_wheel_step_progress` / `spinwin_wheel_finish_spin` / `spinwin_wheel_update_oscillator` | Numeric core of `sub_004029B0` | Reconstructs the truncated oscillator-to-step mapping, 28→29 exception, sine easing, 0.001 progress, modulo-28 final sector, and 0..140 oscillator bounce. It does not reproduce UI/audio/prize-dispatch state transitions. |
| `spinwin_win32_file_open_options_for_read` / `spinwin_win32_file_read_all` / `spinwin_win32_file_backend_bind` | `sub_0041648C` / `sub_0041A756` / `sub_00417972` / `sub_00418052` / `sub_004162A1` | Reconstructs the image stream's read-mode CreateFileA access, sharing, creation, attributes, and inheritable SECURITY_ATTRIBUTES, then adapts the confirmed Win32 file APIs to the whole-file decoder callback. |
| `spinwin_probe_gfx` / `spinwin_load_gfx_chunks` | `sub_0040BEB0` / partial `sub_0040BF10` | Parses the little-endian GFX chunk stream, retaining raw INFO plus observed width, height, source bpp, +0x2C metadata, palette-bank count, and the consumed/skipped DWORDs; also collects IMGE, CMAP, and ten-DWORD CTBL records. |
| `spinwin_gfx_expand_indexed_rects` | 8-bpp expansion loop in `sub_0040BF10` | Expands CTBL-described rectangles from indexed bytes to RGB24; CTBL record i selects CMAP bank i, and pixels outside rectangles remain zero-filled. |
| `spinwin_load_gfx_image` | finalization branches in `sub_0040BF10` | Reconstructs 8-bpp CTBL/CMAP expansion to RGB24 and the non-8-bpp raw-IMGE pass-through path, including source bit depth, rounded-up bytes per pixel, palette-count gate, and ownership-safe cleanup. |
| `spinwin_image_resource_destroy` | `sub_0040C400` / `sub_0040DC60` | Frees the common image resource's owned buffers, releases both optional DirectDraw surface interfaces through a host callback, clears each surface record, and zeroes the resource fields. |
| `spinwin_destroy_image_resource_registry` | `sub_0040CB20` | Walks all 256 named-resource slots in order, performs member cleanup, frees each outer resource allocation, and clears the slot. |
| `spinwin_begin_image_resource_refresh` / `spinwin_finish_image_resource_refresh` | `sub_0040CBD0` / `sub_0040CC00` | Marks all current resources stale, retains entries touched during the refresh, removes untouched entries, reloads retained resources missing pixels, releases survivor surfaces when a removed resource had a primary surface, then optionally recreates surfaces and builds missing transparency masks. |
| `spinwin_find_image_resource_by_name` / `spinwin_register_image_resource` | `sub_0040C3B0` / `sub_0040C510` | Searches the 256-entry name registry, updates an existing object's pixel-conversion option at +0x18, or allocates and registers a new named object before loading it; an active refresh clears the touched object's +0x14 stale mark and defers new-entry loading until refresh finish. |
| `spinwin_image_resource_take_bmp` / `take_ilbm` / `take_gfx` | `sub_0040B9F0` / `sub_0040BBB0` / `sub_0040BF10` | Transfers each standalone decoder's owned pixel/palette/auxiliary data into the common logical resource fields, preserving ILBM plane depth and GFX raw-depth buffer aliasing. |

| `spinwin_probe_bmp24` / `spinwin_load_bmp24` | `sub_0040B950` / `sub_0040B9F0` | Reconstructs the BM + 24-bpp probe and fixed 54-byte BMP read path, producing top-down RGB24 while preserving the original ignored pixel offset and unhandled row-padding behavior. |

| `spinwin_probe_ilbm` / `spinwin_load_ilbm` | `sub_0040BB30` / `sub_0040BBB0` | Reconstructs big-endian FORM/ILBM probing, BMHD/CMAP/BODY chunk collection, even-byte chunk alignment, the observed ByteRun-style decompressor, and 1..8-plane planar-to-indexed conversion. |
| `spinwin_ensure_resource_surfaces` | `sub_0040C910` / `sub_004110D0` | Creates missing primary and optional secondary surfaces, computes the magenta source key, converts 16-bpp keys through the one-pixel dispatcher path, and calls the upload coordinator. |
| `spinwin_create_offscreen_surface` | `sub_0040DBB0` | Scans the 64-entry record pool, builds the 0x6C-byte DDSURFACEDESC for an off-screen surface, calls a CreateSurface adapter, and stores the returned interface/metadata on success. |

## Build the small local test

From this directory:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_interaction.c test_spinwin_interaction.c \
  -o test_spinwin_interaction
./test_spinwin_interaction

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_interaction.c spinwin_win32_input.c test_spinwin_win32_input.c \
  -o test_spinwin_win32_input
./test_spinwin_win32_input
```

The image-resource cleanup test checks member-free and surface-release ordering, callback requirements, surface-record clearing, and complete resource zeroing. The named-resource registry test checks ascending lookup, name duplication, existing-object reuse, refresh marking and touched-object retention, new resources created during refresh, stale-entry removal, pixel reloads, all-survivor surface release, optional surface/mask post-passes, callback preflight, and a full 256-entry registry. The tests cover overlapping-object priority, half-open rectangle edges, key-state transitions, key-press gating, clip-bound clamping, the Escape action condition, left/right button state, mouse-capture reference counting, the 14/15/32-bpp display-path cases, the display-toggle direction / low-color suppression cases, release ordering / record clearing across the 256-entry resource registry, RGB packing, horizontal mirroring at supported pixel depths, 8/16/24-bpp magenta-mask generation, common-resource mask allocation/reuse and callback no-op cases, same-format pitch-aware row copying, the full surface-conversion matrix, serpentine RGB24-to-15/16 error diffusion, bitmap-font metrics with signed characters and letter spacing, glyph draw placement / advance requests, centered-text placement, source-preserving DirectDraw rectangle clipping, the combined clipped text pipeline, BltFast argument packing, source-colour-key flag propagation, busy retries, deferred surface-restore requests, and the original `-1` success convention. Surface-access tests cover Lock RECT construction and busy retries, descriptor lpSurface, pitch-in-pixels calculation, Unlock(NULL), and source colour-key arguments. Surface-upload tests cover the primary and secondary Lock/convert/Unlock paths, continuation after a primary Lock failure, auxiliary flag filtering, horizontal mirroring, row padding, and unmapped guest addresses. The image-loader test checks BMP/ILBM/GFX priority, selected-loader return propagation, no fallback after a failed load, and error-before-cleanup order. The BMP test checks signature/depth probing, BGR-to-RGB channel order, bottom-up-to-top-down row order, fixed pixel offset, ignored row padding, and safe handling of truncated/invalid dimensions. The ILBM test checks big-endian FORM/chunk parsing, odd-sized unknown-chunk padding, BMHD/CMAP/BODY handling, raw planar conversion, ByteRun-style literal/repeat runs, and malformed/truncated input. The GFX chunk-parser test checks the little-endian magic and chunk IDs, fixed-size INFO/CMAP payloads, image extraction, unknown-chunk skipping, repeated palette banks, CTBL record parsing, end-marker handling, and invalid lengths. The GFX rectangle-expansion test checks RGB channel lookup through CTBL-order CMAP banks, zero-filled pixels outside rectangles, bounds handling, and that a skipped non-positive CTBL record still consumes its palette-bank index. The registry test checks ascending traversal across all 256 slots, skips null and secondary-only entries, and verifies the per-resource upload call sequence. The surface-create test stubs the one-pixel converter, DirectDraw call, and upload coordinator to check conversion dimensions/pitches, primary-present early return, secondary-surface condition, color-key arguments, continuation after primary-creation failure, and composition with the real 64-slot pool helper. The surface-pool test checks the descriptor size/flags/caps, first-free-slot order, stored pitch metadata, CreateSurface failure, and full-pool behavior. The common-resource adapter test covers BMP pixel ownership transfer, ILBM chunky-index and heap-palette transfer, GFX RGB24 transfer with temporary indexed-source cleanup, GFX raw-depth alias transfer, and failure-without-mutation behavior. The integrated image-resource dispatch test checks BMP decoding into a registered resource, file-backend read/release, selected-but-failed no-fallback behavior, and unknown formats. The Win32 file-backend test checks the recovered read-mode CreateFileA preset and option forwarding, size query and rewind, partial ReadFile loops, CloseHandle cleanup, and open/read/close failures. The settings-file test checks the exact fixed field order, little-endian bytes, float round trips, all 50 string/score records, exact encoded-size accounting, signed/raw field preservation, short-input rejection without output mutation, and name/buffer bounds. The prize-dispatch test checks all 140 mode/sector entries, all 16 resource mappings, selector-preserve versus selector-write cases, and invalid mode/sector inputs. The activity-catalog test checks all twelve resource/callback pairs, descriptive metadata, direct-wheel-selection flags, and bounds-safe GameNN lookup. The quiz-data test checks all 62 record addresses and string bounds, empty answer slots, random question-index bounds, the 32-pair answer permutation, all six answer permutations at each clicked display position, 2,000/0 payout outcomes, and invalid-order handling. The Four Spades test checks each of the eight possible hidden-spade rows/columns, exactly four spade cells, reserved tile values, and invalid random values. The Cherry Triple test checks the original 30-symbol strip, deterministic same-reel swaps, preservation of two copies of each symbol per reel, all 125 symbol-triple payout combinations, and bounds/input errors. The Dice Game test checks random starting speed, phase wrapping and damping, strict-positive stop threshold, face mapping, weighted per-die payouts, and the 3,600-credit maximum. The Horse Race test checks lane and finish-order initialization, selection gating, progress-before-speed-update order, the random speed walk and clamp, the -50 current-horse correction, the +100 global slowdown of all four horses, finish threshold and tie order, 4,000/750/250/0 place awards, and invalid inputs. The wheel-math test checks x87-style truncation toward zero, divide-by-five step calculation and the 28→29 special case, easing at start/mid/end, progress completion, final sector wrapping, and both oscillator endpoints. They validate these isolated reconstructions only; they do not verify equivalence of the entire game or Android runtime.

Build the integrated image-resource dispatch test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_bmp.c spinwin_ilbm.c spinwin_gfx.c \
  spinwin_gfx_expand.c spinwin_gfx_image.c \
  spinwin_image_loader.c spinwin_image_resource.c \
  spinwin_image_resource_loaders.c \
  spinwin_image_resource_dispatch.c \
  test_spinwin_image_resource_dispatch.c \
  -o test_spinwin_image_resource_dispatch
./test_spinwin_image_resource_dispatch
~~~

Build the display-plan test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_display_plan.c test_spinwin_display_plan.c \
  -o test_spinwin_display_plan
./test_spinwin_display_plan
~~~

Build the display-transition test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_display_transition.c test_spinwin_display_transition.c \
  -o test_spinwin_display_transition
./test_spinwin_display_transition
~~~


Build the resource-surface cleanup test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_resource_surfaces.c test_spinwin_resource_surfaces.c \
  -o test_spinwin_resource_surfaces
./test_spinwin_resource_surfaces
~~~


Build the pixel-operation test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_pixel_ops.c test_spinwin_pixel_ops.c \
  -o test_spinwin_pixel_ops
./test_spinwin_pixel_ops
~~~

Build the common image-resource mask adapter test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_pixel_ops.c spinwin_image_resource_mask.c \
  test_spinwin_image_resource_mask.c \
  -o test_spinwin_image_resource_mask
./test_spinwin_image_resource_mask
~~~

Build the RGB24-to-15/16 conversion test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_pixel_ops.c spinwin_rgb24_convert.c test_spinwin_rgb24_convert.c \
  -o test_spinwin_rgb24_convert
./test_spinwin_rgb24_convert
~~~

Build the complete surface-conversion dispatcher test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_convert.c spinwin_copy_rows.c spinwin_error_diffusion.c \
  test_spinwin_surface_convert.c -o test_spinwin_surface_convert
./test_spinwin_surface_convert
~~~

Build the standalone error-diffusion test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_error_diffusion.c test_spinwin_error_diffusion.c \
  -o test_spinwin_error_diffusion
./test_spinwin_error_diffusion
~~~

Build the same-format row-copy test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_copy_rows.c test_spinwin_copy_rows.c \
  -o test_spinwin_copy_rows
./test_spinwin_copy_rows
~~~

Build the bitmap-font text-metrics test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_metrics.c test_spinwin_text_metrics.c \
  -o test_spinwin_text_metrics
./test_spinwin_text_metrics
~~~


Build the BltFast clipping test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_blit_clip.c test_spinwin_blit_clip.c \
  -o test_spinwin_blit_clip
./test_spinwin_blit_clip
~~~

Build the bitmap-font glyph-drawing test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_draw.c test_spinwin_text_draw.c \
  -o test_spinwin_text_draw
./test_spinwin_text_draw
~~~


Build the combined centered-and-clipped text-pipeline test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_blit_clip.c spinwin_text_metrics.c spinwin_text_draw.c \
  spinwin_text_pipeline.c test_spinwin_text_pipeline.c \
  -o test_spinwin_text_pipeline
./test_spinwin_text_pipeline
~~~

Build the BltFast execution-adapter test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_bltfast.c test_spinwin_bltfast.c -o test_spinwin_bltfast
./test_spinwin_bltfast
~~~

Build the DirectDraw surface-access wrapper test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_access.c test_spinwin_surface_access.c \
  -o test_spinwin_surface_access
./test_spinwin_surface_access
~~~

Build the higher-level surface-upload test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_access.c spinwin_surface_convert.c spinwin_copy_rows.c \
  spinwin_error_diffusion.c spinwin_pixel_ops.c spinwin_surface_upload.c \
  test_spinwin_surface_upload.c -o test_spinwin_surface_upload
./test_spinwin_surface_upload
~~~

Build the registry-wide upload-dispatch test from this directory. This test stubs the per-resource upload function so it can verify the 256-slot scan and eligibility rule independently:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_registry.c test_spinwin_surface_registry.c \
  -o test_spinwin_surface_registry
./test_spinwin_surface_registry
~~~

Build the Win32 file-backend adapter test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_win32_file_backend.c test_spinwin_win32_file_backend.c \
  -o test_spinwin_win32_file_backend
./test_spinwin_win32_file_backend
~~~
Build the in-memory stream test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_memory_stream.c test_spinwin_memory_stream.c \
  -o test_spinwin_memory_stream
./test_spinwin_memory_stream
~~~

Build the settings-file codec test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_settings_file.c test_spinwin_settings_file.c \
  -o test_spinwin_settings_file
./test_spinwin_settings_file
~~~

Build the prize-dispatch test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_prize_dispatch.c test_spinwin_prize_dispatch.c \
  -o test_spinwin_prize_dispatch
./test_spinwin_prize_dispatch
~~~

Build the activity-catalog test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_activity_catalog.c test_spinwin_activity_catalog.c \
  -o test_spinwin_activity_catalog
./test_spinwin_activity_catalog
~~~

The Question Quiz, Game04 Horse Race, bitmap-font text-metrics, and 2× Prize callback/render/control source/tests are covered by [the `decomp` manual-C Actions workflow](../../.github/workflows/manual-c-tests.yml). It compiles and runs each test program with strict C11 whenever a covered module's source/header/test changes on `decomp`, or when manually dispatched.

Build the Question Quiz data test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_quiz_data.c test_spinwin_quiz_data.c -lm \
  -o test_spinwin_quiz_data
./test_spinwin_quiz_data
~~~

Build the Four Spades board, interaction, and reward test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_four_spades.c test_spinwin_four_spades.c -lm \
  -o test_spinwin_four_spades
./test_spinwin_four_spades
~~~

Build the Game12 Matching Doors test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_matching_doors.c test_spinwin_matching_doors.c -lm \
  -o test_spinwin_matching_doors
./test_spinwin_matching_doors
~~~

Build the Game09 Spin Reward test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_spin_reward.c test_spinwin_spin_reward.c \
  -o test_spinwin_spin_reward
./test_spinwin_spin_reward
~~~

Build the Game10 Bonus Prize Pick test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_bonus_prize_pick.c test_spinwin_bonus_prize_pick.c \
  -o test_spinwin_bonus_prize_pick
./test_spinwin_bonus_prize_pick
~~~

Build the Game11 2× Prize Multiplier test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_double_prize.c test_spinwin_double_prize.c \
  -o test_spinwin_double_prize
./test_spinwin_double_prize
~~~

Build the 2× Prize multiplier countdown test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_double_prize_timer.c test_spinwin_double_prize_timer.c \
  -o test_spinwin_double_prize_timer
./test_spinwin_double_prize_timer
~~~

Build the full 2× Prize animation and payout test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_double_prize_timer.c spinwin_double_prize_animation.c \
  test_spinwin_double_prize_animation.c \
  -o test_spinwin_double_prize_animation
./test_spinwin_double_prize_animation
~~~

Build the 2× Prize frame callback test, including its direct bitmap-font width calculation:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_double_prize_timer.c spinwin_double_prize_animation.c \
  spinwin_text_metrics.c spinwin_double_prize_frame_callback.c \
  test_spinwin_double_prize_frame_callback.c \
  -o test_spinwin_double_prize_frame_callback
./test_spinwin_double_prize_frame_callback
~~~

Build the 2× Prize fourth-control, popup open/close, and title-row action test:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_double_prize_control.c test_spinwin_double_prize_control.c \
  -o test_spinwin_double_prize_control
./test_spinwin_double_prize_control
~~~

Build the 2× Prize event-2 frame-render planner test:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_double_prize_control.c spinwin_text_metrics.c \
  spinwin_double_prize_frame_render.c \
  test_spinwin_double_prize_frame_render.c -lm \
  -o test_spinwin_double_prize_frame_render
./test_spinwin_double_prize_frame_render
~~~

Build the Cherry Triple strip/shuffle test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_cherry_triple.c test_spinwin_cherry_triple.c -lm \
  -o test_spinwin_cherry_triple
./test_spinwin_cherry_triple
~~~

Build the Dice Game roll/reward test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_dice_game.c test_spinwin_dice_game.c -lm \
  -o test_spinwin_dice_game
./test_spinwin_dice_game
~~~

Build the Game02 Golden Star test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_golden_star.c test_spinwin_golden_star.c \
  -o test_spinwin_golden_star
./test_spinwin_golden_star
~~~

Build the Game04 Horse Race test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_horse_race.c test_spinwin_horse_race.c -lm \
  -o test_spinwin_horse_race
./test_spinwin_horse_race
~~~

Build the wheel-spin math test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_wheel_math.c test_spinwin_wheel_math.c -lm \
  -o test_spinwin_wheel_math
./test_spinwin_wheel_math
~~~

Build the image-loader dispatch test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_loader.c test_spinwin_image_loader.c \
  -o test_spinwin_image_loader
./test_spinwin_image_loader
~~~

Build the standalone BMP probe/loader test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_bmp.c test_spinwin_bmp.c \
  -o test_spinwin_bmp
./test_spinwin_bmp
~~~



Build the standalone ILBM probe/loader test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_ilbm.c test_spinwin_ilbm.c \
  -o test_spinwin_ilbm
./test_spinwin_ilbm
~~~

Build the partial GFX chunk-parser test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_gfx.c test_spinwin_gfx.c \
  -o test_spinwin_gfx
./test_spinwin_gfx
~~~


Build the GFX indexed-rectangle expansion test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_gfx_expand.c test_spinwin_gfx_expand.c \
  -o test_spinwin_gfx_expand
./test_spinwin_gfx_expand
~~~

Build the combined GFX 8-bpp loader test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_gfx.c spinwin_gfx_expand.c spinwin_gfx_image.c \
  test_spinwin_gfx_image.c -o test_spinwin_gfx_image
./test_spinwin_gfx_image
~~~

Build the common image-resource cleanup test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_resource.c test_spinwin_image_resource.c \
  -o test_spinwin_image_resource
./test_spinwin_image_resource
~~~

Build the named image-resource lookup/registration and mark-and-sweep refresh test:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_resource.c spinwin_image_resource_registry.c \
  test_spinwin_image_resource_registration.c \
  -o test_spinwin_image_resource_registration
./test_spinwin_image_resource_registration
~~~

Build the 256-slot common image-resource registry-cleanup test:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_resource.c spinwin_image_resource_registry.c \
  test_spinwin_image_resource_registry.c \
  -o test_spinwin_image_resource_registry
./test_spinwin_image_resource_registry
~~~

Build the common image-resource format-adapter test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_resource.c spinwin_image_resource_loaders.c \
  spinwin_bmp.c spinwin_ilbm.c spinwin_gfx.c spinwin_gfx_expand.c \
  spinwin_gfx_image.c test_spinwin_image_resource_loaders.c \
  -o test_spinwin_image_resource_loaders
./test_spinwin_image_resource_loaders
~~~

Build the resource surface-creation test from this directory. It uses the real surface-access and RGB packing helpers, with stubs at the lower-level pixel-conversion and surface-upload boundaries:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_create.c spinwin_surface_pool.c spinwin_surface_access.c \
  spinwin_pixel_ops.c test_spinwin_surface_create.c \
  -o test_spinwin_surface_create
./test_spinwin_surface_create
~~~

Build the 64-slot surface-pool test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_pool.c test_spinwin_surface_pool.c \
  -o test_spinwin_surface_pool
./test_spinwin_surface_pool
~~~

## Important limits

- The image-resource type is a logical host-side field map, not a packed 0x48-byte guest-memory overlay. Unnamed guest fields remain opaque. The object type used by the hit-test is inferred only through the fields read by that routine.
- The functions take normal host pointers and arrays. They do not directly dereference guest virtual addresses or replace the runtime memory model.
- The code uses widened arithmetic for rectangle edges to avoid C signed-overflow undefined behavior. The original x86 code wraps 32-bit arithmetic; the two should be compared with normal in-game dimensions before integrating.
- `SpinWinClipBounds` preserves values that the original function does not overwrite when given negative inputs.


## Double Prize popup hit testing

The `spinwin_double_prize_popup_hit_test` module computes the glyph-0x51 notice and glyph-0x47 title-row close-box and row hover/click flags from cursor coordinates, the active-object pointer check, and the original input gates. `spinwin_double_prize_popup_callback_step_from_hit_test` feeds those derived flags into the existing callback state model. It does not read guest memory or execute frees/global writes itself.

Build and run this test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_double_prize_control.c spinwin_double_prize_popup_hit_test.c test_spinwin_double_prize_popup_hit_test.c -o test_spinwin_double_prize_popup_hit_test
./test_spinwin_double_prize_popup_hit_test
~~~


## Double Prize popup close helper

`spinwin_double_prize_popup_begin_close` reconstructs `sub_00403830`: it checks both pointers and requires a nonnegative animation progress, calls `sub_00401010` (the `FSOUND_PlaySound(-1, sample)` wrapper) with the sample handle at global `0x008EA5D4` (`Audio/Scratch.ogg`), and writes the close sentinel `-0.01f`. This plays the close sound; it does not release/free the sample or popup object and does not clear the audio global. The glyph-0x46 info panel uses progress offset `+0x40`; the glyph-0x51 notice panel and glyph-0x47 title-row panel use `+0x38`.

Build and run this test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_double_prize_popup_close.c test_spinwin_double_prize_popup_close.c -o test_spinwin_double_prize_popup_close
./test_spinwin_double_prize_popup_close
~~~

 
## Double Prize glyph-0x46 info panel

`spinwin_info_panel_callback_step` reconstructs the input and drawing requests in `sub_004038D0` for the static object at `0x008EAD88`. Its close-animation progress is object `+0x40`. The panel is drawn with base glyph `0x46`; its close region uses glyph `0x50` on hover and `0x4F` otherwise.

The five object-relative, half-open hit regions (left/top included, right/bottom excluded) are:

| Control | Rectangle `(x,y,w,h)` |
|---|---:|
| Close | `(280,12,18,17)` |
| SFX volume slider | `(120,45,169,16)` |
| Music volume slider | `(120,80,169,16)` |
| Display-depth toggle | `(120,110,19,19)` |
| Accept/close | `(102,139,93,20)` |

All five hit tests require this object to equal `0x008EC48C`. While a slider is held, cursor X is normalized against the local 155-pixel track and clamped to 0..1; the callback writes the result to `0x0041F5B4` (slider A) or `0x0041F5B8` (slider B). It truncates the normalized fraction multiplied by 255 for the FMOD volume request. Slider A calls the `FSOUND_SetSFXMasterVolume` import and mirrors the value at `0x0041F070`; releasing that slider plays the sample handle stored at `0x008EA5E4`. Slider B calls `FSOUND_SetVolume` for both handles stored at `0x008EAC54` and `0x008EACD4`. The two glyph-`0x49` marker positions are calculated after the input updates, from the next stored fractions.

The square toggle calls `GetDC(NULL)` and `GetDeviceCaps(hdc, 12)` (`BITSPIXEL`). It only proceeds when the signed return value is greater than 15. If `0x008ED55C` is nonzero it requests `sub_0040F520(24, 0)`; otherwise it requests `sub_0040F520(16, -1)`. Glyph `0x48` is drawn while that mode flag is nonzero.

When object field `+0x08` is nonzero, `sub_00403810` plays the sample at `0x008EA5DC` and writes zero to progress `+0x40`. The accept control plays the sample at `0x008EA5B0` before requesting `sub_00403830`. The close control, outside-panel press edge, and Escape also request the close starter, which plays the close sample at `0x008EA5D4` and writes `-0.01f`. All four sound calls are `FSOUND_PlaySound(-1, sample)`; they are playback requests, not frees.

The extraction returns drawing, volume, sound, and display-mode requests only. It does not call FMOD, mutate the guest state, render the panel, or switch display modes. Build and run its strict-C11 tests from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_info_panel.c test_spinwin_info_panel.c -o test_spinwin_info_panel
./test_spinwin_info_panel
~~~



## Double Prize popup transition renderer

`spinwin_double_prize_transition_render` reconstructs `sub_004035E0`, shared by the glyph-0x46 info, glyph-0x51 notice, and glyph-0x47 title-row popups. The caller supplies the object's rectangle and its class-specific progress value (`+0x40` for info, `+0x38` for notice/title).

The callback returns without drawing for null object/progress pointers or progress greater than or equal to 1.0. Otherwise it applies the original x87 branches: negative progress is advanced by 1.0; the result is clamped to [0,1], with an unordered/NaN input following the x87 unordered path to zero. It computes `scale = 0.5 * (sin(progress * pi + pi/2) + 1)`, truncates width and height after scaling, and centers the scaled content inside the original object rectangle.

The PE then calls `sub_0040DF50` six times in this exact order. Each is a one-pixel, four-edge outline drawn through `sub_0040DE30`:

| Order | RGB | Origin offset | Width / height |
|---:|---:|---:|---:|
| 1 | (160,100,16) | (0,0) | difference + 1 |
| 2 | (216,152,72) | (1,1) | difference − 1 |
| 3 | (216,152,72) | (2,2) | difference − 3 |
| 4 | (216,152,72) | (3,3) | difference − 5 |
| 5 | (160,100,16) | (4,4) | difference − 7 |
| 6 | (0,0,0) | (5,5) | difference − 9 |

Here, difference is original width/height minus the scaled width/height. Colors are packed by the existing `spinwin_pack_rgb_for_depth` reconstruction of `sub_00410200`. The outline planner preserves zero or negative intermediate dimensions because the lower helper performs clip-rectangle intersection and skips non-positive clipped fills. Its DirectDraw `Blt(DDBLT_COLORFILL)` calls, lost-surface restoration, and busy retry loop are not executed by this module.

Build and run its strict-C11 test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_pixel_ops.c spinwin_double_prize_transition_render.c test_spinwin_double_prize_transition_render.c -lm -o test_spinwin_double_prize_transition_render
./test_spinwin_double_prize_transition_render
~~~

## Double Prize popup lifecycle

`spinwin_double_prize_popup_lifecycle_step` models the progress update in `sub_00403480` and the unregister path in `sub_0040B570`. The glyph-0x46 info panel uses object `+0x40`; the glyph-0x51 notice and glyph-0x47 title-row panels use object `+0x38`. The helper applies `0.02 * frame_delta_917780`, clamps opening progress at `1.0`, and unregisters closing objects only after progress becomes strictly less than `-1.0`.

The unregister model removes all matching object pointers from the 32-entry registry at `0x008EC6D4`, then performs the original single forward pass that moves an occupied entry left only when its immediately preceding slot is empty. It reports the zero write to object `+0x04` and does not free guest object memory.

Build and run this test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_double_prize_control.c spinwin_double_prize_popup_close.c spinwin_double_prize_popup_lifecycle.c test_spinwin_double_prize_popup_lifecycle.c -o test_spinwin_double_prize_popup_lifecycle
./test_spinwin_double_prize_popup_lifecycle
~~~


## Generic UI object manager

`spinwin_ui_object_initialize` reconstructs the base object header from `sub_0040B480`: vtable pointer `0x0041D434`, zeroed state fields from `+0x04` through `+0x34`, and the default vtable callback entry `0x0040B840`. It is an initializer for caller-provided storage, not a heap allocator.

`spinwin_ui_object_register` models `sub_0040B4D0`: it clamps the object's x/y against the client size, stores the rectangle at `+0x10..+0x1C`, inserts an unregistered object into the first empty slot of the 32-pointer table at `0x008EC6D4`, sets `+0x04` and `+0x08` to -1, and applies `sub_0040B5C0` ordering by moving an already-present object toward the last occupied slot.

`spinwin_ui_object_unregister` models `sub_0040B570`: it removes matching pointers, executes the original one-pass hole-fill loop, and clears `+0x04`. It does not free object storage.

`spinwin_ui_manager_build_dispatch_plan` models `sub_0040B880` / `sub_0040B940`: it walks a caller-supplied 32-pointer snapshot in ascending slot order, skips null or unregistered objects, describes the vtable callback request and per-object clip rectangle, reports the `0x008ECB80` lock-state toggles around the object at `0x008EC30C`, clears object `+0x08`, resets clipping after the callback, snapshots the cursor to `0x008EC75C/0x008EC760`, and clears `0x008EC758`. It returns requests; it does not invoke guest callbacks or mutate guest memory.

Build and run this test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_interaction.c spinwin_ui_manager.c test_spinwin_ui_manager.c -o test_spinwin_ui_manager
./test_spinwin_ui_manager
~~~


## UI constructor and vtable catalog

`spinwin_ui_constructor_catalog` records eight constructor families and the exact function pointer(s) stored at each verified vtable address. It distinguishes the three popup static objects from one another and also lists the static objects at `0x008EC418`, `0x008EC498`, `0x008EC1D0`, and `0x008EEEA0`, plus the shared base object vtable.

The catalog is descriptive data only. It does not allocate or initialize guest objects, register them, or invoke their virtual functions. For the glyph-0x51 notice class it records both vtable entries (`0x00403DF0`, `0x00403FC0`); the generic object manager uses the first entry for its ordinary frame dispatch.

Build and run this test from this directory:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_ui_constructor_catalog.c test_spinwin_ui_constructor_catalog.c -o test_spinwin_ui_constructor_catalog
./test_spinwin_ui_constructor_catalog
~~~


Build the full input-update test with strict C11. The keyboard reset is shared with the input-reset module:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_input_reset.c spinwin_key_translation.c \
  spinwin_input_update.c test_spinwin_input_update.c \
  -o test_spinwin_input_update
./test_spinwin_input_update
~~~


Build the original virtual-key-to-ASCII helper test with strict C11:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_key_translation.c test_spinwin_key_translation.c \
  -o test_spinwin_key_translation
./test_spinwin_key_translation
~~~

Build the text-input setup test with strict C11:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_input_setup.c test_spinwin_text_input_setup.c \
  -o test_spinwin_text_input_setup
./test_spinwin_text_input_setup
~~~


Build and run the high-score mode-selector tests with strict C11:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_highscore_mode.c test_spinwin_highscore_mode.c \
  -o test_spinwin_highscore_mode
./test_spinwin_highscore_mode
~~~


Build and run the high-score navigation tests with strict C11:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_highscore_navigation.c test_spinwin_highscore_navigation.c \
  -o test_spinwin_highscore_navigation
./test_spinwin_highscore_navigation
~~~


Build and run the high-score sound-control tests with strict C11:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_highscore_sound_control.c test_spinwin_highscore_sound_control.c \
  -o test_spinwin_highscore_sound_control
./test_spinwin_highscore_sound_control
~~~

## Screen state machine and resource flow

The screen coordinator module separates the resource-name resolver, GFX file selection, screen-entry actions, deferred Loading work, and the two main frame-dispatch phases. It keeps the two raw globals 0x008EAD1C (Game board index) and 0x008EAD20 (Spin-only entry gate) separate.

The secondary frame planner models only the selector-specific callback tail. The common Spin/Game animation and hit-test block at the start of sub_0040A910 remains outside the extraction.

Build and run the strict-C11 screen-state tests from this directory:

    cc -std=c11 -Wall -Wextra -Werror -pedantic \
      spinwin_screen_state_machine.c test_spinwin_screen_state_machine.c \
      -o test_spinwin_screen_state_machine
    ./test_spinwin_screen_state_machine

## Shared Spin/Game hover animation

The shared hover planner models the first part of sub_0040A910 for selector 2 (Spin) and 3 (Game). It draws the mode-specific sprite request from the incoming animation value before applying the pointer input for the next frame.

Build and run the strict-C11 tests from this directory:

    cc -std=c11 -Wall -Wextra -Werror -pedantic \
      spinwin_screen_hover_animation.c test_spinwin_screen_hover_animation.c -lm \
      -o test_spinwin_screen_hover_animation
    ./test_spinwin_screen_hover_animation

## Sprite-frame selection and primary-surface draw

The sprite draw planner reconstructs the normal sub_00413120 path through its call to sub_0040E0E0. It returns the validated frame, destination coordinates and source-rectangle arguments; the DirectDraw helper remains a separate layer.

Build and run the strict-C11 tests from this directory:

    cc -std=c11 -Wall -Wextra -Werror -pedantic \
      spinwin_sprite_draw.c test_spinwin_sprite_draw.c -lm \
      -o test_spinwin_sprite_draw
    ./test_spinwin_sprite_draw



## Extended DirectDraw blitter

`spinwin_extended_blit_plan` reconstructs `sub_0040E5E0`: the independent horizontal and vertical wrap flags, one-period coordinate corrections, and the source-preserving decomposition into up to four calls to `sub_0040E0E0`. The model preserves the original call order, including the bottom-before-top order for a vertical-only split.

Build and run the strict-C11 tests from this directory:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_extended_blit.c test_spinwin_extended_blit.c \
  -o test_spinwin_extended_blit
./test_spinwin_extended_blit
```


## Complete sprite drawing pipeline

`spinwin_sprite_render` connects the recovered frame planner, optional wrap splitter, inclusive clipping, and BltFast adapter. A zero blit flag goes directly to one lower-level blit; any nonzero flag selects the wrap-aware helper, which can emit up to four independently clipped pieces. The host result preserves the original piece ordering and records each lower-level result without stopping after a failed piece.

Build and run the integrated strict-C11 test from this directory:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_sprite_draw.c spinwin_extended_blit.c spinwin_blit_clip.c \
  spinwin_bltfast.c spinwin_sprite_render.c \
  test_spinwin_sprite_render.c -lm -o test_spinwin_sprite_render
./test_spinwin_sprite_render
```

See [SPINWIN_SPRITE_PIPELINE.md](../SPINWIN_SPRITE_PIPELINE.md) for the call chain, input mapping, and seven end-to-end cases.


## Deferred DirectDraw surface restoration

`spinwin_restore_surfaces` reconstructs `sub_0040DDE0`. It restores the two standalone surface pointers first, walks all 64 pool records in order, and calls the Restore adapter only when both the occupied marker and interface pointer are nonzero. The guest ignores Restore HRESULTs and clears the pending flag only after the pass.

Build and run the strict-C11 test:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_restore.c test_spinwin_surface_restore.c \
  -o test_spinwin_surface_restore
./test_spinwin_surface_restore
```

See [SPINWIN_SURFACE_RESTORE.md](../SPINWIN_SURFACE_RESTORE.md) for the instruction-level evidence and five focused tests.

## DirectDraw display teardown

`spinwin_teardown_display_mode` and `spinwin_shutdown_directdraw` reconstruct `sub_0040D700` and `sub_0040DA70`. The first restores the desktop mode before its conditional surface release; the second releases the `0x008ECE80` surface first and detaches the clipper from `0x008ECF18` before releasing that surface.

Build and run the strict-C11 tests:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_display_teardown.c test_spinwin_display_teardown.c \
  -o test_spinwin_display_teardown
./test_spinwin_display_teardown
```

See [SPINWIN_DISPLAY_TEARDOWN.md](../SPINWIN_DISPLAY_TEARDOWN.md) for the instruction-level call sequence and eight tests.

## 64-record DirectDraw surface-pool release

`spinwin_release_surface_pool` reconstructs `sub_0040DC80` and `sub_0040DC60`. Unlike the 256-entry resource registry cleanup, it scans the 64-entry allocator table and releases each record whose marker is nonzero.

Build and run the strict-C11 tests:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_pool_release.c test_spinwin_surface_pool_release.c \
  -o test_spinwin_surface_pool_release
./test_spinwin_surface_pool_release
~~~

See [SPINWIN_SURFACE_POOL_RELEASE.md](../SPINWIN_SURFACE_POOL_RELEASE.md) for the verified record offsets, callback order, and five tests.

## DirectDraw CreateSurface adapter

`spinwin_directdraw_create_surface_adapter` is a drop-in callback for the 64-slot pool allocator. It forwards the DirectDraw interface token, CreateSurface vtable offset, 0x6C-byte descriptor, selected record +0x10 output field, and null outer object. The HRESULT is returned unchanged.

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \\
  spinwin_surface_pool.c spinwin_directdraw_create_surface.c \\
  test_spinwin_directdraw_create_surface.c \\
  -o test_spinwin_directdraw_create_surface
./test_spinwin_directdraw_create_surface
~~~

See [SPINWIN_DIRECTDRAW_CREATE_SURFACE.md](../SPINWIN_DIRECTDRAW_CREATE_SURFACE.md) for the original call sequence and existing HLE method mapping.
