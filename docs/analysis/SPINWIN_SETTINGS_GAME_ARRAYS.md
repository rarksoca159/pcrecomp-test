# Spin & Win — saved board and matching-card arrays

> Additional field analysis based on array initialization, rendering, and interaction code. The array sizes and operations are directly visible; only the roles that are proven by the consumers are named.

## Sixteen matching-card values — `0x008EA75C`

The initializer at `0x00407500` constructs sixteen values using `value[i] = i / 2` for indices 0 through 15. Before shuffling, the data is therefore:

`0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7`

It then performs 128 random pair-swaps. The random index is generated from the game's random-number helper and scaled to the 16-element range. This preserves the eight pairs while changing their positions.

When the current game mode (`0x008EA718`) is 2 (Memory) or 4 (Fortune), the initializer overwrites entries 4 and 5 (zero-based) with value 13. Those two positions consequently share the same special match value.

The interaction code at `0x00407A0B` tracks two selected positions and compares their entries in this array. Equal values take the matching branch; different values take the non-match branch. This proves that the array stores the identity/value associated with each of the sixteen positions in the matching-card interaction.

## Sixteen per-position state values — `0x008EAF08`

The same initialization routine clears sixteen DWORDs at `0x008EAF08`. In the per-position interaction loop, a nonzero entry causes that position to be skipped. When a position has been processed by the match interaction, its entry is set to `0xFFFFFFFF`.

This is a 16-entry per-position state/processed array paired with the matching-card interaction. The exact UI meaning of every intermediate state is not established, so it is not renamed to a guessed concept such as "face up" or "matched" in code.

A separate parallel runtime array at `0x008EAD48` is reset to zero for the same position when the handler consumes it; that array is not one of the settings-file fields.

## Twenty-five cell values — `0x008EA7C4`

The helper at `0x004082F0` fills all 25 DWORDs beginning at `0x008EA7C4` with `0xFFFFFFFF`. The renderer traverses those entries across a 5-by-5 set of screen positions and draws a cell's content only when its value is nonnegative.

The interaction path also reads and writes these cells by matching 4-byte indices while moving or updating board data. This establishes a 25-cell grid-value array with `-1` as the empty/not-drawn sentinel. The exact meaning of each nonnegative value depends on the selected board/game path and is not assigned here.

## Twenty-five companion cell values — `0x008EAE14`

The second 25-DWORD array begins at `0x008EAE14`. The 5-by-5 cell interaction code reads and writes it using the same cell index as `0x008EA7C4`, including swapping corresponding entries during a selection/update operation.

This is a per-cell companion array, but the inspected path does not establish a universal semantic name for its values. It is therefore kept distinct from the cell-value array instead of being called a guessed "hidden value", "backup", or "revealed state".

## Connection to settings.bin

All four arrays are part of the settings-file layout documented in [the serialization note](SPINWIN_SETTINGS_FORMAT.md):

| Address | Count | Observed role |
|---|---:|---|
| `0x008EA75C` | 16 DWORDs | Shuffled matching-card identities/values |
| `0x008EAF08` | 16 DWORDs | Per-position interaction/processed state |
| `0x008EA7C4` | 25 DWORDs | 5-by-5 cell values; `-1` is empty/not drawn |
| `0x008EAE14` | 25 DWORDs | Companion values for the same 5-by-5 cell indices |

These findings explain some of the saved-array fields, but they do not justify renaming the remaining 25- and 16-word arrays or all float/raw-word fields. Those still need their own consumer traces. This document is analysis-only and does not alter the game runtime.
