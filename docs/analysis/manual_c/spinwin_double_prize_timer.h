#ifndef SPINWIN_DOUBLE_PRIZE_TIMER_H
#define SPINWIN_DOUBLE_PRIZE_TIMER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinDoublePrizeTimerResultKind {
    SPINWIN_DOUBLE_PRIZE_TIMER_NO_CHANGE = 0,
    SPINWIN_DOUBLE_PRIZE_TIMER_GATE_CLOSED,
    SPINWIN_DOUBLE_PRIZE_TIMER_DELAY_TICK,
    SPINWIN_DOUBLE_PRIZE_TIMER_COUNTDOWN_TICK,
    SPINWIN_DOUBLE_PRIZE_TIMER_BONUS_DOUBLED,
    SPINWIN_DOUBLE_PRIZE_TIMER_OTHER_PATH
} SpinWinDoublePrizeTimerResultKind;

typedef struct SpinWinDoublePrizeTimerState {
    uint32_t active_gate_8eace0;
    int32_t delay_8eac38;
    int32_t countdown_8ea7a8;
    uint32_t multiplier_flag_8ea7c0;
    uint32_t value_8ead08;
} SpinWinDoublePrizeTimerState;

typedef struct SpinWinDoublePrizeTimerResult {
    SpinWinDoublePrizeTimerResultKind kind;
    uint32_t helper_object_global_address;
    uint8_t wrote_multiplier_flag;
    uint8_t doubled_value_8ead08;
} SpinWinDoublePrizeTimerResult;

/*
 * Extracts the multiplier-countdown branch of sub_004043A0.
 *
 * The original returns immediately when gate 0x008EACE0 is zero.
 * A positive delay at 0x008EAC38 is decremented before the multiplier
 * timer is considered. A positive countdown at 0x008EA7A8 is decremented;
 * the ownership flag at 0x008EA7C0 is active only when the new countdown
 * is above 320 and its low six bits are greater than 32.
 *
 * When the new countdown reaches 320, value 0x008EAD08 is doubled with
 * 32-bit unsigned wrap and the original helper receives global 0x004259B4.
 * A nonpositive countdown falls through to other sub_004043A0 animation
 * work, which this focused module does not implement.
 */
SpinWinDoublePrizeTimerResult spinwin_double_prize_timer_step(
    SpinWinDoublePrizeTimerState *state);

#ifdef __cplusplus
}
#endif

#endif
