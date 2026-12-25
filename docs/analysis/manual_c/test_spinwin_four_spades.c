#include "spinwin_four_spades.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static void fill_random_values(
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT],
    uint32_t line)
{
    uint32_t i;

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        random_values[i] = 0.8;
    }
    random_values[SPINWIN_FOUR_SPADES_CELL_COUNT] =
        ((double)line + 0.5) / 7.99;
}

static int test_every_column_and_row(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    uint32_t line;
    uint32_t i;

    for (line = 0U; line < 8U; ++line) {
        SpinWinFourSpadesBoard board;
        uint32_t spade_count = 0U;

        fill_random_values(random_values, line);
        CHECK(spinwin_four_spades_build_board(random_values, &board) ==
              SPINWIN_FOUR_SPADES_OK);
        CHECK(board.selected_line == line);

        if (line < 4U) {
            uint32_t row;
            CHECK(board.orientation == SPINWIN_FOUR_SPADES_COLUMN);
            CHECK(board.line_index == line);
            for (row = 0U; row < 4U; ++row) {
                CHECK(board.cells[line + row * 4U] ==
                      SPINWIN_FOUR_SPADES_SPADE_VALUE);
            }
        } else {
            uint32_t column;
            CHECK(board.orientation == SPINWIN_FOUR_SPADES_ROW);
            CHECK(board.line_index == line - 4U);
            for (column = 0U; column < 4U; ++column) {
                CHECK(board.cells[(line - 4U) * 4U + column] ==
                      SPINWIN_FOUR_SPADES_SPADE_VALUE);
            }
        }

        for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
            if (board.cells[i] == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
                ++spade_count;
            } else {
                CHECK(board.cells[i] == 0U || board.cells[i] == 2U ||
                      board.cells[i] == 3U);
            }
        }
        CHECK(spade_count == SPINWIN_FOUR_SPADES_SPADE_COUNT);
    }
    return 0;
}

static int test_tile_one_is_reserved_for_spades(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    SpinWinFourSpadesBoard board;
    uint32_t i;

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        random_values[i] = 0.4; /* trunc(0.4 * 2.99) == 1 -> remap to 3. */
    }
    random_values[16] = 0.01; /* First column. */

    CHECK(spinwin_four_spades_build_board(random_values, &board) ==
          SPINWIN_FOUR_SPADES_OK);
    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        if (i % 4U == 0U) {
            CHECK(board.cells[i] == 1U);
        } else {
            CHECK(board.cells[i] == 3U);
        }
    }
    return 0;
}

static int test_first_four_picks_trigger_maximum_reward(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    SpinWinFourSpadesGame game;
    uint32_t spade_picks = 0U;
    uint32_t i;
    uint32_t credits = 0U;
    uint32_t awarded = 0U;
    uint32_t reward_index = 0U;

    fill_random_values(random_values, 0U);
    CHECK(spinwin_four_spades_init_game(random_values, &game) ==
          SPINWIN_FOUR_SPADES_OK);
    CHECK(spinwin_four_spades_remaining_unlit(&game) == 16U);

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        if (game.board.cells[i] == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
            CHECK(spinwin_four_spades_pick(&game, i) ==
                  SPINWIN_FOUR_SPADES_PICK_SPADE);
            ++spade_picks;
        } else {
            CHECK(spinwin_four_spades_pick(&game, i) ==
                  SPINWIN_FOUR_SPADES_PICK_ORDINARY);
        }

        if (spade_picks == SPINWIN_FOUR_SPADES_SPADE_COUNT) {
            break;
        }
    }

    CHECK(spinwin_four_spades_count_picked_spades(&game) == 4U);
    CHECK(spinwin_four_spades_remaining_unlit(&game) == 12U);
    CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_REWARD_STARTED);
    CHECK(awarded == 0U);
    CHECK(credits == 0U);

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        if (game.picked[i] == 0U) {
            CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
                  SPINWIN_FOUR_SPADES_UPDATE_BUTTON_REVEALED);
            CHECK(game.bonus_revealed[i] == 1U);
            CHECK(awarded == 150U);
            CHECK(credits == (reward_index + 1U) * 150U);
            ++reward_index;
        }
    }

    CHECK(reward_index == 12U);
    CHECK(spinwin_four_spades_remaining_unlit(&game) == 0U);
    CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_FINISHED);
    CHECK(awarded == 0U);
    CHECK(credits == 1800U);
    CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_ALREADY_FINISHED);
    return 0;
}

