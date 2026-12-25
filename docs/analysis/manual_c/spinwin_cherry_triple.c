#include "spinwin_cherry_triple.h"

#include <math.h>
#include <stddef.h>

static int valid_random(double value)
{
    return isfinite(value) && value >= 0.0 && value < 1.0;
}

void spinwin_cherry_triple_init_strip(SpinWinCherryTripleStrip *strip)
{
    uint32_t row;
    uint32_t reel;

    if (strip == NULL) {
        return;
    }

    for (row = 0U; row < SPINWIN_CHERRY_TRIPLE_ROWS; ++row) {
        uint8_t value = (uint8_t)(row % SPINWIN_CHERRY_TRIPLE_SYMBOL_KIND_COUNT);
        for (reel = 0U; reel < SPINWIN_CHERRY_TRIPLE_REEL_COUNT; ++reel) {
            strip->symbols[row * SPINWIN_CHERRY_TRIPLE_REEL_COUNT + reel] = value;
        }
    }
}

SpinWinCherryTripleResult spinwin_cherry_triple_shuffle(
    SpinWinCherryTripleStrip *strip,
    const double random_values[SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT])
{
    uint32_t swap_index;

    if (strip == NULL || random_values == NULL) {
        return SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT;
    }

    for (swap_index = 0U; swap_index < SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT;
         ++swap_index) {
        if (!valid_random(random_values[swap_index])) {
            return SPINWIN_CHERRY_TRIPLE_INVALID_RANDOM_VALUE;
        }
    }

    for (swap_index = 0U; swap_index < SPINWIN_CHERRY_TRIPLE_SWAP_COUNT;
         ++swap_index) {
        const uint32_t random_base = swap_index * 3U;
        const uint32_t row_a =
            (uint32_t)trunc(random_values[random_base] * 9.99);
        const uint32_t row_b =
            (uint32_t)trunc(random_values[random_base + 1U] * 9.99);
        const uint32_t reel =
            (uint32_t)trunc(random_values[random_base + 2U] * 2.99);
        const uint32_t index_a =
            row_a * SPINWIN_CHERRY_TRIPLE_REEL_COUNT + reel;
        const uint32_t index_b =
            row_b * SPINWIN_CHERRY_TRIPLE_REEL_COUNT + reel;
        uint8_t temporary;

        temporary = strip->symbols[index_a];
        strip->symbols[index_a] = strip->symbols[index_b];
        strip->symbols[index_b] = temporary;
    }

    return SPINWIN_CHERRY_TRIPLE_OK;
}

SpinWinCherryTripleResult spinwin_cherry_triple_get_symbol(
    const SpinWinCherryTripleStrip *strip,
    uint32_t row,
    uint32_t reel,
    uint8_t *symbol)
{
    if (strip == NULL || symbol == NULL) {
        return SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT;
    }
    if (row >= SPINWIN_CHERRY_TRIPLE_ROWS ||
        reel >= SPINWIN_CHERRY_TRIPLE_REEL_COUNT) {
        return SPINWIN_CHERRY_TRIPLE_OUT_OF_RANGE;
    }

    *symbol = strip->symbols[row * SPINWIN_CHERRY_TRIPLE_REEL_COUNT + reel];
    return SPINWIN_CHERRY_TRIPLE_OK;
}

SpinWinCherryTripleResult spinwin_cherry_triple_evaluate_payout(
    const uint8_t reel_symbols[SPINWIN_CHERRY_TRIPLE_REEL_COUNT],
    uint32_t *credit_award,
    SpinWinCherryTriplePayoutKind *payout_kind)
{
    uint32_t special_count = 0U;
    uint32_t i;

    if (reel_symbols == NULL || credit_award == NULL || payout_kind == NULL) {
        return SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT;
    }

    for (i = 0U; i < SPINWIN_CHERRY_TRIPLE_REEL_COUNT; ++i) {
        if (reel_symbols[i] >= SPINWIN_CHERRY_TRIPLE_SYMBOL_KIND_COUNT) {
            return SPINWIN_CHERRY_TRIPLE_INVALID_SYMBOL;
        }
        if (reel_symbols[i] == 0U) {
            ++special_count;
        }
    }

    *credit_award = 0U;
    *payout_kind = SPINWIN_CHERRY_TRIPLE_NO_PAYOUT;

    switch (special_count) {
    case 3U:
        *credit_award = 2500U;
        *payout_kind = SPINWIN_CHERRY_TRIPLE_THREE_SPECIAL;
        break;
    case 2U:
        *credit_award = 1000U;
        *payout_kind = SPINWIN_CHERRY_TRIPLE_TWO_SPECIAL;
        break;
    case 1U:
        *credit_award = 500U;
        *payout_kind = SPINWIN_CHERRY_TRIPLE_ONE_SPECIAL;
        break;
    case 0U:
        if (reel_symbols[0] == reel_symbols[1] &&
            reel_symbols[1] == reel_symbols[2]) {
            *credit_award = 1500U;
            *payout_kind = SPINWIN_CHERRY_TRIPLE_MATCHED_TRIPLE;
        }
        break;
    default:
        return SPINWIN_CHERRY_TRIPLE_INVALID_SYMBOL;
    }

    return SPINWIN_CHERRY_TRIPLE_OK;
}
