# Spin & Win leaderboard insertion and name-entry callback

## Functions recovered

This extraction covers two adjacent guest functions:

- sub_00402110 (0x00402110): insert a name and score/time into one of five ten-entry leaderboards.
- sub_004022C0 (0x004022C0): the text-entry completion callback that selects the submitted value, calls the insertion helper, clears a guard global, and requests a sound.

The manual C lives in docs/analysis/manual_c/spinwin_leaderboard.c and is analysis-only. It is not linked into the Android runtime.

## Leaderboard memory layout

The settings model already contains the 50 names and 50 associated signed 32-bit values. The PE uses five groups of ten records:

| Mode | Stored value selected by the callback | Ordering |
|---:|---|---|
| 0–3 | Current score at 0x008EAC4C | Higher values rank first |
| 4 | Fortune spin count at 0x008EAD34 | Lower values rank first |

For mode m and rank r (both zero-based):

- Value: 0x008EA608 + 4 * (m * 10 + r)
- Name: 0x008EAF60 + 12 * (m * 10 + r)

Each name slot is 12 bytes including its NUL terminator. The insertion helper records the zero-based insertion rank at 0x0041F5A8 only when it inserts an entry.

## Exact ordering and tie behavior

The original helper scans at most ten existing values.

- Modes 0–3 advance while candidate <= existing. The first existing value strictly less than the candidate is the insertion point. A new equal score is therefore placed after existing equal scores.
- Mode 4 advances while candidate >= existing. The first strictly larger existing value is the insertion point. A new equal spin count is also placed after existing equal values.
- If no insertion point appears in the ten rows, the candidate is not recorded and the helper returns zero.

When inserting above the last row, the helper shifts the affected names and scores down by one slot using its overlap-safe copy helper (sub_00414320). A rank-9 insertion overwrites the final slot without shifting. The candidate name is copied including its NUL terminator, and the candidate value is written to the selected row. The PE helper returns -1 after insertion and 0 when no row qualifies; the callback ignores that return value.

## Completion callback (sub_004022C0)

The callback reads the selected mode from 0x008EA718 and always passes the 12-byte name buffer at 0x008EAEFC to sub_00402110.

- For modes 0–3, it passes 0x008EAC4C as the candidate value.
- For mode 4, it passes 0x008EAD34 as the candidate value.

After the insertion attempt, regardless of whether the entry qualified, it:

1. Clears 0x008EACF0 to zero.
2. Passes the sample handle at 0x008EA574 to sub_00401010.

sub_00401010 pushes channel -1 and the sample handle, then calls the imported FMOD FSOUND_PlaySound entry (0x0041424C). The portable callback therefore returns a sound request (channel = -1, sample = 0x008EA574) instead of invoking FMOD itself.

The callback's stack argument is not read. sub_0040EFD0 can call it with 0 for Return or -1 for Escape, but this callback treats both identically. The text-input shutdown/reset occurs in sub_0040EFD0 before the callback is invoked; the portable callback does not duplicate that work.

## Portable C adapter

spinwin_insert_leaderboard_entry uses the existing SpinWinSettings fields for the 50 names, 50 values, current score, fortune-spin count, and last insertion rank. It uses memmove for the two overlapping shifts.

spinwin_name_entry_complete reads the name pointer and host-side capacity from SpinWinInputUpdateState. For mode 4 it converts the raw uint32_t fortune count to the same signed 32-bit bit pattern used by the PE's signed comparisons.

The original has no buffer-capacity argument and searches for NUL without a bound. The portable function requires a NUL within both the supplied host capacity and the original 12-byte slot, preventing an out-of-bounds read. It also rejects mode values outside 0–4; the handwritten model does not reproduce the original's unsafe table access for invalid selectors.

The callback clears its guard and emits the sound request after the insertion helper returns, including the not-qualified case. Invalid host arguments are rejected before guest-visible side effects are modeled.

## Strict C11 tests

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_leaderboard.c \
  test_spinwin_leaderboard.c -o test_spinwin_leaderboard
./test_spinwin_leaderboard
```

The tests cover descending and ascending modes, both modes' tie-after-existing behavior, tail shifting, rank-9 overwrite, non-qualifying entries, empty and 11-character names, invalid selectors and unterminated names, both callback score sources, ignored Return/Escape arguments, guard clearing, and sound request behavior.

## Evidence

- Original executable: SpinWin.exe, functions 0x00402110, 0x004022C0, 0x00401010, and 0x00414320.
- Generated recomp source: recomp_0000_part00.c, functions sub_00402110, sub_004022C0, and sub_00401010.
- Settings memory model: SPINWIN_SETTINGS_FORMAT.md and spinwin_settings_file.h.
- Text input setup/caller: SPINWIN_TEXT_INPUT_SETUP.md; sub_00402310 supplies 0x004022C0 as the completion callback.
