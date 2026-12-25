#include "spinwin_scratch_cards.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void fill_randoms(double randoms[SPINWIN_SCRATCH_RANDOM_COUNT],
                         double value)
{
    uint32_t i;

    for (i = 0U; i < SPINWIN_SCRATCH_RANDOM_COUNT; ++i) {
        randoms[i] = value;
    }
}

static int init_unshuffled(SpinWinScratchCardsState *state)
{
    double randoms[SPINWIN_SCRATCH_RANDOM_COUNT];

    fill_randoms(randoms, 0.0);
    return spinwin_scratch_cards_init(state, randoms) ==
                   SPINWIN_SCRATCH_CARDS_OK
               ? 0
               : 1;
}

static int test_initial_values_and_shuffle(void)
{
    static const uint8_t expected[SPINWIN_SCRATCH_CARD_COUNT] = {
        0U, 0U, 0U, 2U, 3U, 1U, 1U, 1U,
        2U, 2U, 2U, 2U, 3U, 3U, 4U, 4U
    };
    SpinWinScratchCardsState state;
    double randoms[SPINWIN_SCRATCH_RANDOM_COUNT];
    uint32_t counts[5] = {0U, 0U, 0U, 0U, 0U};
    uint32_t i;

    fill_randoms(randoms, 0.0);
    CHECK(spinwin_scratch_cards_init(&state, randoms) ==
          SPINWIN_SCRATCH_CARDS_OK);
    CHECK(state.matched_first == -1 && state.matched_second == -1);
    CHECK(state.result_ticks == 0U && state.award == 0U);
    for (i = 0U; i < SPINWIN_SCRATCH_CARD_COUNT; ++i) {
        CHECK(state.card_value[i] == expected[i]);
        CHECK(state.revealed[i] == 0U);
        ++counts[state.card_value[i]];
    }
    CHECK(counts[0] == 3U);
    CHECK(counts[1] == 3U);
    CHECK(counts[2] == 5U);
    CHECK(counts[3] == 3U);
    CHECK(counts[4] == 2U);

    /* One 0<->15 swap followed by 127 self-swaps verifies pair indexing. */
    fill_randoms(randoms, 0.0);
    randoms[1] = 0.999999;
    CHECK(spinwin_scratch_cards_init(&state, randoms) ==
          SPINWIN_SCRATCH_CARDS_OK);
    CHECK(state.card_value[0] == 4U);
    CHECK(state.card_value[15] == 0U);
    return 0;
}

static int test_permanent_reveals_and_match_order(void)
{
    SpinWinScratchCardsState state;

    CHECK(init_unshuffled(&state) == 0);
    CHECK(spinwin_scratch_cards_reveal(&state, 2U) ==
          SPINWIN_SCRATCH_CARDS_OK);
    CHECK(spinwin_scratch_cards_update(&state) == SPINWIN_SCRATCH_UPDATE_IDLE);
    CHECK(spinwin_scratch_cards_reveal(&state, 0U) ==
          SPINWIN_SCRATCH_CARDS_OK);
    CHECK(state.revealed[2] == 1U && state.revealed[0] == 1U);
    CHECK(spinwin_scratch_cards_update(&state) ==
          SPINWIN_SCRATCH_UPDATE_MATCH_FOUND);
    /* The original nested scan selects the lowest matching index first. */
    CHECK(state.matched_first == 0);
    CHECK(state.matched_second == 2);
    CHECK(state.award == 10U);
    CHECK(spinwin_scratch_cards_reveal(&state, 1U) ==
          SPINWIN_SCRATCH_CARDS_ALREADY_RESOLVED);
    return 0;
}

static int test_all_five_prize_values(void)
{
    static const uint32_t indices[5][2] = {
        {0U, 1U}, {5U, 6U}, {8U, 9U}, {12U, 13U}, {14U, 15U}
    };
    static const uint32_t prizes[5] = {
        10U, 250U, 1250U, 2500U, 5000U
    };
    uint32_t value;

    for (value = 0U; value < 5U; ++value) {
        SpinWinScratchCardsState state;

        CHECK(init_unshuffled(&state) == 0);
        CHECK(spinwin_scratch_cards_reveal(&state, indices[value][0]) ==
              SPINWIN_SCRATCH_CARDS_OK);
        CHECK(spinwin_scratch_cards_reveal(&state, indices[value][1]) ==
              SPINWIN_SCRATCH_CARDS_OK);
        CHECK(spinwin_scratch_cards_update(&state) ==
              SPINWIN_SCRATCH_UPDATE_MATCH_FOUND);
        CHECK(state.award == prizes[value]);
    }
    CHECK(spinwin_scratch_cards_prize_for_value(5U) == 0U);
    return 0;
}

