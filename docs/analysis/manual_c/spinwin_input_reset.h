#ifndef SPINWIN_INPUT_RESET_H
#define SPINWIN_INPUT_RESET_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_INPUT_RESET_KEY_STATE_COUNT 256u

/*
 * Host-side view of the memory written by sub_0040EED0.
 * The 256 key-state bytes are the contiguous guest range beginning at
 * 0x008ECD74. The remaining members model separate 32-bit guest globals;
 * their meanings are deliberately left address-named.
 */
typedef struct SpinWinInputResetState {
    uint8_t key_state_008ecd74[SPINWIN_INPUT_RESET_KEY_STATE_COUNT];

    uint32_t global_008ece7c;
    uint32_t global_008ee678;
    uint32_t global_008eee90;
    uint32_t global_008ee67c;
    uint32_t global_008eee94;
    uint32_t global_008ed554;
    uint32_t global_008ecea8;
    uint32_t global_008ecb84;
    uint32_t global_008eccb4;
} SpinWinInputResetState;

/* Reconstructs the memory writes performed by guest function 0x0040EED0. */
void spinwin_input_reset(SpinWinInputResetState *state);

#ifdef __cplusplus
}
#endif

#endif
