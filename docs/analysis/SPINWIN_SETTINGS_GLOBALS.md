# Spin & Win — meanings of saved settings globals

> Follow-up to [the settings-file format](SPINWIN_SETTINGS_FORMAT.md). These names are based on the supplied executable's code paths, not on guesses from file order alone. Address-based identifiers are retained where usage does not prove a semantic name.

## Confirmed game-mode selector: `0x008EA718`

This global is the active game-mode index. The mode-specific initialization code copies a different 28-DWORD configuration block for values 0 through 4. Its associated in-game description strings identify the values:

| Value | Mode |
|---:|---|
| 0 | Original Classic |
| 1 | Stairway |
| 2 | Memory |
| 3 | Marathon |
| 4 | Fortune |

The text literals are at `0x0042399C`, `0x00423960`, `0x00423928`, `0x004238F4`, and `0x004238C0`, respectively. The descriptions explicitly call out 20 spins for Original Classic, Stairway, and Memory; 100 spins for Marathon; and the 50,000-credit goal for Fortune.

The high-score insertion routine also uses this value as the table-group index, selecting one of five groups of ten records.

## Confirmed screen/state selector: `0x008EAC50`

The selection routine at `0x00407E60` initializes this global to 3, then compares the current resource/string name against the following literals and assigns a matching state:

| Value | Matched name |
|---:|---|
| 0 | `Loading` |
| 1 | `Trial` |
| 2 | `Spin` |
| 3 | Default / no listed name matched |
| 4 | `Title` |
| 5 | `Prices` |

The literal addresses are `0x00424118`, `0x00423744`, `0x00423A38`, `0x00423A0C`, and `0x004237F4`. The selector is checked later by screen-rendering and resource-loading paths. This is a screen/UI state, not the selected game mode.

## Current score/credits: `0x008EAC4C`

The game passes this value to the score-table insertion routine for modes 0–3. The insertion routine keeps larger values ahead of smaller values for those modes.

The Fortune-mode completion path compares this value against `0x0000C350` (50,000 decimal). This matches the embedded Fortune-mode description: collect 50,000 credits. It is therefore safe to label this field the current score/credit total; the Fortune path proves the 50,000-credit threshold, while other modes use it as their high-score value.

## Fortune-mode spin count: `0x008EAD34`

For modes 0–3, the score-table insertion call uses `0x008EAC4C`. For mode 4 (Fortune), it instead passes `0x008EAD34`.

The high-score insertion routine reverses its comparison for mode 4: it inserts a new value before an existing entry when the new value is *smaller*. Other modes insert when the new value is *larger*. The game increments `0x008EAD34` in the play path and decrements it in the rollback/undo path. This establishes it as the current Fortune-mode spin count, where fewer spins is a better result.

## Spins remaining: `0x0041F5A4`

The mode setup routine assigns this counter according to the selected mode:

| Mode | Initial value |
|---|---:|
| Original Classic | 20 |
| Stairway | 20 |
| Memory | 20 |
| Marathon | 100 |
| Fortune | 9,999 |

The ordinary play path decrements it for non-Fortune modes. A corresponding rollback path can increment it again. Fortune completion is instead determined by the 50,000-credit check; its counter is initialized to 9,999 and is not decremented by that ordinary path.

## Saved-game/resume marker: `0x008EAD10`

This raw DWORD is loaded from and written to the third raw-word position in the settings stream. Its nonzero state controls the resume path:

- During startup/game initialization at `0x004032F2`, a nonzero value displays the literal `YOU ARE RESUMING A PREVIOUS GAME...` and returns before calling the new-game initializer `sub_00407500`.
- The game-start UI routine at `0x00409A4C` tests the same value to choose between the resume UI path and the non-resume path.
- A normal new-game/end-of-round path clears it at `0x00402A2D`; the Fortune completion path also clears it at `0x00402A8F`.
- Other screen-transition paths clear it at `0x0040419C` or assign a current state value at `0x0040425D`.

This proves that it is a saved in-progress/resume marker. The program checks only zero versus nonzero in the resume decision; the exact meaning of every possible nonzero value is not established, so this is not reduced to a C `bool`.

## Three-choice menu selection index: `0x008EAF50`

