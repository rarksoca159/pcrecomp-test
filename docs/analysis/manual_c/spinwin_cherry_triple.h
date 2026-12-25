#ifndef SPINWIN_CHERRY_TRIPLE_H
#define SPINWIN_CHERRY_TRIPLE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_CHERRY_TRIPLE_REEL_COUNT 3U
#define SPINWIN_CHERRY_TRIPLE_ROWS 10U
#define SPINWIN_CHERRY_TRIPLE_SYMBOL_COUNT 30U
#define SPINWIN_CHERRY_TRIPLE_SWAP_COUNT 128U
#define SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT 384U
#define SPINWIN_CHERRY_TRIPLE_INITIAL_PLAYS 5U
#define SPINWIN_CHERRY_TRIPLE_SYMBOL_KIND_COUNT 5U

typedef enum SpinWinCherryTripleResult {
    SPINWIN_CHERRY_TRIPLE_OK = 0,
    SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT = 1,
    SPINWIN_CHERRY_TRIPLE_INVALID_RANDOM_VALUE = 2,
    SPINWIN_CHERRY_TRIPLE_OUT_OF_RANGE = 3,
    SPINWIN_CHERRY_TRIPLE_INVALID_SYMBOL = 4
} SpinWinCherryTripleResult;

typedef enum SpinWinCherryTriplePayoutKind {
    SPINWIN_CHERRY_TRIPLE_NO_PAYOUT = 0,
    SPINWIN_CHERRY_TRIPLE_ONE_SPECIAL = 1,
    SPINWIN_CHERRY_TRIPLE_TWO_SPECIAL = 2,
    SPINWIN_CHERRY_TRIPLE_THREE_SPECIAL = 3,
    SPINWIN_CHERRY_TRIPLE_MATCHED_TRIPLE = 4
} SpinWinCherryTriplePayoutKind;

typedef struct SpinWinCherryTripleStrip {
    uint8_t symbols[SPINWIN_CHERRY_TRIPLE_SYMBOL_COUNT];
} SpinWinCherryTripleStrip;

/*
 * Creates the 30 DWORD values observed at 0x004235F4:
 * two repetitions of [0,0,0,1,1,1,2,2,2,3,3,3,4,4,4].
 */
void spinwin_cherry_triple_init_strip(SpinWinCherryTripleStrip *strip);

/*
 * Replays the 128 original random swaps. Each iteration consumes three
 * random values: row A * 9.99, row B * 9.99, and reel column * 2.99.
 * The selected rows are swapped within that same reel column.
 */
SpinWinCherryTripleResult spinwin_cherry_triple_shuffle(
    SpinWinCherryTripleStrip *strip,
    const double random_values[SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT]);

/* Reads one of the 10 rows by reel (column) in the 10x3 strip. */
SpinWinCherryTripleResult spinwin_cherry_triple_get_symbol(
    const SpinWinCherryTripleStrip *strip,
    uint32_t row,
    uint32_t reel,
    uint8_t *symbol);

/*
 * Evaluates the three center-line reel symbols selected by the original
 * callback. Symbol 0 is the special payout symbol; IDs 1..4 pay only when
 * all three are identical.
 */
SpinWinCherryTripleResult spinwin_cherry_triple_evaluate_payout(
    const uint8_t reel_symbols[SPINWIN_CHERRY_TRIPLE_REEL_COUNT],
    uint32_t *credit_award,
    SpinWinCherryTriplePayoutKind *payout_kind);

#ifdef __cplusplus
}
#endif

#endif
