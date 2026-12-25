#include "spinwin_cherry_triple.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void fill_noop_swaps(double random_values[
    SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT])
{
    uint32_t i;

    for (i = 0U; i < SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT; ++i) {
        random_values[i] = 0.0;
    }
}

static int test_initial_30_symbol_strip(void)
{
    SpinWinCherryTripleStrip strip;
    uint32_t counts[SPINWIN_CHERRY_TRIPLE_SYMBOL_KIND_COUNT] = {0U};
    uint32_t i;

    spinwin_cherry_triple_init_strip(&strip);
    for (i = 0U; i < SPINWIN_CHERRY_TRIPLE_SYMBOL_COUNT; ++i) {
        CHECK(strip.symbols[i] == (uint8_t)((i / 3U) % 5U));
        ++counts[strip.symbols[i]];
    }
    for (i = 0U; i < SPINWIN_CHERRY_TRIPLE_SYMBOL_KIND_COUNT; ++i) {
        CHECK(counts[i] == 6U);
    }
    return 0;
}

static int test_swaps_stay_within_one_reel_column(void)
{
    SpinWinCherryTripleStrip strip;
    SpinWinCherryTripleStrip before;
    double random_values[SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT];
    uint32_t reel;
    uint32_t symbol;

    spinwin_cherry_triple_init_strip(&strip);
    before = strip;
    fill_noop_swaps(random_values);

    /* First swap: rows 1 and 2, reel 1. All later swaps are row 0/reel 0 no-ops. */
    random_values[0] = 0.15; /* trunc(0.15 * 9.99) = 1. */
    random_values[1] = 0.25; /* trunc(0.25 * 9.99) = 2. */
    random_values[2] = 0.50; /* trunc(0.50 * 2.99) = 1. */

    CHECK(spinwin_cherry_triple_shuffle(&strip, random_values) ==
          SPINWIN_CHERRY_TRIPLE_OK);
    CHECK(strip.symbols[1U * 3U + 1U] == before.symbols[2U * 3U + 1U]);
    CHECK(strip.symbols[2U * 3U + 1U] == before.symbols[1U * 3U + 1U]);

    for (reel = 0U; reel < SPINWIN_CHERRY_TRIPLE_REEL_COUNT; ++reel) {
        uint32_t counts[SPINWIN_CHERRY_TRIPLE_SYMBOL_KIND_COUNT] = {0U};
        for (symbol = 0U; symbol < SPINWIN_CHERRY_TRIPLE_ROWS; ++symbol) {
            ++counts[strip.symbols[symbol * 3U + reel]];
        }
        for (symbol = 0U; symbol < SPINWIN_CHERRY_TRIPLE_SYMBOL_KIND_COUNT;
             ++symbol) {
            CHECK(counts[symbol] == 2U);
        }
    }
    return 0;
}

static int test_symbol_lookup_and_invalid_inputs(void)
{
    SpinWinCherryTripleStrip strip;
    uint8_t symbol = 0xFFU;
    double random_values[SPINWIN_CHERRY_TRIPLE_RANDOM_VALUE_COUNT];

    spinwin_cherry_triple_init_strip(&strip);
    CHECK(spinwin_cherry_triple_get_symbol(&strip, 9U, 2U, &symbol) ==
          SPINWIN_CHERRY_TRIPLE_OK);
    CHECK(symbol == 4U);
    CHECK(spinwin_cherry_triple_get_symbol(&strip, 10U, 0U, &symbol) ==
          SPINWIN_CHERRY_TRIPLE_OUT_OF_RANGE);
    CHECK(spinwin_cherry_triple_get_symbol(&strip, 0U, 3U, &symbol) ==
          SPINWIN_CHERRY_TRIPLE_OUT_OF_RANGE);
    CHECK(spinwin_cherry_triple_get_symbol(NULL, 0U, 0U, &symbol) ==
          SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT);
    CHECK(spinwin_cherry_triple_get_symbol(&strip, 0U, 0U, NULL) ==
          SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT);

    fill_noop_swaps(random_values);
    CHECK(spinwin_cherry_triple_shuffle(NULL, random_values) ==
          SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT);
    CHECK(spinwin_cherry_triple_shuffle(&strip, NULL) ==
          SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT);
    random_values[100] = NAN;
    CHECK(spinwin_cherry_triple_shuffle(&strip, random_values) ==
          SPINWIN_CHERRY_TRIPLE_INVALID_RANDOM_VALUE);
    return 0;
}

