#ifndef SPINWIN_DOUBLE_PRIZE_H
#define SPINWIN_DOUBLE_PRIZE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinDoublePrizeEvent {
    SPINWIN_DOUBLE_PRIZE_EVENT_INITIALIZE = 0,
    SPINWIN_DOUBLE_PRIZE_EVENT_UPDATE = 1
} SpinWinDoublePrizeEvent;

typedef enum SpinWinDoublePrizeMessage {
    SPINWIN_DOUBLE_PRIZE_MESSAGE_NONE = 0,
    SPINWIN_DOUBLE_PRIZE_MESSAGE_AWARDED,
    SPINWIN_DOUBLE_PRIZE_MESSAGE_ALREADY_OWNED,
    SPINWIN_DOUBLE_PRIZE_MESSAGE_SPIN_LABEL
} SpinWinDoublePrizeMessage;

typedef struct SpinWinDoublePrizeState {
    uint32_t multiplier_flag_8ea7c0;
    int32_t fortune_spin_count_8ead34;
    int32_t marker_8ead38;
} SpinWinDoublePrizeState;

typedef struct SpinWinDoublePrizeResult {
    SpinWinDoublePrizeMessage message;
    uint32_t message_address;
    uint32_t helper_object_global_address;
    uint8_t wrote_multiplier_flag;
    uint8_t wrote_marker;
    uint8_t decremented_fortune_spin_count;
} SpinWinDoublePrizeResult;

/*
 * Reconstructs callback sub_00407480.
 *
 * Event 0 passes the object pointer from global 0x004259F8 to the common helper.
 * If multiplier_flag_8ea7c0 is zero, it sets it to UINT32_MAX and
 * reports the first-time award message. Otherwise, it reports the
 * already-owned message, writes -1 to marker_8ead38, and decrements
 * fortune_spin_count_8ead34 only when that count is positive.
 *
 * Event 1 reports the "Spin" label only when progress_8ed618 == 400.
 */
SpinWinDoublePrizeResult spinwin_double_prize_step(
    SpinWinDoublePrizeState *state,
    int32_t event,
    int32_t progress_8ed618);

#ifdef __cplusplus
}
#endif

#endif
