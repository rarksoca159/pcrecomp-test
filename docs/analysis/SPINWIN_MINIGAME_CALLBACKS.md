# Spin & Win — Game01–Game12 callback catalog

> These are the callbacks registered for the `GameNN` resource objects. The short labels below are analysis conveniences, not original executable symbols or necessarily the game's official mini-game titles. Instruction text is copied from the executable's data section.

## Resource-to-callback map

| Resource | Callback VA | Analysis label | Callback role |
|---|---:|---|---|
| Game01 | `0x00404C90` | Bonus Ladder | Mini-game |
| Game02 | `0x00404F80` | Golden Star | Mini-game |
| Game03 | `0x00405290` | Scratch Cards | Mini-game |
| Game04 | `0x00405930` | Horse Race | Mini-game |
| Game05 | `0x00406180` | Question Quiz | Mini-game |
| Game06 | `0x004064A0` | Cherry Triple | Mini-game |
| Game07 | `0x00406BA0` | Dice Game | Mini-game |
| Game08 | `0x00406F20` | Four Spades | Mini-game |
| Game09 | `0x00407270` | Spin Reward | Spin-count reward handler |
| Game10 | `0x00407370` | Bonus Prize Pick | Credit-prize handler |
| Game11 | `0x00407480` | 2× Prize Multiplier | Persistent multiplier handler |
| Game12 | `0x004075A0` | Matching Doors | Matching/bonus-spin game |

The setup routine registers these callbacks with their corresponding resource objects. The wheel's 16-way result dispatch selects a resource (and sometimes writes the transient result selector) but does not itself execute the resource's click/gameplay callback. See [the prize-result dispatch analysis](SPINWIN_PRIZE_RESULT_DISPATCH.md).

## Game01–Game08: mini-game callbacks

The callback's event-0 initialization path displays the following instruction messages. The original string VA is shown so the UI copy can be checked against the binary.

| Resource | Message VA | Embedded instructions and stated prize |
|---|---:|---|
| Game01 | `0x00423A54` | “Climb the bonus ladder.” Click the left mouse button when a green lamp lights to win the amount and proceed up the ladder. Stated top prize: 3,100 credits. |
| Game02 | `0x00423AF0` | Pick a number from 1–16 to find the Golden Star. The stated prize is 100 credits per door left on the board. |
| Game03 | `0x00423B84` | Scratch boxes and find two numbers of the same kind. Stated prizes: 10, 250, 1,250, 2,500, and 5,000 credits. |
| Game04 | `0x00423C20` | Place a bet on a horse. Stated payouts: 4,000 credits for first place, 750 for second, and 250 for third. |
| Game05 | `0x00423CA8` | Answer the question correctly to win 2,000 credits. |
| Game06 | `0x00423D2C` | Cherry Triple; five plays; click the score table to start. |
| Game07 | `0x00423D88` | Click a question mark to roll a die. Stated top prize: 3,600 credits. |
| Game08 | `0x00423DD0` | Find four spades arranged horizontally or vertically. The stated prize is 150 credits per unlit button left on the board. |

### Extra mechanics established from the callback code

See [the dedicated Game01 Bonus Ladder analysis](SPINWIN_BONUS_LADDER.md) and its analysis-only C module for the exact phase/click gate and five-rung progression.

**Game01 — Bonus Ladder.** The event-1 update advances through five lamp/step states. Once the lamp timing reaches the winning branch, the callback adds the selected rung amount to the bonus-credit global `0x008EAD08`. The observed increments include 100, 250, 500, and 750 credits; the fifth rung adds 1,500 credits and triggers the completion path. The instruction's 3,100-credit top prize is the total ladder amount, not a single 3,100-credit addition.

