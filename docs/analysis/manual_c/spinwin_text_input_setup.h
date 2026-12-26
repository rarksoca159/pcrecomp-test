#ifndef SPINWIN_TEXT_INPUT_SETUP_H
#define SPINWIN_TEXT_INPUT_SETUP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "spinwin_input_update.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinTextInputSetupStatus {
    SPINWIN_TEXT_INPUT_SETUP_OK = 0,
    SPINWIN_TEXT_INPUT_SETUP_INVALID_ARGUMENT = 1,
    SPINWIN_TEXT_INPUT_SETUP_UNTERMINATED_BUFFER = 2,
    SPINWIN_TEXT_INPUT_SETUP_LENGTH_OVERFLOW = 3
} SpinWinTextInputSetupStatus;

typedef struct SpinWinTextInputSetupInput {
    uint8_t *buffer;
    size_t buffer_capacity;

    uint32_t maximum_length;
    uint32_t callback_address;
    uint32_t maximum_character;
    uint32_t finish_on_mouse_move;
} SpinWinTextInputSetupInput;

typedef struct SpinWinTextInputSetupResult {
    SpinWinTextInputSetupStatus status;
    uint32_t initial_text_length;
} SpinWinTextInputSetupResult;

/*
 * Reconstructs sub_0040EF80. The PE scans until NUL without a buffer bound;
 * buffer_capacity is a host-side safety boundary for this portable model.
 *
 * On success, writes the exact guest-global equivalents into state and leaves
 * the supplied text buffer unchanged. On invalid input, state is unchanged.
 */
SpinWinTextInputSetupResult spinwin_text_input_setup(
    SpinWinInputUpdateState *state,
    const SpinWinTextInputSetupInput *input);

#ifdef __cplusplus
}
#endif

#endif
