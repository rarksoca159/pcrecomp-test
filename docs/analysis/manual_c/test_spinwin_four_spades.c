#include "spinwin_four_spades.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_every_column_and_row(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    uint32_t line;
    uint32_t i;

    for (i = 0U; i < 16U; ++i) {
        random_values[i] = (i % 3U == 0U) ? 0.0 :
                           (i % 3U == 1U) ? 0.4 : 0.8;
    }

    for (line = 0U; line < 8U; ++line) {
        SpinWinFourSpadesBoard board;
        uint32_t spade_count = 0U;

        random_values[16] = ((double)line + 0.5) / 7.99;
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

        for (i = 0U; i < 16U; ++i) {
            if (board.cells[i] == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
                ++spade_count;
            } else {
                CHECK(board.cells[i] == 0U || board.cells[i] == 2U ||
                      board.cells[i] == 3U);
            }
        }
        CHECK(spade_count == 4U);
    }
    return 0;
}

static int test_tile_one_is_reserved_for_spades(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT];
    SpinWinFourSpadesBoard board;
    uint32_t i;

    for (i = 0U; i < 16U; ++i) {
        random_values[i] = 0.4; /* trunc(0.4 * 2.99) == 1 -> remap to 3. */
    }
    random_values[16] = 0.01; /* First column. */

    CHECK(spinwin_four_spades_build_board(random_values, &board) ==
          SPINWIN_FOUR_SPADES_OK);
    for (i = 0U; i < 16U; ++i) {
        if (i % 4U == 0U) {
            CHECK(board.cells[i] == 1U);
        } else {
            CHECK(board.cells[i] == 3U);
        }
    }
    return 0;
}

static int test_invalid_inputs(void)
{
    double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT] = {0.0};
    SpinWinFourSpadesBoard board;

    CHECK(spinwin_four_spades_build_board(NULL, &board) ==
          SPINWIN_FOUR_SPADES_INVALID_ARGUMENT);
    CHECK(spinwin_four_spades_build_board(random_values, NULL) ==
          SPINWIN_FOUR_SPADES_INVALID_ARGUMENT);
    random_values[8] = 1.0;
    CHECK(spinwin_four_spades_build_board(random_values, &board) ==
          SPINWIN_FOUR_SPADES_INVALID_RANDOM_VALUE);
    random_values[8] = NAN;
    CHECK(spinwin_four_spades_build_board(random_values, &board) ==
          SPINWIN_FOUR_SPADES_INVALID_RANDOM_VALUE);
    return 0;
}

int main(void)
{
    CHECK(test_every_column_and_row() == 0);
    CHECK(test_tile_one_is_reserved_for_spades() == 0);
    CHECK(test_invalid_inputs() == 0);
    puts("SpinWin Four Spades tests: PASS");
    return 0;
}
