#include "spinwin_bonus_ladder.h"

#include <math.h>
#include <stddef.h>

static const uint32_t k_rung_prizes[SPINWIN_BONUS_LADDER_RUNGS] = {
    100U, 250U, 500U, 750U, 1500U
};

uint32_t spinwin_bonus_ladder_prize_for_rung(uint32_t rung)
{
    if (rung >= SPINWIN_BONUS_LADDER_RUNGS) {
        return 0U;
    }
    return k_rung_prizes[rung];
}

void spinwin_bonus_ladder_init(SpinWinBonusLadderState *ladder)
{
    if (ladder == NULL) {
        return;
    }

    ladder->rung = 0U;
    ladder->phase = SPINWIN_BONUS_LADDER_INITIAL_PHASE;
    ladder->frame_step = SPINWIN_BONUS_LADDER_INITIAL_FRAME_STEP;
    ladder->completed = 0U;
}

SpinWinBonusLadderClockResult spinwin_bonus_ladder_advance_frame(
    SpinWinBonusLadderState *ladder,
    float wrap_period)
{
    float next_phase;

    if (ladder == NULL || !isfinite(wrap_period) || wrap_period <= 0.0F ||
        !isfinite(ladder->phase) || !isfinite(ladder->frame_step) ||
        ladder->frame_step < 0.0F || ladder->phase < 0.0F ||
        ladder->rung >= SPINWIN_BONUS_LADDER_RUNGS ||
        ladder->completed != 0U || ladder->phase >= wrap_period) {
        return SPINWIN_BONUS_LADDER_CLOCK_INVALID;
    }

    next_phase = ladder->phase + ladder->frame_step;
    if (!isfinite(next_phase)) {
        return SPINWIN_BONUS_LADDER_CLOCK_INVALID;
    }

    if (next_phase >= wrap_period) {
        ladder->phase = next_phase - wrap_period;
        return SPINWIN_BONUS_LADDER_CLOCK_WRAPPED;
    }

    ladder->phase = next_phase;
    return SPINWIN_BONUS_LADDER_CLOCK_ADVANCED;
}

int spinwin_bonus_ladder_is_lamp_green(
    const SpinWinBonusLadderState *ladder,
    float green_window)
{
    if (ladder == NULL || !isfinite(green_window) ||
        !isfinite(ladder->phase) || ladder->phase < 0.0F) {
        return 0;
    }

    return ladder->phase < green_window;
}

SpinWinBonusLadderResult spinwin_bonus_ladder_click(
    SpinWinBonusLadderState *ladder,
    int board_hit,
    float green_window,
    float speed_increase,
    uint32_t *bonus_credits,
    uint32_t *awarded_credits)
{
    uint32_t prize;

    if (ladder == NULL || bonus_credits == NULL ||
        awarded_credits == NULL || !isfinite(green_window) ||
        !isfinite(speed_increase) || speed_increase < 0.0F ||
        !isfinite(ladder->phase) || ladder->phase < 0.0F ||
        !isfinite(ladder->frame_step) || ladder->frame_step < 0.0F ||
        ladder->rung >= SPINWIN_BONUS_LADDER_RUNGS) {
        return SPINWIN_BONUS_LADDER_INVALID_ARGUMENT;
    }

    *awarded_credits = 0U;
    if (ladder->completed != 0U) {
        return SPINWIN_BONUS_LADDER_INVALID_ARGUMENT;
    }
    if (board_hit == 0) {
        return SPINWIN_BONUS_LADDER_NO_CLICK;
    }
    if (!spinwin_bonus_ladder_is_lamp_green(ladder, green_window)) {
        return SPINWIN_BONUS_LADDER_LAMP_OFF;
    }

    prize = spinwin_bonus_ladder_prize_for_rung(ladder->rung);
    *bonus_credits += prize;
    *awarded_credits = prize;

    if (ladder->rung + 1U == SPINWIN_BONUS_LADDER_RUNGS) {
        ladder->completed = 1U;
        return SPINWIN_BONUS_LADDER_COMPLETED;
    }

    ++ladder->rung;
    ladder->frame_step += speed_increase;
    if (!isfinite(ladder->frame_step)) {
        /* Roll back the award and rung if an invalid caller value overflowed. */
        --ladder->rung;
        *bonus_credits -= prize;
        *awarded_credits = 0U;
        return SPINWIN_BONUS_LADDER_INVALID_ARGUMENT;
    }

    return SPINWIN_BONUS_LADDER_PRIZE_AWARDED;
}