static int test_all_payout_combinations(void)
{
    uint8_t symbols[SPINWIN_CHERRY_TRIPLE_REEL_COUNT];
    uint32_t a;
    uint32_t b;
    uint32_t c;

    for (a = 0U; a < 5U; ++a) {
        for (b = 0U; b < 5U; ++b) {
            for (c = 0U; c < 5U; ++c) {
                uint32_t expected_award;
                uint32_t zeros = (a == 0U) + (b == 0U) + (c == 0U);
                uint32_t award = UINT32_MAX;
                SpinWinCherryTriplePayoutKind kind =
                    SPINWIN_CHERRY_TRIPLE_MATCHED_TRIPLE;
                SpinWinCherryTriplePayoutKind expected_kind;

                symbols[0] = (uint8_t)a;
                symbols[1] = (uint8_t)b;
                symbols[2] = (uint8_t)c;

                if (zeros == 3U) {
                    expected_award = 2500U;
                    expected_kind = SPINWIN_CHERRY_TRIPLE_THREE_SPECIAL;
                } else if (zeros == 2U) {
                    expected_award = 1000U;
                    expected_kind = SPINWIN_CHERRY_TRIPLE_TWO_SPECIAL;
                } else if (zeros == 1U) {
                    expected_award = 500U;
                    expected_kind = SPINWIN_CHERRY_TRIPLE_ONE_SPECIAL;
                } else if (a == b && b == c) {
                    expected_award = 1500U;
                    expected_kind = SPINWIN_CHERRY_TRIPLE_MATCHED_TRIPLE;
                } else {
                    expected_award = 0U;
                    expected_kind = SPINWIN_CHERRY_TRIPLE_NO_PAYOUT;
                }

                CHECK(spinwin_cherry_triple_evaluate_payout(
                          symbols, &award, &kind) == SPINWIN_CHERRY_TRIPLE_OK);
                CHECK(award == expected_award);
                CHECK(kind == expected_kind);
            }
        }
    }
    return 0;
}

static int test_invalid_payout_inputs(void)
{
    const uint8_t valid[SPINWIN_CHERRY_TRIPLE_REEL_COUNT] = {0U, 1U, 2U};
    const uint8_t invalid[SPINWIN_CHERRY_TRIPLE_REEL_COUNT] = {0U, 1U, 5U};
    uint32_t award = 123U;
    SpinWinCherryTriplePayoutKind kind = SPINWIN_CHERRY_TRIPLE_NO_PAYOUT;

    CHECK(spinwin_cherry_triple_evaluate_payout(
              NULL, &award, &kind) == SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT);
    CHECK(spinwin_cherry_triple_evaluate_payout(
              valid, NULL, &kind) == SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT);
    CHECK(spinwin_cherry_triple_evaluate_payout(
              valid, &award, NULL) == SPINWIN_CHERRY_TRIPLE_INVALID_ARGUMENT);
    CHECK(spinwin_cherry_triple_evaluate_payout(
              invalid, &award, &kind) == SPINWIN_CHERRY_TRIPLE_INVALID_SYMBOL);
    return 0;
}

int main(void)
{
    CHECK(test_initial_30_symbol_strip() == 0);
    CHECK(test_swaps_stay_within_one_reel_column() == 0);
    CHECK(test_symbol_lookup_and_invalid_inputs() == 0);
    CHECK(test_all_payout_combinations() == 0);
    CHECK(test_invalid_payout_inputs() == 0);
    puts("SpinWin Cherry Triple tests: PASS");
    return 0;
}
