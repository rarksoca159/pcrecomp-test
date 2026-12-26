# Spin & Win leaderboard display rows

## Recovered guest code

The ten-row drawing loop is the tail of sub_00409A00, beginning at 0x00409FB1 and ending after the loop at 0x0040A083. This extraction covers the leaderboard rendering block; it does not claim to reconstruct the rest of the larger callback.

The selected mode at 0x008EA718 chooses one of five ten-entry groups. For each rank from 0 through 9, the code derives:

- Score address: 0x008EA608 + 4 * (mode * 10 + rank).
- Name address: 0x008EAF60 + 12 * (mode * 10 + rank).

The score is formatted as signed decimal using the "%d" format string at 0x00423A50 through the helper at 0x00414703. The result is measured by sub_004121B0 using the font resource object at 0x008EA600, character base 0x17, and zero letter spacing.

## Exact row geometry

The code reads these constants from the original PE:

| Guest value | Meaning |
|---|---|
| 0x436E0000 | Name X = 238.0 |
| 0x0041D410 | First row Y = 104.0 |
| 0x0041D414 | Vertical step = 28.0 |
| 0x0041D40C | Right alignment edge = 582.0 |

For rank r:

- Name request: X = 238, Y = 104 + 28*r.
- Score request: X = 582 - measured_score_width, Y = 104 + 28*r.

The score is therefore right-aligned to X=582. The font lookup uses character base 0x17 and letter spacing zero for both strings. The original draws the name first and the formatted score second through sub_00412200.

The readable plan exposes the same text, positions, character base, and spacing. Those requests can be passed to spinwin_visit_bitmap_glyph_draws in spinwin_text_draw.c to produce the already-reconstructed per-glyph blit requests. The analysis module does not invoke DirectDraw itself.

## Newly inserted row blink

The rendering loop compares the current zero-based rank with the last insertion rank at 0x0041F5A8. Only when they match does it inspect 0x008ED618:

1. Mask the value with 0x3F.
2. If the result is strictly greater than 0x20 (32), skip both the name and score draws for that row.
3. Otherwise, draw both strings normally.

Thus phases 0–32 show the inserted row, and phases 33–63 hide it. All other rows are unaffected. The code still formats and measures the score before it decides whether to draw that highlighted row.

## Portable C model

Files:

- docs/analysis/manual_c/spinwin_leaderboard_display.h
- docs/analysis/manual_c/spinwin_leaderboard_display.c
- docs/analysis/manual_c/test_spinwin_leaderboard_display.c

spinwin_build_leaderboard_display_plan reads the existing SpinWinSettings model and the recovered font glyph records. It returns ten row plans with the original coordinates and score formatting, plus a visibility flag for the inserted-row blink. It uses the existing spinwin_measure_bitmap_text_width implementation so score right-alignment follows the same signed-byte glyph indexing and 32-bit advance accumulation as sub_004121B0.

The original trusts NUL-terminated settings strings. The standalone C model adds a safe 12-byte check for each stored name and rejects mode values outside 0–4 rather than reproducing an out-of-range guest memory read. It does not modify settings or leaderboard data.

## Strict C11 tests

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_text_metrics.c spinwin_leaderboard_display.c \
  test_spinwin_leaderboard_display.c -o test_spinwin_leaderboard_display
./test_spinwin_leaderboard_display
~~~

The tests cover mode-to-table indexing, name and score coordinates, right alignment, character base/spacing, the exact 32/33 blink boundary, six-bit clock masking, Fortune mode, signed minimum-score formatting, invalid modes, invalid arguments, and unterminated names.

## Evidence

- Original executable: SpinWin.exe, leaderboard rendering block at 0x00409FB1–0x0040A083.
- Generated recomp source: recomp_0000_part04.c, the corresponding labels inside sub_00409A00.
- Existing text helpers: sub_004121B0 (measurement) and sub_00412200 (glyph drawing); see SPINWIN_TEXT_RENDERING.md.
- Existing settings layout: SPINWIN_SETTINGS_FORMAT.md and spinwin_settings_file.h.

This module is analysis-only and is not linked into the Android runtime.
