#ifndef SPINWIN_FOUR_SPADES_H
#define SPINWIN_FOUR_SPADES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_FOUR_SPADES_SIDE 4U
#define SPINWIN_FOUR_SPADES_CELL_COUNT 16U
#define SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT 17U
#define SPINWIN_FOUR_SPADES_SPADE_VALUE 1U

typedef enum SpinWinFourSpadesResult {
    SPINWIN_FOUR_SPADES_OK = 0,
    SPINWIN_FOUR_SPADES_INVALID_ARGUMENT = 1,
    SPINWIN_FOUR_SPADES_INVALID_RANDOM_VALUE = 2
} SpinWinFourSpadesResult;

typedef enum SpinWinFourSpadesLineOrientation {
    SPINWIN_FOUR_SPADES_COLUMN = 0,
    SPINWIN_FOUR_SPADES_ROW = 1
} SpinWinFourSpadesLineOrientation;

typedef struct SpinWinFourSpadesBoard {
    uint8_t cells[SPINWIN_FOUR_SPADES_CELL_COUNT];
    uint8_t selected_line; /* 0..3 column, 4..7 row. */
    SpinWinFourSpadesLineOrientation orientation;
    uint8_t line_index;    /* Column 0..3 or row 0..3. */
} SpinWinFourSpadesBoard;

/*
 * Reconstructs the board initializer in Game08 callback sub_00406F20.
 *
 * random_values[0..15] are multiplied by 2.99 and truncated toward zero.
 * A generated tile value of 1 is remapped to 3, reserving 1 for a spade.
 * random_values[16] is multiplied by 7.99 and truncated; that value selects
 * one of four columns (0..3) or rows (4..7).
 */
SpinWinFourSpadesResult spinwin_four_spades_build_board(
    const double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT],
    SpinWinFourSpadesBoard *board);

#ifdef __cplusplus
}
#endif

#endif
