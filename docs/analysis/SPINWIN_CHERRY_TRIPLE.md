# Spin & Win — Cherry Triple reel strip and shuffle

> Game06 callback: `sub_004064A0`. This note reconstructs the 30-symbol reel-strip initialization, 128 random swaps, selected result row, and complete numeric payout table. The full animation/UI/audio callback remains separate.

## Initial strip at 0x004235F4

The executable contains 30 DWORD symbol values beginning at `0x004235F4`. The sequence is:

`[0,0,0, 1,1,1, 2,2,2, 3,3,3, 4,4,4, 0,0,0, 1,1,1, 2,2,2, 3,3,3, 4,4,4]`

This is a 10-row × 3-reel matrix in row-major order. Each row contains one value for each reel; each reel column initially contains two copies of symbol IDs 0, 1, 2, 3, and 4.

The renderer reads the same matrix through three adjacent base pointers:

- Reel/group value 0: `0x004235F4`
- Next value: `0x004235F8`
- Third value: `0x004235FC`

The draw loop uses 12-byte row steps (three DWORDs), wraps at 0x78 bytes (30 DWORDs), and repeats the 10-row strip for the visible reel animation.

## Original 128-swap shuffle

The initialization/update path at `0x00406595` performs 128 pair swaps. Every iteration consumes three random floating-point values and converts them with `sub_004142EC`, which truncates toward zero:

```c
row_a = trunc(random_a * 9.99);  /* 0..9 */
row_b = trunc(random_b * 9.99);  /* 0..9 */
reel  = trunc(random_reel * 2.99); /* 0..2 */

swap(symbols[row_a * 3 + reel],
     symbols[row_b * 3 + reel]);
```

Important detail: both row indices use the **same** selected reel index. Each swap is therefore confined to one of the three reel columns. It does not move a symbol from one reel to another. After 128 swaps each reel still contains exactly two copies of each symbol ID 0–4, but in a randomized order.

The two scale constants are stored as doubles at `0x0041D3A8` (9.99) and `0x0041D3A0` (2.99). The common x87 conversion helper at `0x004142EC` saves the current control word, forces truncate mode for `FISTP`, and restores the original control word.

## Selected result row and payout table

After the strip has been shuffled, the callback reads the three DWORDs at `0x00423600`, `0x00423604`, and `0x00423608`. These are strip elements 3, 4, and 5: row index 1 (the second row) across the three reels. The values are compared as symbol IDs 0 through 4.

The assembly's payout branches at `0x004066D5`–`0x00406915` implement the following exhaustive table:

| Selected symbols | Credits added to `0x008EAD08` |
|---|---:|
| Three symbol-0 values | 2,500 |
| Exactly two symbol-0 values | 1,000 |
| Exactly one symbol-0 value | 500 |
| Three identical symbol-1 values | 1,500 |
| Three identical symbol-2 values | 1,500 |
| Three identical symbol-3 values | 1,500 |
| Three identical symbol-4 values | 1,500 |
| Every other combination | 0 |

Two matching nonzero symbols do not award a prize unless the third symbol completes the same triple. Symbol IDs are kept numeric here; this analysis does not assign them fruit names based solely on the game title.

The four credit increments are visible as immediate additions to the bonus-credit global: `0x9C4` (2,500), `0x5DC` (1,500), `0x3E8` (1,000), and `0x1F4` (500). The same branches invoke the corresponding sound/resource handles after updating the credit accumulator.

The C payout helper evaluates the 3-symbol combination independently from strip shuffling. This makes all 125 possible symbol triples testable and keeps the reward result separate from the original UI/audio callback.

## Five-play counter

The event-0 setup stores 5 at object offset `+0xD0` and sets the current phase/state fields. When a play is completed, the update path decrements `+0xD0` and displays these exact strings:

| Remaining plays | String VA | Text |
|---:|---:|---|
| 4 | `0x00423D1C` | `4 PLAYS LEFT` |
| 3 | `0x00423D0C` | `3 PLAYS LEFT` |
| 2 | `0x00423CFC` | `2 PLAYS LEFT` |
| 1 | `0x00423CF0` | `1 PLAY LEFT` |
| 0 | `0x00423CE0` | `NO MORE PLAYS` |

The zero-plays branch calls the common completion/phase routine at `0x00404370`.

## Readable C extraction

- [spinwin_cherry_triple.h](manual_c/spinwin_cherry_triple.h)
- [spinwin_cherry_triple.c](manual_c/spinwin_cherry_triple.c)
- [test_spinwin_cherry_triple.c](manual_c/test_spinwin_cherry_triple.c)

The C module creates the original 30-symbol strip, applies the same 128 row-pair swaps within the selected reel column, provides a bounds-checked row/reel lookup, and evaluates the selected three-symbol combination. Its tests verify the original strip, deterministic swaps, per-reel symbol frequencies, and all 125 possible payout combinations.

This is not a complete replacement for the Game06 callback. The callback still owns reel animation, stop/selection state, UI text, sound dispatch, and the five-play counter. Those effects remain in the instruction-level runtime.
