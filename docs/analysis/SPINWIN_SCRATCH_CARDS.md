# Game03 Scratch Cards: card deck, matching and prizes

## Source callback and phases

The Game03 resource callback is 0x00405290. Its first argument selects three paths:

- Event 0 initializes the 16 card values, performs the shuffle, and clears the two match-index fields.
- Event 1 processes reveal animation, checks revealed cards for a matching value, handles card hit testing, awards the prize, and advances the result display timer.
- Event 2 draws the card board and its scratch/reveal presentation. It reads the values and state prepared by the other paths; the C extraction does not reproduce drawing.

The resource catalog identifies Game03 as Scratch Cards and embeds the instruction: click boxes and find two numbers of the same kind. The five advertised awards are 10, 250, 1,250, 2,500 and 5,000 credits.

## Object fields

Offsets below are relative to the callback's game-object pointer.

| Offset | Observed role |
|---:|---|
| +0x74, +0x78 | Board position values used when calculating card positions. |
| +0xB8..+0xC7 | Sixteen per-card reveal-state bytes. A successful hit changes the selected byte from 0 to 1. |
| +0xC8..+0xD7 | Sixteen card-value bytes, one value per position. |
| +0xD8..+0x117 | Sixteen per-card animation floats, advanced while the corresponding reveal-state byte is 1. |
| +0x118 | First matching card index; initialized to -1. |
| +0x11C | Second matching card index; initialized to -1. |
| +0x120 | Result-display tick counter, advanced after a match. |
| +0xDC | Conditional flag read by an extra automatic-reveal branch. Its source/meaning is not established by this callback. |

The callback does not explicitly clear the reveal-state bytes or the animation floats during event 0. A fresh zero-initialized game object is expected. The standalone C state initializer zeroes its host-side arrays to model that fresh-object case.

## Original deck setup and shuffle

The initial card values are written as four groups:

- Positions 0–3 receive value 0.
- Positions 4–7 receive value 1.
- Positions 8–11 receive value 2.
- Positions 12–15 receive value 3.

The callback then applies four explicit overrides:

- Position 3 becomes value 2.
- Position 4 becomes value 3.
- Positions 14 and 15 become value 4.

Before shuffling, the category counts are therefore 3, 3, 5, 3 and 2 for values 0 through 4.

The game makes 128 independent pair swaps. Each swap obtains two random values, scales each by 16, converts each to an integer by truncation, and swaps the two indexed card values. That consumes 256 random values. It is not a Fisher–Yates shuffle. The conversion helper at 0x004142EC temporarily selects the x87 round-toward-zero mode before its FISTP conversion, so the resulting indexes are truncated rather than rounded to the nearest integer.

The manual C initializer accepts those 256 random values as inputs. This makes the shuffle deterministic in tests while preserving the original swap order.

## Reveal and matching rules

A successful card hit changes its reveal-state byte at +0xB8+index from 0 to 1. The revealed value is left visible; this is not a conventional memory game where an unmatched pair is flipped back over. Already-revealed positions are skipped by subsequent hit tests.

The hit-test path uses a 4-by-4 board. Its card rectangles are 0x2A by 0x22 (42 by 34) pixels, with a 0x2E (46-pixel) step between positions.

While no winning pair has been recorded, event 1 scans all sixteen reveal-state bytes. It uses nested loops in ascending index order:

1. Choose the first revealed position, from 0 through 15.
2. Search positions 0 through 15 for another revealed position with a different index.
3. Compare their card-value bytes.
4. On the first equal pair, store the two indexes at +0x118 and +0x11C and award the prize for that value.

Consequently, if more than two revealed cards share the same value, the pair recorded is the first pair encountered by the ascending nested scan. Once a match is recorded, further scratching is blocked by the result state.

## Prize mapping and result timing

| Card value | Credit award |
|---:|---:|
| 0 | 10 |
| 1 | 250 |
| 2 | 1,250 |
| 3 | 2,500 |
| 4 | 5,000 |

The award is added to the global bonus-credit accumulator at 0x008EAD08. The match-detection path adds it once, then switches to the result state.

On subsequent event-1 updates, +0x120 increments once per call. The callback triggers a result sound when the counter reaches 150. It leaves the result state active through 380; when the counter becomes greater than 380 (the 381st result update), it invokes the game-result helper and returns.

These are update counts, not a guaranteed wall-clock duration. The callback also advances per-card animation floats and includes sound/render effects that the standalone state module intentionally does not emulate.

## Conditional automatic-reveal branch

If the +0xDC flag is nonzero, event 1 takes a separate path before ordinary pair checking. It scans positions in ascending order for the first unrevealed card whose value is 0, reveals it, sets the enclosing object's +0x1C field to 0x40, and adds 100 credits. If no such card remains, the callback clears +0xDC and invokes a helper. This callback does not show where +0xDC is set, so the branch is documented but is not exposed as a normal player action in the standalone C module.

## C extraction and verification

- spinwin_scratch_cards_init reproduces the four initial value groups, four overrides, and 128 random pair swaps.
- spinwin_scratch_cards_reveal changes one hidden position to revealed and rejects repeat selections.
- spinwin_scratch_cards_update reproduces ascending-index match selection, the five-value prize lookup, tick-150 result sound signal, and completion after tick 380.
- The tests cover deck contents/counts, deterministic swap indexing, permanent reveals, matching order, all five payouts, result timing, and invalid input.

The C files under manual_c are analysis-only host-side logic. They are not linked into the Android build and do not replace the original callback. Card drawing, scratch animation, hit-testing geometry, audio calls, the +0xDC automatic-reveal trigger, and the Android runtime remain separate.

## Evidence addresses

- 0x00405290 — Game03 callback.
- 0x0040F2B0 — unit-random helper used by the shuffle.
- 0x004142EC — floating-point-to-integer conversion helper.
- 0x0040B6B0 — card rectangle hit test.
- 0x008EAD08 — bonus-credit accumulator.
- 0x00423B84 — Game03 instruction text.
