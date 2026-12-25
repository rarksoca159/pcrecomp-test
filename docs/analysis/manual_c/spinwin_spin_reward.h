#ifndef SPINWIN_SPIN_REWARD_H
#define SPINWIN_SPIN_REWARD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinSpinRewardEvent {
    SPINWIN_SPIN_REWARD_EVENT_INITIALIZE = 0,
    SPINWIN_SPIN_REWARD_EVENT_UPDATE = 1
} SpinWinSpinRewardEvent;

typedef enum SpinWinSpinRewardMessage {
    SPINWIN_SPIN_REWARD_MESSAGE_NONE = 0,
    SPINWIN_SPIN_REWARD_MESSAGE_EXTRA_SPIN,
    SPINWIN_SPIN_REWARD_MESSAGE_TWO_EXTRA_SPINS,
    SPINWIN_SPIN_REWARD_MESSAGE_LOST_SPIN,
    SPINWIN_SPIN_REWARD_MESSAGE_SPIN_LABEL
} SpinWinSpinRewardMessage;

/*
 * These fields preserve the guest addresses used by sub_00407270.
 * Their wider game-level meanings are intentionally left address-named.
 */
typedef struct SpinWinSpinRewardState {
    int32_t value_41f5a4;
    int32_t value_8ead34;
    int32_t value_8ead38;
    float object_value_7c;
} SpinWinSpinRewardState;

typedef struct SpinWinSpinRewardResult {
    SpinWinSpinRewardMessage message;
    uint8_t wrote_object_value_7c;
    uint8_t wrote_value_8ead38;
} SpinWinSpinRewardResult;

SpinWinSpinRewardResult spinwin_spin_reward_step(
    SpinWinSpinRewardState *state,
    int32_t event,
    int32_t transient_selector,
    int32_t progress_8ed618);

#ifdef __cplusplus
}
#endif

#endif
