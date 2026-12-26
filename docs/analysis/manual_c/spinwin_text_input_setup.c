#include "spinwin_text_input_setup.h"

#include <stdint.h>
#include <string.h>

SpinWinTextInputSetupResult spinwin_text_input_setup(
    SpinWinInputUpdateState *state,
    const SpinWinTextInputSetupInput *input)
{
    SpinWinTextInputSetupResult result;
    const uint8_t *terminator;
    size_t length;

    result.status = SPINWIN_TEXT_INPUT_SETUP_INVALID_ARGUMENT;
    result.initial_text_length = 0u;

    if (state == NULL || input == NULL || input->buffer == NULL ||
        input->buffer_capacity == 0u) {
        return result;
    }

    terminator = (const uint8_t *)memchr(
        input->buffer, 0, input->buffer_capacity);
    if (terminator == NULL) {
        result.status = SPINWIN_TEXT_INPUT_SETUP_UNTERMINATED_BUFFER;
        return result;
    }

    length = (size_t)(terminator - input->buffer);
    if (length > (size_t)UINT32_MAX) {
        result.status = SPINWIN_TEXT_INPUT_SETUP_LENGTH_OVERFLOW;
        return result;
    }

    /*
     * Only after the bounded host scan succeeds do we publish the setup.
     * The original uses ECX=-1 and REPNE SCASB, then NOT ECX / DEC ECX
     * to obtain the number of bytes before the NUL terminator.
     */
    state->text_input_active_8ed564 = UINT32_MAX;
    state->text_buffer_8ecf48 = input->buffer;
    state->text_max_length_8ece74 = input->maximum_length;
    state->text_length_8ecef0 = (uint32_t)length;
    state->text_callback_address_8ecef4 = input->callback_address;
    state->text_max_character_8eceec = input->maximum_character;
    state->text_finish_on_mouse_move_8ecf2c =
        input->finish_on_mouse_move;

    result.status = SPINWIN_TEXT_INPUT_SETUP_OK;
    result.initial_text_length = (uint32_t)length;
    return result;
}
