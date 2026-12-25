#include "spinwin_four_spades.h"

#include <math.h>
#include <stddef.h>

static int valid_random(double value)
{
    return isfinite(value) && value >= 0.0 && value < 1.0;
}

SpinWinFourSpadesResult spinwin_four_spades_build_board(
    const double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT],
    SpinWinFourSpadesBoard *board)
{
    uint32_t i;
    uint32_t line;

    if (random_values == NULL || board == NULL) {
        return SPINWIN_FOUR_SPADES_INVALID_ARGUMENT;
    }

    for (i = 0U; i < SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT; ++i) {
        if (!valid_random(random_values[i])) {
            return SPINWIN_FOUR_SPADES_INVALID_RANDOM_VALUE;
        }
    }

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        uint32_t value = (uint32_t)trunc(random_values[i] * 2.99);

        if (value == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
            value = 3U;
        }
        board->cells[i] = (uint8_t)value;
    }

    line = (uint32_t)trunc(random_values[16] * 7.99);
    board->selected_line = (uint8_t)line;

    if (line < 4U) {
        uint32_t row;
        board->orientation = SPINWIN_FOUR_SPADES_COLUMN;
        board->line_index = (uint8_t)line;
        for (row = 0U; row < 4U; ++row) {
            board->cells[line + row * 4U] =
                SPINWIN_FOUR_SPADES_SPADE_VALUE;
        }
    } else {
        uint32_t column;
        uint32_t row = line - 4U;
        board->orientation = SPINWIN_FOUR_SPADES_ROW;
        board->line_index = (uint8_t)row;
        for (column = 0U; column < 4U; ++column) {
            board->cells[row * 4U + column] =
                SPINWIN_FOUR_SPADES_SPADE_VALUE;
        }
    }

    return SPINWIN_FOUR_SPADES_OK;
}