**Game02 — Golden Star.** Callback `sub_00404F80` at `0x00404F80` chooses a target by multiplying a unit random value by the double at `0x0041D2D8` and truncating it into the saved target index at object `+0xD8`. The player-picked and post-win auto-reveal arrays are at `+0xB8` and `+0xC8`. A wrong pick is marked but pays nothing; finding the target sets `+0xDC` and begins a one-door-per-update reveal sequence. Each remaining covered door is marked and adds 100 to `0x008EAD08`; after the board is exhausted, the callback calls the common finish helper. This gives at most 1,500 credits on a first-pick win. The constant at `0x0041D2D8` has not yet been decoded. See [the dedicated Game02 analysis](SPINWIN_GOLDEN_STAR.md) and its tested analysis-only C module.

**Game03 — Scratch Cards.** The callback stores the first selected matching value and the second selected position, then dispatches by the matched number type. The five successful reward branches add exactly 10, 250, 1,250, 2,500, or 5,000 credits to `0x008EAD08`. The code's result switch is at `0x004055E3`, with its five reward branches beginning at `0x004055EA`.

**Game04 — Horse Race.** The callback maintains horse/race animation state, accepts a selected horse bet, and handles the finishing positions. The instruction message explicitly defines the three payout tiers (4,000 / 750 / 250). This is a horse-selection/betting game, not the wheel's sector animation.

**Game05 — Question Quiz.** The callback chooses one of 62 questions, shuffles the three answers with 32 random pair-swaps, then resolves a click through the shuffled source-slot order. Source answer slot 0 is correct: a correct click sets result phase 1 and awards 2,000 credits; a wrong click sets phase 2 and awards zero. All question strings, selection/shuffle logic, and answer correctness/reward resolution are reconstructed in [the Question Quiz data note](SPINWIN_QUIZ_DATA.md) and its analysis-only C module. UI drawing, hit-test, sound, and object scheduling remain outside the C extraction.

**Game08 — Four Spades.** Callback `sub_00406F20` builds a 4×4 board with exactly four spades in one complete row or column. Player-picked cells are recorded at object `+0xB8`; after four spades are picked, `+0xE8` starts the prize phase. Each later update reveals one remaining cell through `+0xC8` and awards 150 credits, then calls the common finish helper when no unlit cells remain. The best-case prize is 1,800 credits, reduced by 150 for every ordinary cell picked before the fourth spade. Board generation, interaction, and payout logic are reconstructed in [the complete Four Spades note](SPINWIN_FOUR_SPADES.md) and its tested C module. Hit-testing, rendering, and sound are separate.

**Game06 — Cherry Triple.** The callback initializes a 30-symbol, 10-row × 3-reel strip and performs 128 random swaps, always swapping two rows in the same reel column. It reads the second row across the three reels for the result: three symbol-0 values pay 2,500 credits, two symbol-0 values pay 1,000, one symbol-0 value pays 500, and a triple match of any nonzero symbol pays 1,500. All other combinations pay zero. The callback also tracks five plays. The strip, shuffle, and complete 125-combination payout table are reconstructed in [the Cherry Triple analysis](SPINWIN_CHERRY_TRIPLE.md) and C module; reel animation and UI/audio side effects remain unfinished.

**Game07 — Dice Game.** The callback uses three independently started dice. Each die's phase advances by its speed, wraps at 6, and its speed decays by 0.995 until the strict-positive speed falls below 0.01. The face is `trunc(phase + 1)`, and the reward is `100 × face × (die index + 1)`, for a maximum of 3,600 credits. This numeric core is reconstructed in [the Dice Game analysis](SPINWIN_DICE_GAME.md) and the C module; hit-testing, graphics and audio remain outside the extraction.

## Game09–Game12: special result handlers

These resource callbacks are not all ordinary standalone games:

