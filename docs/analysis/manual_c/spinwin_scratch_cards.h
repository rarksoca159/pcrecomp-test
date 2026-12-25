#ifndef SPINWIN_SCRATCH_CARDS_H
#define SPINWIN_SCRATCH_CARDS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_SCRATCH_CARD_COUNT 16U
#define SPINWIN_SCRATCH_SHUFFLE_SWAPS 128U
#define SPINWIN_SCRATCH_RANDOM_COUNT (SPINWIN_SCRATCH_SHUFFLE_SWAPS * 2U)
#define SPINWIN_SCRATCH_RESULT_SOUND_TICK 150U
#define SPINWIN_SCRATCH_RESULT_END_TICK 380U

typedef enum SpinWinScratchCardsStatus {
    SPINWIN_SCRATCH_CARDS_OK = 0,
    SPINWIN_SCRATCH_CARDS_INVALID_ARGUMENT,
    SPINWIN_SCRATCH_CARDS_INVALID_RANDOM,
    SPINWIN_SCRATCH_CARDS_OUT_OF_RANGE,
    SPINWIN_SCRATCH_CARDS_ALREADY_REVEALED,
    SPINWIN_SCRATCH_CARDS_ALREADY_RESOLVED
} SpinWinScratchCardsStatus;

typedef enum SpinWinScratchCardsUpdate {
    SPINWIN_SCRATCH_UPDATE_IDLE = 0,
    SPINWIN_SCRATCH_UPDATE_MATCH_FOUND,
    SPINWIN_SCRATCH_UPDATE_RESULT_SOUND,
    SPINWIN_SCRATCH_UPDATE_FINISHED,
    SPINWIN_SCRATCH_UPDATE_INVALID_ARGUMENT
} SpinWinScratchCardsUpdate;

typedef struct SpinWinScratchCardsState {
    uint8_t revealed[SPINWIN_SCRATCH_CARD_COUNT];
    uint8_t card_value[SPINWIN_SCRATCH_CARD_COUNT];
    int32_t matched_first;
    int32_t matched_second;
    uint32_t result_ticks;
    uint32_t award;
    uint8_t finished;
} SpinWinScratchCardsState;

/*
 * Reproduces the callback's 16-value deck setup and 128 random pair swaps.
 * random_units must contain 256 values in [0, 1), consumed as 128 pairs.
 */
SpinWinScratchCardsStatus spinwin_scratch_cards_init(
    SpinWinScratchCardsState *state,
    const double random_units[SPINWIN_SCRATCH_RANDOM_COUNT]);

/* Marks one still-hidden card as scratched. Matching is resolved by update(). */
SpinWinScratchCardsStatus spinwin_scratch_cards_reveal(
    SpinWinScratchCardsState *state,
    uint32_t card_index);

/*
 * Runs one Game03 event-1 logic step:
 * - before a match, finds the first equal-value pair among revealed cards;
 * - after a match, advances the result timer and reports the tick-150 sound
 *   and the completion after tick 380.
 */
SpinWinScratchCardsUpdate spinwin_scratch_cards_update(
    SpinWinScratchCardsState *state);

/* Prize lookup for a card value (0..4); invalid values return zero. */
uint32_t spinwin_scratch_cards_prize_for_value(uint32_t card_value);

#ifdef __cplusplus
}
#endif

#endif