static int test_ordinary_pick_reduces_the_reward(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    SpinWinFourSpadesGame game;
    uint32_t ordinary_index = 0U;
    uint32_t credits = 7U;
    uint32_t awarded = 0U;
    uint32_t spade_picks = 0U;
    uint32_t i;

    fill_random_values(random_values, 4U);
    CHECK(spinwin_four_spades_init_game(random_values, &game) ==
          SPINWIN_FOUR_SPADES_OK);

    while (game.board.cells[ordinary_index] == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
        ++ordinary_index;
    }
    CHECK(spinwin_four_spades_pick(&game, ordinary_index) ==
          SPINWIN_FOUR_SPADES_PICK_ORDINARY);

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        if (game.board.cells[i] == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
            CHECK(spinwin_four_spades_pick(&game, i) ==
                  SPINWIN_FOUR_SPADES_PICK_SPADE);
            ++spade_picks;
        }
    }
    CHECK(spade_picks == 4U);
    CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_REWARD_STARTED);
    CHECK(spinwin_four_spades_remaining_unlit(&game) == 11U);

    for (i = 0U; i < 11U; ++i) {
        CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
              SPINWIN_FOUR_SPADES_UPDATE_BUTTON_REVEALED);
        CHECK(awarded == 150U);
    }
    CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_FINISHED);
    CHECK(credits == 1657U);
    return 0;
}

static int test_all_cells_picked_before_reward_has_no_award(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    SpinWinFourSpadesGame game;
    uint32_t credits = 0U;
    uint32_t awarded = 0U;
    uint32_t i;

    fill_random_values(random_values, 7U);
    CHECK(spinwin_four_spades_init_game(random_values, &game) ==
          SPINWIN_FOUR_SPADES_OK);

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        (void)spinwin_four_spades_pick(&game, i);
    }
    CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_REWARD_STARTED);
    CHECK(spinwin_four_spades_remaining_unlit(&game) == 0U);
    CHECK(spinwin_four_spades_update(&game, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_FINISHED);
    CHECK(credits == 0U);
    return 0;
}

static int test_selection_guards_and_invalid_inputs(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    SpinWinFourSpadesGame game;
    uint32_t credits = 0U;
    uint32_t awarded = 0U;

    fill_random_values(random_values, 0U);
    CHECK(spinwin_four_spades_init_game(random_values, &game) ==
          SPINWIN_FOUR_SPADES_OK);
    CHECK(spinwin_four_spades_pick(NULL, 0U) ==
          SPINWIN_FOUR_SPADES_PICK_INVALID_ARGUMENT);
    CHECK(spinwin_four_spades_pick(&game, 16U) ==
          SPINWIN_FOUR_SPADES_PICK_OUT_OF_RANGE);
    CHECK(spinwin_four_spades_pick(&game, 1U) ==
          SPINWIN_FOUR_SPADES_PICK_ORDINARY);
    CHECK(spinwin_four_spades_pick(&game, 1U) ==
          SPINWIN_FOUR_SPADES_PICK_ALREADY_REVEALED);
    CHECK(spinwin_four_spades_update(NULL, &credits, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_INVALID_ARGUMENT);
    CHECK(spinwin_four_spades_update(&game, NULL, &awarded) ==
          SPINWIN_FOUR_SPADES_UPDATE_INVALID_ARGUMENT);
    CHECK(spinwin_four_spades_update(&game, &credits, NULL) ==
          SPINWIN_FOUR_SPADES_UPDATE_INVALID_ARGUMENT);
    CHECK(spinwin_four_spades_init_game(NULL, &game) ==
          SPINWIN_FOUR_SPADES_INVALID_ARGUMENT);
    CHECK(spinwin_four_spades_init_game(random_values, NULL) ==
          SPINWIN_FOUR_SPADES_INVALID_ARGUMENT);
    CHECK(spinwin_four_spades_build_board(random_values, NULL) ==
          SPINWIN_FOUR_SPADES_INVALID_ARGUMENT);

    random_values[8] = 1.0;
    CHECK(spinwin_four_spades_init_game(random_values, &game) ==
          SPINWIN_FOUR_SPADES_INVALID_RANDOM_VALUE);
    random_values[8] = NAN;
    CHECK(spinwin_four_spades_build_board(random_values, &game.board) ==
          SPINWIN_FOUR_SPADES_INVALID_RANDOM_VALUE);
    return 0;
}

int main(void)
{
    CHECK(test_every_column_and_row() == 0);
    CHECK(test_tile_one_is_reserved_for_spades() == 0);
    CHECK(test_first_four_picks_trigger_maximum_reward() == 0);
    CHECK(test_ordinary_pick_reduces_the_reward() == 0);
    CHECK(test_all_cells_picked_before_reward_has_no_award() == 0);
    CHECK(test_selection_guards_and_invalid_inputs() == 0);
    puts("SpinWin Four Spades tests: PASS");
    return 0;
}