- **Game09 — Spin Reward** (`0x00407270`). Event 0 copies the transient selector at `0x008EA734` to object `+0x7C`; selector 0 adds one to `0x0041F5A4` and subtracts one from `0x008EAD34`, selector 1 adds two and subtracts two, and selector 2 subtracts one from `0x0041F5A4`. The callback clamps `0x008EAD34` to zero when negative. The PE strings confirm the corresponding “YOU WON AN EXTRA SPIN”, “YOU WON TWO EXTRA SPINS”, and “YOU LOST YOUR SPIN” messages. Event 1 writes `-1` to `0x008EAD38` and emits the “Spin” label only when `0x008ED618 == 400`. The address-named counters are preserved without guessing broader meanings; the readable implementation is in [the Game09 analysis](SPINWIN_SPIN_REWARD.md) and its analysis-only C module.
- **Game10 — Bonus Prize Pick** (`0x00407370`). Event 0 copies the transient selector at `0x008EA734` to object `+0x7C`; selectors 0–3 add exactly 100, 250, 500, or 750 to `0x008EAC4C`. The PE confirms the four displayed strings (`- 100 CREDITS -`, `- 250 CREDITS -`, `- 500 CREDITS -`, `- 750 CREDITS -`) and the selector-specific UI refresh sources at `0x008EA5D0`, `0x008EA5F0`, and `0x008EA5E0`. Event 1 requests the `Spin` label only at progress `0x008ED618 == 500`. The Game10 resource is registered, but it is not one of the 16 direct result-code destinations in the wheel's jump table. See [the dedicated Game10 reconstruction](SPINWIN_BONUS_PRIZE_PICK.md) and its analysis-only C module.
- **Game11 — 2× Prize Multiplier** (`0x00407480`). Event 0 first calls the common helper with the object pointer at `0x004259F8`. If the ownership flag `0x008EA7C0` is zero, it sets it to `-1` and displays `THE 2x ICON DOUBLES YOUR PRIZE THE NEXT GAME.` If already nonzero, it displays `YOU ALREADY OWN A 2x MULTIPLIER! THIS ROUND DIDN'T COST YOU A SPIN!`, unconditionally writes `-1` to `0x008EAD38`, and decrements the Fortune-mode spin count `0x008EAD34` only when positive. The callback has no mode check and does not change `0x0041F5A4`. Event 1 requests the `Spin` label at progress `0x008ED618 == 400`. See [the dedicated Game11 reconstruction](SPINWIN_DOUBLE_PRIZE.md) and its analysis-only C module.
- **Game12 — Matching Doors** (`0x004075A0`). The initializer creates eight pairs and performs 128 random pair-swaps; modes 2 and 4 replace the value-2 pair with value 13. Two selected positions are compared through `0x008EA75C`; a mismatch resets both position states at `0x008EAF08`, while a match keeps them processed. Matching value 2 sets the special-spin flag; when all sixteen positions are matched, the callback writes result selector 1 to `0x008EA734`, which Game09 converts into two extra spins. The separate three-option control also awards +3 spins (except Fortune mode) or mode-specific credits (2,500 / 1,500 / 3,500). See [the dedicated Game12 reconstruction](SPINWIN_MATCHING_DOORS.md) and its analysis-only C module.

The transient selector at `0x008EA734` is deliberately not a saved setting. The wheel-result handler writes it only on the result codes proven in [the dispatch table](SPINWIN_PRIZE_RESULT_DISPATCH.md). Do not overwrite it unconditionally when converting the jump table into C.

## Readable C catalog

[spinwin_activity_catalog.h](manual_c/spinwin_activity_catalog.h) and [spinwin_activity_catalog.c](manual_c/spinwin_activity_catalog.c) provide a small analysis-only metadata lookup for all 12 resource callbacks. It preserves the original callback VA, resource basename, the exact embedded instruction text where present, and whether the wheel result table selects that resource directly. Its test is [test_spinwin_activity_catalog.c](manual_c/test_spinwin_activity_catalog.c).

This catalog identifies callback entry points and presentation text; it does not replace the callbacks themselves. The instruction-level Android runtime has not been modified.
