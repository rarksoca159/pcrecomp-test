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

## High-score table layout

The file's 50 name/value records are not an arbitrary list. They are five mode-specific leaderboards, each with ten positions:

- Name slot for mode `m`, rank `r`: `0x008EAF60 + (m * 10 + r) * 12`.
- Score slot for mode `m`, rank `r`: `0x008EA608 + (m * 10 + r) * 4`.
- `m` is 0–4 and `r` is 0–9.

The ranking routine searches the selected mode's ten scores, determines whether the new score qualifies, shifts lower-ranked score entries and their associated names, then writes the new name and score at the insertion position. The standard modes are sorted high-to-low; Fortune is sorted low-to-high.

The twelve-byte name stride describes the in-memory slot spacing. The on-disk string remains variable-length and NUL-terminated, as described in [the serialization note](SPINWIN_SETTINGS_FORMAT.md).

## Fields deliberately not renamed

The 16-entry matching-card table, its 16 per-position state values, and the two 25-cell arrays are examined further in [the saved grid and matching-card array note](SPINWIN_SETTINGS_GAME_ARRAYS.md). That analysis establishes their data structures and some operations, but it does not assign a gameplay name to every individual cell or companion value. The remaining integer fields, other arrays, separate raw-word fields, and floating-point values still require tracing before they can safely receive semantic C names; they remain address-labelled until their consumer functions establish their roles.

This document is analysis-only. It does not change the original instruction-level runtime or add a new settings implementation.
