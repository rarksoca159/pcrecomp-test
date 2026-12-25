#ifndef SPINWIN_FOUR_SPADES_H
#define SPINWIN_FOUR_SPADES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_FOUR_SPADES_SIDE 4U
#define SPINWIN_FOUR_SPADES_CELL_COUNT 16U
#define SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT 17U
#define SPINWIN_FOUR_SPADES_SPADE_COUNT 4U
#define SPINWIN_FOUR_SPADES_SPADE_VALUE 1U
#define SPINWIN_FOUR_SPADES_CREDITS_PER_UNLIT_BUTTON 150U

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

typedef struct SpinWinFourSpadesGame {
    SpinWinFourSpadesBoard board;

    /* Original callback object bytes +0xB8..+0xC7: player-picked cells. */
    uint8_t picked[SPINWIN_FOUR_SPADES_CELL_COUNT];

    /* Original callback object bytes +0xC8..+0xD7: automatic prize reveals. */
    uint8_t bonus_revealed[SPINWIN_FOUR_SPADES_CELL_COUNT];

    /* Original object DWORD at +0xE8: nonzero during the prize reveal phase. */
    uint8_t reward_phase;
    uint8_t finished;
} SpinWinFourSpadesGame;

typedef enum SpinWinFourSpadesPickResult {
    SPINWIN_FOUR_SPADES_PICK_INVALID_ARGUMENT = -1,
    SPINWIN_FOUR_SPADES_PICK_ORDINARY = 0,
    SPINWIN_FOUR_SPADES_PICK_SPADE = 1,
    SPINWIN_FOUR_SPADES_PICK_OUT_OF_RANGE = 2,
    SPINWIN_FOUR_SPADES_PICK_ALREADY_REVEALED = 3,
    SPINWIN_FOUR_SPADES_PICK_REWARD_PHASE = 4
} SpinWinFourSpadesPickResult;

typedef enum SpinWinFourSpadesUpdateResult {
    SPINWIN_FOUR_SPADES_UPDATE_INVALID_ARGUMENT = -1,
    SPINWIN_FOUR_SPADES_UPDATE_IDLE = 0,
    SPINWIN_FOUR_SPADES_UPDATE_REWARD_STARTED = 1,
    SPINWIN_FOUR_SPADES_UPDATE_BUTTON_REVEALED = 2,
    SPINWIN_FOUR_SPADES_UPDATE_FINISHED = 3,
    SPINWIN_FOUR_SPADES_UPDATE_ALREADY_FINISHED = 4
} SpinWinFourSpadesUpdateResult;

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

/* Builds a fresh board and clears both per-cell interaction arrays. */
SpinWinFourSpadesResult spinwin_four_spades_init_game(
    const double random_values[SPINWIN_FOUR_SPADES_RANDOM_VALUE_COUNT],
    SpinWinFourSpadesGame *game);

/*
 * Applies a player selection after the original board hit-test has supplied
 * the zero-based cell index. Ordinary cells are remembered; spades are
 * reported to let a caller play the corresponding sound.
 */
SpinWinFourSpadesPickResult spinwin_four_spades_pick(
    SpinWinFourSpadesGame *game,
    uint32_t cell_index);

/*
 * Reproduces one event-1 callback step. Once four picked cells are spades,
 * this starts the prize phase. Each later update auto-reveals one unpicked
 * cell and adds 150 to bonus_credits. A final update finishes the activity.
 */
SpinWinFourSpadesUpdateResult spinwin_four_spades_update(
    SpinWinFourSpadesGame *game,
    uint32_t *bonus_credits,
    uint32_t *awarded_credits);

uint32_t spinwin_four_spades_count_picked_spades(
    const SpinWinFourSpadesGame *game);

/* Counts cells not yet picked by the player or automatically revealed. */
uint32_t spinwin_four_spades_remaining_unlit(
    const SpinWinFourSpadesGame *game);

#ifdef __cplusplus
}
#endif

#endif