static int test_result_delay(void)
{
    SpinWinScratchCardsState state;
    uint32_t tick;

    CHECK(init_unshuffled(&state) == 0);
    CHECK(spinwin_scratch_cards_reveal(&state, 0U) ==
          SPINWIN_SCRATCH_CARDS_OK);
    CHECK(spinwin_scratch_cards_reveal(&state, 1U) ==
          SPINWIN_SCRATCH_CARDS_OK);
    CHECK(spinwin_scratch_cards_update(&state) ==
          SPINWIN_SCRATCH_UPDATE_MATCH_FOUND);

    for (tick = 1U; tick < SPINWIN_SCRATCH_RESULT_SOUND_TICK; ++tick) {
        CHECK(spinwin_scratch_cards_update(&state) ==
              SPINWIN_SCRATCH_UPDATE_IDLE);
    }
    CHECK(state.result_ticks == 149U);
    CHECK(spinwin_scratch_cards_update(&state) ==
          SPINWIN_SCRATCH_UPDATE_RESULT_SOUND);
    CHECK(state.result_ticks == 150U);

    for (tick = 151U; tick <= SPINWIN_SCRATCH_RESULT_END_TICK; ++tick) {
        CHECK(spinwin_scratch_cards_update(&state) ==
              SPINWIN_SCRATCH_UPDATE_IDLE);
    }
    CHECK(state.result_ticks == 380U);
    CHECK(spinwin_scratch_cards_update(&state) ==
          SPINWIN_SCRATCH_UPDATE_FINISHED);
    CHECK(state.result_ticks == 381U);
    CHECK(spinwin_scratch_cards_update(&state) ==
          SPINWIN_SCRATCH_UPDATE_FINISHED);
    return 0;
}

static int test_input_validation(void)
{
    SpinWinScratchCardsState state;
    double randoms[SPINWIN_SCRATCH_RANDOM_COUNT];

    fill_randoms(randoms, 0.0);
    CHECK(spinwin_scratch_cards_init(NULL, randoms) ==
          SPINWIN_SCRATCH_CARDS_INVALID_ARGUMENT);
    CHECK(spinwin_scratch_cards_init(&state, NULL) ==
          SPINWIN_SCRATCH_CARDS_INVALID_ARGUMENT);
    randoms[17] = 1.0;
    CHECK(spinwin_scratch_cards_init(&state, randoms) ==
          SPINWIN_SCRATCH_CARDS_INVALID_RANDOM);
    randoms[17] = NAN;
    CHECK(spinwin_scratch_cards_init(&state, randoms) ==
          SPINWIN_SCRATCH_CARDS_INVALID_RANDOM);

    CHECK(init_unshuffled(&state) == 0);
    CHECK(spinwin_scratch_cards_update(NULL) ==
          SPINWIN_SCRATCH_UPDATE_INVALID_ARGUMENT);
    CHECK(spinwin_scratch_cards_reveal(NULL, 0U) ==
          SPINWIN_SCRATCH_CARDS_INVALID_ARGUMENT);
    CHECK(spinwin_scratch_cards_reveal(&state, 16U) ==
          SPINWIN_SCRATCH_CARDS_OUT_OF_RANGE);
    CHECK(spinwin_scratch_cards_reveal(&state, 0U) ==
          SPINWIN_SCRATCH_CARDS_OK);
    CHECK(spinwin_scratch_cards_reveal(&state, 0U) ==
          SPINWIN_SCRATCH_CARDS_ALREADY_REVEALED);
    return 0;
}

int main(void)
{
    CHECK(test_initial_values_and_shuffle() == 0);
    CHECK(test_permanent_reveals_and_match_order() == 0);
    CHECK(test_all_five_prize_values() == 0);
    CHECK(test_result_delay() == 0);
    CHECK(test_input_validation() == 0);
    puts("SpinWin scratch-cards tests: PASS");
    return 0;
}
