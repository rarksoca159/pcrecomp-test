#include "spinwin_matching_doors.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void zero_random_values(
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT])
{
    uint32_t i;
    for (i = 0U; i < SPINWIN_MATCHING_DOORS_RANDOM_COUNT; ++i) {
        random_units[i] = 0.0;
    }
}

static int match_pair(
    SpinWinMatchingDoorsState *state,
    uint32_t first,
    uint32_t second,
    uint32_t *extra_spins)
{
    CHECK(spinwin_matching_doors_pick(state, first) ==
          SPINWIN_MATCHING_DOORS_PICK_FIRST);
    CHECK(spinwin_matching_doors_pick(state, second) ==
          SPINWIN_MATCHING_DOORS_PICK_MATCH_PENDING);
    CHECK(spinwin_matching_doors_resolve_pair(state, extra_spins) ==
          ((state->matched_pairs + 1U == SPINWIN_MATCHING_DOORS_PAIRS) ?
           SPINWIN_MATCHING_DOORS_RESOLVE_GAME_COMPLETED :
           SPINWIN_MATCHING_DOORS_RESOLVE_MATCH_KEPT));
    return 0;
}

static int test_initial_deck_and_shuffle(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t i;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 0U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    for (i = 0U; i < SPINWIN_MATCHING_DOORS_COUNT; ++i) {
        CHECK(state.value[i] == i / 2U);
        CHECK(state.position_state[i] == 0U);
    }
    CHECK(state.first_index == -1);
    CHECK(state.second_index == -1);
    CHECK(state.mismatch_counter == 8);
    CHECK(spinwin_matching_doors_remaining(&state) == 16U);
    return 0;
}

static int test_special_pair_changes_by_mode(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t i;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 2U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(state.value[4] == 13U);
    CHECK(state.value[5] == 13U);
    CHECK(state.mismatch_counter == 3);
    for (i = 0U; i < SPINWIN_MATCHING_DOORS_COUNT; ++i) {
        CHECK(state.value[i] != 2U);
    }

    CHECK(spinwin_matching_doors_init(&state, 4U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(state.value[4] == 13U);
    CHECK(state.value[5] == 13U);
    CHECK(state.mismatch_counter == 8);
    return 0;
}

static int test_standard_mode_extra_spin_pair(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t extra_spins = 99U;
    uint32_t i;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 0U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);

    for (i = 0U; i < SPINWIN_MATCHING_DOORS_COUNT; i += 2U) {
        const SpinWinMatchingDoorsResolveResult expected =
            (i == 14U) ? SPINWIN_MATCHING_DOORS_RESOLVE_GAME_COMPLETED :
                         SPINWIN_MATCHING_DOORS_RESOLVE_MATCH_KEPT;
        CHECK(spinwin_matching_doors_pick(&state, i) ==
              SPINWIN_MATCHING_DOORS_PICK_FIRST);
        CHECK(spinwin_matching_doors_pick(&state, i + 1U) ==
              SPINWIN_MATCHING_DOORS_PICK_MATCH_PENDING);
        CHECK(spinwin_matching_doors_resolve_pair(&state, &extra_spins) ==
              expected);
        if (i == 8U) {
            CHECK(state.bonus_spin_pair_found == 1U);
        }
    }

    CHECK(state.finished == 1U);
    CHECK(extra_spins == 2U);
    CHECK(spinwin_matching_doors_remaining(&state) == 0U);
    CHECK(spinwin_matching_doors_pick(&state, 0U) ==
          SPINWIN_MATCHING_DOORS_PICK_FINISHED);
    return 0;
}

static int test_mismatch_reveals_again_and_decrements_counter(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t extra_spins = 0U;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 1U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(spinwin_matching_doors_pick(&state, 0U) ==
          SPINWIN_MATCHING_DOORS_PICK_FIRST);
    CHECK(spinwin_matching_doors_pick(&state, 2U) ==
          SPINWIN_MATCHING_DOORS_PICK_MISMATCH_PENDING);
    CHECK(spinwin_matching_doors_pick(&state, 1U) ==
          SPINWIN_MATCHING_DOORS_PICK_WAIT_FOR_RESOLUTION);
    CHECK(spinwin_matching_doors_remaining(&state) == 14U);

    CHECK(spinwin_matching_doors_resolve_pair(&state, &extra_spins) ==
          SPINWIN_MATCHING_DOORS_RESOLVE_MISMATCH_CLEARED);
    CHECK(state.mismatch_counter == 7);
    CHECK(state.first_index == -1 && state.second_index == -1);
    CHECK(state.position_state[0] == 0U);
    CHECK(state.position_state[2] == 0U);
    CHECK(spinwin_matching_doors_remaining(&state) == 16U);
    CHECK(spinwin_matching_doors_pick(&state, 0U) ==
          SPINWIN_MATCHING_DOORS_PICK_FIRST);
    return 0;
}

static int test_memory_mode_has_no_plus_two_pair(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t extra_spins = 0U;
    uint32_t i;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 2U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);

    for (i = 0U; i < SPINWIN_MATCHING_DOORS_COUNT; i += 2U) {
        CHECK(spinwin_matching_doors_pick(&state, i) ==
              SPINWIN_MATCHING_DOORS_PICK_FIRST);
        CHECK(spinwin_matching_doors_pick(&state, i + 1U) ==
              SPINWIN_MATCHING_DOORS_PICK_MATCH_PENDING);
        (void)spinwin_matching_doors_resolve_pair(&state, &extra_spins);
    }

    CHECK(state.finished == 1U);
    CHECK(state.bonus_spin_pair_found == 0U);
    CHECK(extra_spins == 0U);
    return 0;
}