The menu renderer reads this global and uses its value plus 7 as the text-record index for one of the displayed menu labels (routine `0x00409A00`). In the click/selection path, the game increments the value and wraps it to zero when it reaches 3 (routine `0x00409C1E` onward). This establishes a three-entry cyclic menu selection index. The labels/meaning of the three choices are not assigned here because this field's rendering and cycling alone do not establish their text.

## Current `GameNN` board-resource index: `0x008EAD1C`

When the screen/state selector `0x008EAC50` is 3 (the board/game screen path), the resource-name parser at `0x00407E60` first assigns `-1`, then reads the characters at offsets 4 and 5 of the current resource name and converts the two digits to an integer. For a name such as `Game01`, the result is 1; values `Game01` through `Game12` therefore produce indices 1 through 12.

The board renderer at `0x0040A6D8` compares this global against 1 through 12 and draws the corresponding loaded game-resource handle. The executable contains the twelve matching asset names `Graphics/Game01.gfx` through `Graphics/Game12.gfx`. This field is consequently the current board/game-graphic resource index, not the broader game-mode selector at `0x008EA718`. A name too short to contain the two digits leaves the fallback value `-1`.

## Fullscreen/windowed display selector: `0x008ED55C`

This raw DWORD selects the display presentation path. The display-mode transition routine `0x0040F520` stores its second argument in this global:

- A nonzero value takes the DirectDraw display-mode setup path (`sub_0040D3A0`) and hides the system cursor using `ShowCursor(FALSE)`.
- A zero value takes the windowed setup path (`sub_0040D750`), queries the window rectangle, and restores the system cursor using `ShowCursor(TRUE)`.

The startup display-selection caller at `0x00403C78` also pairs the two modes with different depths: the nonzero/fullscreen path requests 16 bits per pixel, while the zero/windowed path requests 24 bits per pixel. Therefore this field is a persisted fullscreen/windowed selector, not a display pixel-depth value. The executable checks it as zero versus nonzero; the missing-settings/display fallback writes `0xFFFFFFFF`, so it is safest to preserve the raw integer rather than converting it to a one-byte C boolean.

## Saved display pixel depth: `0x008ECCB0`

This integer is the active display/surface pixel depth in **bits per pixel**. DirectDraw setup obtains the surface pixel format and copies its `dwRGBBitCount` field into this global at `0x0040D8F0`. A format/mask normalization path selects the corresponding depth value, and fallback paths assign 16 or 15 bits per pixel.

The display setup checks for 15- and 16-bit formats, and surface allocation, software drawing, and pixel conversion routines pass this global as the destination/source bit depth. The settings reader and writer also serialize it as a 32-bit integer-helper word. This is a persisted graphics-format value, not a window width or height.

Observed assignments include 15 (`0x0040D5AC`), 16 (`0x0040D76C` and initial defaults), and a value copied from the DirectDraw pixel format description (`0x0040D8F0`). The decoder/renderer has paths for other supported depths as well.

## Current high-score insertion rank: `0x0041F5A8`

The high-score insertion routine `sub_00402110` writes the zero-based insertion position (`ESI`) into this global when a score qualifies for the selected mode's ten-entry list. If it does not qualify, the routine returns without setting a new rank.

The leaderboard UI iterates rank positions 0 through 9 and compares each position with `0x0041F5A8`; the matching row receives the special highlight treatment. New-game initialization sets the value to `0xFFFFFFFF` (`-1`), meaning there is no active highlighted insertion row. Although serialized in `settings.bin`, its observed role is a current/highlighted high-score rank rather than one of the persistent score/name arrays.

## SFX master volume: `0x0041F5B4`

This is a normalized floating-point SFX master-volume setting. The in-game slider/update path around `0x00403A1D` computes the value from the slider position, clamps that user-selected value to the range 0.0 through 1.0, multiplies it by 255, converts it to an integer, and applies it through `sub_00401000`.

The connection to the FMOD API is direct: `sub_00401000` calls the import thunk at `0x00414246`, which resolves to `_FSOUND_SetSFXMasterVolume@4`. The settings-load epilogue around `0x00401C77` also reads this float, multiplies it by 255, converts it to an integer, and calls the same setter. That load path does **not** show the slider's 0.0–1.0 clamp, so the range is proven for values produced by the UI, not as validation applied to a potentially malformed saved file.

