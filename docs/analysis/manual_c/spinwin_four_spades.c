#include "spinwin_four_spades.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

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

SpinWinFourSpadesResult spinwin_four_spades_init_game(
    const double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT],
    SpinWinFourSpadesGame *game)
{
    SpinWinFourSpadesResult result;

    if (random_values == NULL || game == NULL) {
        return SPINWIN_FOUR_SPADES_INVALID_ARGUMENT;
    }

    result = spinwin_four_spades_build_board(random_values, &game->board);
    if (result != SPINWIN_FOUR_SPADES_OK) {
        return result;
    }

    memset(game->picked, 0, sizeof(game->picked));
    memset(game->bonus_revealed, 0, sizeof(game->bonus_revealed));
    game->reward_phase = 0U;
    game->finished = 0U;
    return SPINWIN_FOUR_SPADES_OK;
}

SpinWinFourSpadesPickResult spinwin_four_spades_pick(
    SpinWinFourSpadesGame *game,
    uint32_t cell_index)
{
    if (game == NULL) {
        return SPINWIN_FOUR_SPADES_PICK_INVALID_ARGUMENT;
    }

    if (cell_index >= SPINWIN_FOUR_SPADES_CELL_COUNT) {
        return SPINWIN_FOUR_SPADES_PICK_OUT_OF_RANGE;
    }

    if (game->reward_phase != 0U || game->finished != 0U) {
        return SPINWIN_FOUR_SPADES_PICK_REWARD_PHASE;
    }

    if (game->picked[cell_index] != 0U) {
        return SPINWIN_FOUR_SPADES_PICK_ALREADY_REVEALED;
    }

    game->picked[cell_index] = 1U;
    if (game->board.cells[cell_index] == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
        return SPINWIN_FOUR_SPADES_PICK_SPADE;
    }

    return SPINWIN_FOUR_SPADES_PICK_ORDINARY;
}

uint32_t spinwin_four_spades_count_picked_spades(
    const SpinWinFourSpadesGame *game)
{
    uint32_t i;
    uint32_t count = 0U;

    if (game == NULL) {
        return 0U;
    }

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        if (game->picked[i] != 0U &&
            game->board.cells[i] == SPINWIN_FOUR_SPADES_SPADE_VALUE) {
            ++count;
        }
    }

    return count;
}

SpinWinFourSpadesUpdateResult spinwin_four_spades_update(
    SpinWinFourSpadesGame *game,
    uint32_t *bonus_credits,
    uint32_t *awarded_credits)
{
    uint32_t i;

    if (game == NULL || bonus_credits == NULL ||
        awarded_credits == NULL) {
        return SPINWIN_FOUR_SPADES_UPDATE_INVALID_ARGUMENT;
    }

    *awarded_credits = 0U;

    if (game->finished != 0U) {
        return SPINWIN_FOUR_SPADES_UPDATE_ALREADY_FINISHED;
    }

    if (game->reward_phase == 0U) {
        if (spinwin_four_spades_count_picked_spades(game) ==
            SPINWIN_FOUR_SPADES_SPADE_COUNT) {
            game->reward_phase = 1U;
            return SPINWIN_FOUR_SPADES_UPDATE_REWARD_STARTED;
        }
        return SPINWIN_FOUR_SPADES_UPDATE_IDLE;
    }

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        if (game->picked[i] == 0U &&
            game->bonus_revealed[i] == 0U) {
            game->bonus_revealed[i] = 1U;
            *awarded_credits =
                SPINWIN_FOUR_SPADES_CREDITS_PER_UNLIT_BUTTON;
            *bonus_credits += *awarded_credits;
            return SPINWIN_FOUR_SPADES_UPDATE_BUTTON_REVEALED;
        }
    }

    game->reward_phase = 0U;
    game->finished = 1U;
    return SPINWIN_FOUR_SPADES_UPDATE_FINISHED;
}

uint32_t spinwin_four_spades_remaining_unlit(
    const SpinWinFourSpadesGame *game)
{
    uint32_t i;
    uint32_t remaining = 0U;

    if (game == NULL) {
        return 0U;
    }

    for (i = 0U; i < SPINWIN_FOUR_SPADES_CELL_COUNT; ++i) {
        if (game->picked[i] == 0U &&
            game->bonus_revealed[i] == 0U) {
            ++remaining;
        }
    }

    return remaining;
}