static int test_option_spin_reward(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t spins = 5U, credits = 10U;
    uint32_t awarded_spins = 0U, awarded_credits = 0U;
    uint32_t i;
    SpinWinMatchingDoorsOptionUpdate result = SPINWIN_MATCHING_DOORS_OPTION_IDLE;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 0U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(spinwin_matching_doors_select_option(
              &state, SPINWIN_MATCHING_DOORS_OPTION_SPINS) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(state.option_timer == 0x2FFU);
    for (i = 0U; i < 511U; ++i) {
        result = spinwin_matching_doors_update_option(
            &state, &spins, &credits, &awarded_spins, &awarded_credits);
    }
    CHECK(result == SPINWIN_MATCHING_DOORS_OPTION_APPLIED);
    CHECK(awarded_spins == 3U);
    CHECK(awarded_credits == 0U);
    CHECK(spins == 8U);
    CHECK(credits == 10U);
    return 0;
}

static int test_option_credit_reward_by_mode(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    const uint32_t modes[] = {0U, 1U, 2U, 3U, 4U};
    const uint32_t expected[] = {2500U, 3500U, 1500U, 3500U, 3500U};
    uint32_t m;

    zero_random_values(random_units);
    for (m = 0U; m < 5U; ++m) {
        uint32_t spins = 0U, credits = 1U;
        uint32_t awarded_spins = 0U, awarded_credits = 0U;
        uint32_t i;
        SpinWinMatchingDoorsOptionUpdate result =
            SPINWIN_MATCHING_DOORS_OPTION_IDLE;

        CHECK(spinwin_matching_doors_init(
                  &state, modes[m], random_units) ==
              SPINWIN_MATCHING_DOORS_OK);
        CHECK(spinwin_matching_doors_select_option(
                  &state, SPINWIN_MATCHING_DOORS_OPTION_CREDITS) ==
              SPINWIN_MATCHING_DOORS_OK);
        for (i = 0U; i < 511U; ++i) {
            result = spinwin_matching_doors_update_option(
                &state, &spins, &credits, &awarded_spins, &awarded_credits);
        }
        CHECK(result == SPINWIN_MATCHING_DOORS_OPTION_APPLIED);
        CHECK(awarded_credits == expected[m]);
        CHECK(credits == expected[m] + 1U);
        CHECK(awarded_spins == 0U);
    }
    return 0;
}

static int test_fortune_mode_suppresses_three_spin_option(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t spins = 7U, credits = 0U;
    uint32_t awarded_spins = 0U, awarded_credits = 0U;
    uint32_t i;
    SpinWinMatchingDoorsOptionUpdate result = SPINWIN_MATCHING_DOORS_OPTION_IDLE;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 4U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(spinwin_matching_doors_select_option(
              &state, SPINWIN_MATCHING_DOORS_OPTION_SPINS) ==
          SPINWIN_MATCHING_DOORS_OK);
    for (i = 0U; i < 511U; ++i) {
        result = spinwin_matching_doors_update_option(
            &state, &spins, &credits, &awarded_spins, &awarded_credits);
    }
    CHECK(result == SPINWIN_MATCHING_DOORS_OPTION_APPLIED);
    CHECK(awarded_spins == 0U);
    CHECK(spins == 7U);
    return 0;
}

static int test_option_two_has_no_numeric_award(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t spins = 3U, credits = 4U;
    uint32_t awarded_spins = 0U, awarded_credits = 0U;
    uint32_t i;
    SpinWinMatchingDoorsOptionUpdate result = SPINWIN_MATCHING_DOORS_OPTION_IDLE;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(&state, 1U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(spinwin_matching_doors_select_option(
              &state, SPINWIN_MATCHING_DOORS_OPTION_OTHER) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(state.option_timer == 0x1FFU);
    for (i = 0U; i < 255U; ++i) {
        result = spinwin_matching_doors_update_option(
            &state, &spins, &credits, &awarded_spins, &awarded_credits);
    }
    CHECK(result == SPINWIN_MATCHING_DOORS_OPTION_APPLIED);
    CHECK(awarded_spins == 0U && awarded_credits == 0U);
    CHECK(spins == 3U && credits == 4U);
    return 0;
}

static int test_invalid_inputs(void)
{
    double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT];
    SpinWinMatchingDoorsState state;
    uint32_t spins = 0U, credits = 0U;
    uint32_t awarded_spins = 0U, awarded_credits = 0U;

    zero_random_values(random_units);
    CHECK(spinwin_matching_doors_init(NULL, 0U, random_units) ==
          SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT);
    CHECK(spinwin_matching_doors_init(&state, 0U, NULL) ==
          SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT);
    CHECK(spinwin_matching_doors_init(&state, 5U, random_units) ==
          SPINWIN_MATCHING_DOORS_INVALID_MODE);
    random_units[17] = 1.0;
    CHECK(spinwin_matching_doors_init(&state, 0U, random_units) ==
          SPINWIN_MATCHING_DOORS_INVALID_RANDOM);
    zero_random_values(random_units);

    CHECK(spinwin_matching_doors_pick(NULL, 0U) ==
          SPINWIN_MATCHING_DOORS_PICK_INVALID_ARGUMENT);
    CHECK(spinwin_matching_doors_init(&state, 0U, random_units) ==
          SPINWIN_MATCHING_DOORS_OK);
    CHECK(spinwin_matching_doors_pick(&state, 16U) ==
          SPINWIN_MATCHING_DOORS_PICK_OUT_OF_RANGE);
    CHECK(spinwin_matching_doors_resolve_pair(NULL, &awarded_spins) ==
          SPINWIN_MATCHING_DOORS_RESOLVE_INVALID);
    CHECK(spinwin_matching_doors_resolve_pair(&state, NULL) ==
          SPINWIN_MATCHING_DOORS_RESOLVE_INVALID);
    CHECK(spinwin_matching_doors_select_option(NULL,
              SPINWIN_MATCHING_DOORS_OPTION_SPINS) ==
          SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT);
    CHECK(spinwin_matching_doors_select_option(&state,
              (SpinWinMatchingDoorsOption)3) ==
          SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT);
    CHECK(spinwin_matching_doors_update_option(
              NULL, &spins, &credits, &awarded_spins, &awarded_credits) ==
          SPINWIN_MATCHING_DOORS_OPTION_INVALID);
    CHECK(spinwin_matching_doors_update_option(
              &state, NULL, &credits, &awarded_spins, &awarded_credits) ==
          SPINWIN_MATCHING_DOORS_OPTION_INVALID);
    return 0;
}

int main(void)
{
    CHECK(test_initial_deck_and_shuffle() == 0);
    CHECK(test_special_pair_changes_by_mode() == 0);
    CHECK(test_standard_mode_extra_spin_pair() == 0);
    CHECK(test_mismatch_reveals_again_and_decrements_counter() == 0);
    CHECK(test_memory_mode_has_no_plus_two_pair() == 0);
    CHECK(test_option_spin_reward() == 0);
    CHECK(test_option_credit_reward_by_mode() == 0);
    CHECK(test_fortune_mode_suppresses_three_spin_option() == 0);
    CHECK(test_option_two_has_no_numeric_award() == 0);
    CHECK(test_invalid_inputs() == 0);
    puts("SpinWin Matching Doors tests: PASS");
    return 0;
}