## Background-ambience volume: `0x0041F5B8`

This is a normalized floating-point volume setting for the two looping background ambience samples. The audio loader at `0x0040111D` and `0x00401137` loads `Audio/BackAmb1.ogg` and `Audio/BackAmb2.ogg`; their sample handles are played into the channel globals `0x008EAC54` and `0x008EACD4`.

The startup audio path at `0x0040326A` plays both samples and applies this setting to both resulting channels using `FSOUND_SetVolume`. The value is multiplied by 255 and converted to an integer before each call. The ambience slider/update path around `0x00403B31` computes a value from the slider position, clamps the user-selected value to 0.0 through 1.0, stores it, and updates both channels. The settings-load/startup application multiplies the saved float by 255 without an equivalent clamp in the observed path. The evidence identifies it as the paired background-ambience volume; it is distinct from the SFX master-volume control above.

## Three-outcome UI action result: `0x0041F5A0`

This persisted DWORD is used as a result code by the three-option UI interaction handled around `0x00409BDB`–`0x00409D8B`:

- The cleanup/entry path at `0x004099D7` resets it to `0xFFFFFFFF` (`-1`), meaning no option result is currently recorded.
- One hit target stores `0` at `0x00409BF2`.
- Another hit target stores `1` at `0x00409C68`.
- A third hit target stores `2` at `0x00409D8B`.

The code uses these values to distinguish the selected UI action. The actual user-facing names of all three choices are not established by these stores alone, so this is named an action-result code rather than assigning guessed labels.

## 2× prize-multiplier ownership flag: `0x008EA7C0`

This raw DWORD controls the prize multiplier earned from the 2× icon. The result/UI path at `0x00407480` checks this value:

- If it is zero, the game displays `THE 2x ICON DOUBLES YOUR PRIZE THE NEXT GAME.` and sets the flag to `0xFFFFFFFF`.
- If it is already nonzero, the game displays `YOU ALREADY OWN A 2x MULTIPLIER! THIS ROUND DIDN'T COST YOU A SPIN!`

The field is initialized to zero for a fresh game at `0x00403324`. A separate animation/update path at `0x004043A0` writes zero or `-1` according to its transition phase. The meaningful persisted state is therefore zero (no active 2× prize multiplier) versus nonzero (the multiplier is already owned). It remains a 32-bit raw field in the file for compatibility with the original layout.

The separate countdown field used by that animation path is `0x008EA7A8`. The leading branch of `sub_004043A0` decrements a positive value, toggles `0x008EA7C0` according to a 64-step phase while the decremented count remains above 320, and doubles the pending DWORD at `0x008EAD08` when the countdown reaches 320. The focused reconstruction and its scope limits are documented in [the 2× Prize countdown note](SPINWIN_DOUBLE_PRIZE_TIMER.md).

## Fresh-game initialization counter: `0x008EAD40`

This DWORD is read from the settings file and incremented by one in the fresh-game initialization path at `0x004032C9`–`0x004032DB`. That increment occurs only in the zero-argument branch of `sub_004031C0`; the settings-reader path calls the same routine with `-1` and does not increment it. The value is then written back by the normal settings save routine.

A search of the executable's direct references finds no other consumer that tests or uses this value to control gameplay. It is safe to describe its observed operation as a fresh-game initialization counter, but its original purpose is unknown. It should not be repurposed as a random seed, level number, or games-played statistic without external evidence.

## Unidentified bounded integer: `0x0041F5AC`

This is a 32-bit integer serialized with the integer-word helper. On load, values below zero or above 900,000 are replaced with zero (reader code at `0x00401C13`–`0x00401C2C`).

The inspected consumers test whether the value is greater than zero at `0x004081A8`, `0x00409AC5`, and `0x00409EF0`. In the latter two start-selection paths, a positive value calls the fresh-game initialization path; zero or a negative value takes a different UI branch that returns to the `Trial` screen through `sub_00401ED0`. The code at `0x004081A8` also uses the zero/positive distinction when choosing a UI draw path. The executable code references found so far do not expose a normal-play increment/decrement or a descriptive label for the value itself. Its exact meaning remains unresolved; it should not be called money, trial time, remaining plays, or a license key without more evidence.

