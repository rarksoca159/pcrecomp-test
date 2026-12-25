#ifndef SPINWIN_BONUS_PRIZE_PICK_H
#define SPINWIN_BONUS_PRIZE_PICK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinBonusPrizeEvent {
    SPINWIN_BONUS_PRIZE_EVENT_INITIALIZE = 0,
    SPINWIN_BONUS_PRIZE_EVENT_UPDATE = 1
} SpinWinBonusPrizeEvent;

typedef enum SpinWinBonusPrizeMessage {
    SPINWIN_BONUS_PRIZE_MESSAGE_NONE = 0,
    SPINWIN_BONUS_PRIZE_MESSAGE_100_CREDITS,
    SPINWIN_BONUS_PRIZE_MESSAGE_250_CREDITS,
    SPINWIN_BONUS_PRIZE_MESSAGE_500_CREDITS,
    SPINWIN_BONUS_PRIZE_MESSAGE_750_CREDITS,
    SPINWIN_BONUS_PRIZE_MESSAGE_SPIN_LABEL
} SpinWinBonusPrizeMessage;

typedef struct SpinWinBonusPrizeState {
    uint32_t value_8eac4c;
    float object_value_7c;
} SpinWinBonusPrizeState;

typedef struct SpinWinBonusPrizeResult {
    SpinWinBonusPrizeMessage message;
    uint32_t message_address;
    uint32_t refresh_global_address;
    uint32_t credits_awarded;
    uint8_t wrote_object_value_7c;
} SpinWinBonusPrizeResult;

/*
 * Reconstructs callback sub_00407370.
 *
 * Event 0 copies the transient selector into object +0x7C. Selectors
 * 0..3 award 100, 250, 500, or 750 credits to guest global 0x008EAC4C.
 * The result also identifies the original text and the global pointer
 * used by the original UI-refresh helper.
 *
 * Event 1 requests the "Spin" label only when progress_8ed618 == 500.
 */
SpinWinBonusPrizeResult spinwin_bonus_prize_pick_step(
    SpinWinBonusPrizeState *state,
    int32_t event,
    int32_t transient_selector,
    int32_t progress_8ed618);

#ifdef __cplusplus
}
#endif

#endif
