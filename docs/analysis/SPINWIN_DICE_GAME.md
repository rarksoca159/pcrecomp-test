# Spin & Win — Dice Game roll and reward logic

> Game07 callback: `sub_00406BA0`. This reconstruction covers the three dice's phase/speed update, stopping condition, face conversion, and credit formula. The callback's hit testing, drawing and audio side effects remain separate.

## Three-die state

The callback processes three dice in order. Each die has a phase float and a speed float:

| Die | Phase field | Speed field | Started flag |
|---:|---:|---:|---:|
| 0 | object +0xC4 | object +0xD0 | object +0xB8 |
| 1 | object +0xC8 | object +0xD4 | object +0xBC |
| 2 | object +0xCC | object +0xD8 | object +0xC0 |

The event-0 path displays the instruction string at `0x00423D88`: `CLICK ON A QUESTION MARK TO ROLL A DICE. TOP PRIZE: 3600 CREDITS.`

When a die's hit rectangle is activated, the callback sets its started flag to `-1`, obtains a random value, and initializes its speed:

`speed = random_unit * 0.03 + 0.05`

The constants are single-precision floats in the PE:

| VA | Value |
|---|---:|
| `0x0041D3BC` | 0.03 |
| `0x0041D308` | 0.05 |
| `0x0041D2E0` | 6.0 |
| `0x0041D3C0` | 0.995 |
| `0x0041D210` | 0.01 |
| `0x0041D20C` | 1.0 |

The click path uses three separate hit areas to start the corresponding dice independently. The callback then advances each die on later updates.

## Phase update and slowdown

For each of the three dice, the event-1 path does:

```c
phase += speed;
if (phase >= 6.0f)
    phase -= 6.0f;

speed *= 0.995f;
```

The phase is wrapped by subtracting one full six-unit cycle. The speed is damped by 0.995 on every update.

The x87 comparisons are important. The stop branch is reached only when the updated speed is **strictly greater than 0.0** and **strictly less than 0.01**. A zero or negative speed does not enter that branch. On normal gameplay, the initialized positive speed decays until it crosses the 0.01 threshold.

## Face and credit calculation

When the speed meets the stopping condition, the callback:

1. Sets the die's speed field to zero.
2. Adds 1.0 to its current phase.
3. Converts the result to a signed integer using `sub_004142EC` (x87 truncate-toward-zero conversion).
4. Treats that integer as the die face, in the range 1–6.
5. Adds the die's weighted reward to the bonus-credit accumulator at `0x008EAD08`.

The three weights are different. The assembly multiplies the face by the die's one-based index and then scales by 100:

`award = 100 * face * (die_index + 1)`

| Die | Face 1 | Face 2 | Face 3 | Face 4 | Face 5 | Face 6 |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 100 | 200 | 300 | 400 | 500 | 600 |
| 1 | 200 | 400 | 600 | 800 | 1,000 | 1,200 |
| 2 | 300 | 600 | 900 | 1,200 | 1,500 | 1,800 |

The maximum is `600 + 1,200 + 1,800 = 3,600` credits, matching the embedded instruction string.

## Readable C extraction

- [spinwin_dice_game.h](manual_c/spinwin_dice_game.h)
- [spinwin_dice_game.c](manual_c/spinwin_dice_game.c)
- [test_spinwin_dice_game.c](manual_c/test_spinwin_dice_game.c)

The module provides a starting-speed helper, a single-die update step, and the weighted per-face reward function. It retains the strict-positive stop comparison from the original x87 code and returns an award only on the update that stops the die.

The tests cover initial speed range, all three reward weights and the 3,600-credit maximum, phase wrapping, damping, stop threshold, repeat-call behavior, and invalid states.

This module is not a drop-in replacement for the entire Game07 callback. It leaves the mouse hit tests, UI placement, die-face graphics, and sound calls to a later reconstruction step. It is analysis-only and is not included in the Android build.