## Wheel sector position: `0x0041F5B0`

This DWORD stores the wheel's current sector index. New-game initialization sets it to 13 at `0x0040336A`. At the end of the spin animation, the routine subtracts the selected advance value (`0x008EA740`) and normalizes the result back into the wheel's 28-position range. The normalized index is then used to select the result entry from the wheel's 28-entry lookup area.

This is a sector index, not the floating-point display angle. The angle used by the drawing code is stored separately at `0x008EAF58`.

## Wheel advance distance: `0x008EA740`

This DWORD is calculated when a spin finishes. The code converts the oscillating float at `0x008EAD44` to a signed integer using the x87 conversion helper configured to truncate toward zero. It then performs signed integer division by five (implemented with a multiply/shift sequence), adds eight, and changes an exact result of 28 to 29. The value is then used as the number of wheel positions to subtract from `0x0041F5B0`.

The source of this value is the float oscillator at `0x008EAD44`, which rises or falls by 1.4 per update between zero and 140. For that range, the calculated advance normally ranges from 8 through 36; an oscillator value of 100 produces the special 29-step result instead of 28. That gives the spin result a changing position based on the timing/state of the oscillator; the inspected code does not call a random-number generator at this calculation site. The value is saved, so the exact advance used by the current spin is retained in `settings.bin`.

## Wheel rotation fraction: `0x008EAF58`

This float is the wheel's current rotation position expressed as a fraction of one full turn. The drawing code subtracts the current interpolation offset (`0x008EACE8`), multiplies by (2\pi), then passes the sine and cosine to the wheel-position calculation. The new-game initializer clears it to 0.0.

The value is therefore not stored in degrees or radians: it is a normalized turn fraction, with one full turn represented by 1.0.

## Wheel spin interpolation offset: `0x008EACE8`

This float is a temporary angular displacement, also expressed in turn fractions. During the spin it is computed from the animation-progress value, a sine-based easing expression, and the selected advance distance (`0x008EA740`). The drawing path subtracts it from the base wheel rotation (`0x008EAF58`) before converting the result to radians.

At spin completion the routine subtracts the final offset from the base rotation, stores the resulting rotation back to `0x008EAF58`, and resets this offset to 0.0. It is an animation interpolation value, not a second master rotation.

## Wheel spin animation progress: `0x0041F5BC`

This float is the normalized progress of the wheel-spin animation. Starting a spin sets it to 0.0. The update path adds 0.001 per call while it is below 1.0; when it reaches the end, the completion path snaps the rotation to the final sector and restores the progress field to 1.0.

The spin-angle easing formula uses this value to produce the temporary displacement stored at `0x008EACE8`. The variable is therefore a progress fraction, not elapsed seconds or an audio setting.

## High-score table layout

The file's 50 name/value records are not an arbitrary list. They are five mode-specific leaderboards, each with ten positions:

- Name slot for mode `m`, rank `r`: `0x008EAF60 + (m * 10 + r) * 12`.
- Score slot for mode `m`, rank `r`: `0x008EA608 + (m * 10 + r) * 4`.
- `m` is 0–4 and `r` is 0–9.

The ranking routine searches the selected mode's ten scores, determines whether the new score qualifies, shifts lower-ranked score entries and their associated names, then writes the new name and score at the insertion position. The standard modes are sorted high-to-low; Fortune is sorted low-to-high.

The twelve-byte name stride describes the in-memory slot spacing. The on-disk string remains variable-length and NUL-terminated, as described in [the serialization note](SPINWIN_SETTINGS_FORMAT.md).

## Fields deliberately not renamed

The 16-entry matching-card table, its 16 per-position state values, and the two 25-cell arrays are examined further in [the saved grid and matching-card array note](SPINWIN_SETTINGS_GAME_ARRAYS.md). That analysis establishes their data structures and some operations, but it does not assign a gameplay name to every individual cell or companion value. The remaining integer fields and raw-word fields (including `0x0041F5AC`) still require tracing before they can safely receive semantic C names; they remain address-labelled until their consumer functions establish their roles. The fresh-game counter `0x008EAD40` and 2× prize-multiplier flag `0x008EA7C0` are now documented above.

This document is analysis-only. It does not change the original instruction-level runtime or add a new settings implementation.
