# Spin & Win — shared Spin/Game hover animation

This note reconstructs the preliminary Spin/Game block at the beginning of sub_0040A910. It runs before the selector-specific callback tail documented in SPINWIN_SCREEN_STATE_MACHINE.md. The readable-C module emits a draw request and returns the next animation value; it does not execute the DirectDraw renderer or mutate guest memory.

## Execution gate and state

The block runs only when screen selector 0x008EAC50 is 2 (Spin) or 3 (Game). It reads the float at 0x008EAD3C. The fresh/resume game initialization path sub_004031C0 writes 1.0 to this global.

The progress is used to animate one mode-specific sprite from the loaded Graphics/Sprites.gfx resource (handle global 0x008EA600). The frame index passed to sub_00413120 is:

    sprite_index = game_mode + 65

The five normal game modes are 0 through 4, so the selected sprite indices are 65 through 69.

## Sprite draw request — sub_00413120

The sprite draw call is issued before either pointer region updates the progress value. It is skipped when the incoming progress is zero, negative, or unordered (NaN).

The original call passes these key arguments:

| Argument | Value |
|---|---|
| X offset | 200.0 × progress − 196.0 |
| Y offset | 295.0 |
| Resource object | handle at 0x008EA600 |
| Sprite index | game mode + 65 |
| Remaining draw flags/arguments | zero |

The X argument passed into sub_00413120 moves from -196 at progress 0.0 (no draw) through -96 at progress 0.5 to 4 at progress 1.0. This is not necessarily the final bitmap top-left: the renderer adds the selected frame's anchor and subtracts the current global drawing origin. The exact frame lookup and primary-surface coordinate formula are documented in SPINWIN_SPRITE_DRAW.md.

## Pointer gating and hit regions

The root object pointer used by the helper is 0x008EEEA0, stored in 0x00917F84. Initialization registers it at (0,0) with a 640×480 rectangle. The helper sub_0040B6B0 first requires this root pointer to equal the current hover-target pointer at 0x008EC48C. Only then does it test the cursor globals 0x008ECB88 and 0x008ECB8C against the two half-open rectangles below.

| Region | Rectangle (left, top, width, height) | Effect |
|---|---:|---|
| Expand | (3, 111, 111, 25) | Increase progress by 0.1 while progress is below 1.0 (or unordered). |
| Hold | (3, 162, 162, 127) | Keep the progress unchanged when Expand is not hit. |

The rectangles include their left/top edges and exclude their right/bottom edges. If the root object is not the current hover target, both hit tests return false.

## Exact progress update order

The assembly has an if / else if / else structure:

1. If Expand is hit, add 0.1 only when the current progress compares below 1.0. There is no post-add clamp, so a value such as 0.95 becomes approximately 1.05.
2. Otherwise, if Hold is hit, leave the progress unchanged.
3. Otherwise subtract 0.1 and clamp the result to zero when it compares below zero. The x87 unordered/NaN comparison follows this reset branch too.

The sprite position uses the progress value from before this update. This one-frame ordering matters: the image is drawn at its current X, then the pointer interaction changes the value used by the next frame.

## Readable-C extraction and limits

manual_c/spinwin_screen_hover_animation.c implements spinwin_shared_screen_hover_step. It reports whether the selector is applicable, whether a draw request is emitted, the selected mode sprite index and its X/Y arguments, both hit-test results, and progress before/after the frame. The active-root condition and cursor position are passed as inputs in place of reading guest globals.

The extraction does not reproduce the internals of sub_00413120 or DirectDraw blitting; it describes the verified draw request. It also does not change the Android runtime. The common block is kept separate from the screen planner's selector-specific callback tail so the original ordering remains explicit.

Build and run its strict-C11 tests from manual_c:

    cc -std=c11 -Wall -Wextra -Werror -pedantic \
      spinwin_screen_hover_animation.c test_spinwin_screen_hover_animation.c -lm \
      -o test_spinwin_screen_hover_animation
    ./test_spinwin_screen_hover_animation

The test suite contains 12 cases covering the Spin/Game gate, draw-before-update ordering, mode sprite index, both half-open hit regions, the root-object gate, progress increment/hold/decrement, upper overshoot, lower clamp and x87 unordered behavior.
