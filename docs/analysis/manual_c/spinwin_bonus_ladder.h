#ifndef SPINWIN_BONUS_LADDER_H
#define SPINWIN_BONUS_LADDER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_BONUS_LADDER_RUNGS 5U
#define SPINWIN_BONUS_LADDER_INITIAL_PHASE 0.99F
#define SPINWIN_BONUS_LADDER_INITIAL_FRAME_STEP 0.004F

typedef enum SpinWinBonusLadderResult {
    SPINWIN_BONUS_LADDER_INVALID_ARGUMENT = -1,
    SPINWIN_BONUS_LADDER_NO_CLICK = 0,
    SPINWIN_BONUS_LADDER_LAMP_OFF = 1,
    SPINWIN_BONUS_LADDER_PRIZE_AWARDED = 2,
    SPINWIN_BONUS_LADDER_COMPLETED = 3
} SpinWinBonusLadderResult;

typedef enum SpinWinBonusLadderClockResult {
    SPINWIN_BONUS_LADDER_CLOCK_INVALID = -1,
    SPINWIN_BONUS_LADDER_CLOCK_ADVANCED = 0,
    SPINWIN_BONUS_LADDER_CLOCK_WRAPPED = 1
} SpinWinBonusLadderClockResult;

typedef struct SpinWinBonusLadderState {
    uint32_t rung;
    float phase;
    float frame_step;
    uint8_t completed;
} SpinWinBonusLadderState;

/* The five original rung additions total 3,100 credits. */
uint32_t spinwin_bonus_ladder_prize_for_rung(uint32_t rung);

/* Initializes the fresh-object state used by Game01. */
void spinwin_bonus_ladder_init(SpinWinBonusLadderState *ladder);

/*
 * Advances the original +0xBC phase by +0xC0 once per event-1 update.
 * wrap_period is the original float constant at 0x0041D20C.
 */
SpinWinBonusLadderClockResult spinwin_bonus_ladder_advance_frame(
    SpinWinBonusLadderState *ladder,
    float wrap_period);

/*
 * The lamp is green exactly while phase < green_window. The original
 * green-window constant is referenced at 0x0041D214.
 */
int spinwin_bonus_ladder_is_lamp_green(
    const SpinWinBonusLadderState *ladder,
    float green_window);

/*
 * Applies a left-click result after the original board hit-test.
 * speed_increase is the original per-rung float at 0x0041D2C8.
 * The caller supplies the game's bonus-credit accumulator; unsigned
 * addition retains the original 32-bit wrap behavior.
 */
SpinWinBonusLadderResult spinwin_bonus_ladder_click(
    SpinWinBonusLadderState *ladder,
    int board_hit,
    float green_window,
    float speed_increase,
    uint32_t *bonus_credits,
    uint32_t *awarded_credits);

#ifdef __cplusplus
}
#endif

#endif
