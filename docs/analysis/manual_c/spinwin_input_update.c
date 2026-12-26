#include "spinwin_input_update.h"

#include <string.h>

#include "spinwin_input_reset.h"

static int32_t spinwin_input_signed_dword(uint32_t value)
{
    int32_t result;
    memcpy(&result, &value, sizeof(result));
    return result;
}

static int32_t spinwin_input_signed_byte(uint8_t value)
{
    if (value < 0x80u)
        return (int32_t)value;
    return (int32_t)value - 256;
}

static void spinwin_input_advance_key_states(uint8_t key_state[256])
{
    for (unsigned key = 0; key < 256u; ++key) {
        if (key_state[key] == 1u)
            key_state[key] = 2u;
        else if (key_state[key] == 3u)
            key_state[key] = 0u;
    }
}

static void spinwin_input_complete_text(
    SpinWinInputUpdateState *state,
    SpinWinInputUpdateResult *result,
    SpinWinTextInputEvent event,
    int32_t callback_argument)
{
    result->text_event = event;

    state->text_input_active_8ed564 = 0u;
    spinwin_input_reset(&state->reset_state);

    if (state->text_callback_address_8ecef4 != 0u) {
        result->text_callback_requested = true;
        result->text_callback_address = state->text_callback_address_8ecef4;
        result->text_callback_argument = callback_argument;
    }
}

SpinWinInputUpdateResult spinwin_input_update_step(
    SpinWinInputUpdateState *state,
    const SpinWinInputUpdateInput *input)
{
    SpinWinInputUpdateResult result;

    memset(&result, 0, sizeof(result));
    result.text_event = SPINWIN_TEXT_INPUT_EVENT_NONE;

    if (state == NULL || input == NULL)
        return result;

    /*
     * GetCursorPos is the first operation. A failed poll leaves the previous
     * cursor globals untouched, but the function continues with input state.
     */
    if (input->get_cursor_pos_succeeded) {
        int32_t x = input->screen_cursor_x;
        int32_t y = input->screen_cursor_y;

        if (state->fullscreen_flag_8ed55c == 0u) {
            result.screen_to_client_requested = true;
            result.screen_to_client_window_handle =
                state->window_handle_8ecba4;
            /* ScreenToClient's return value is ignored by the guest. */
            x = input->cursor_x_after_screen_to_client;
            y = input->cursor_y_after_screen_to_client;
        }

        state->cursor_x_8ecb88 = x;
        state->cursor_y_8ecb8c = y;
        result.cursor_updated = true;
    }

    /* Guest instruction 0x0040F047 clears this global every update. */
    state->reset_state.global_008ece7c = 0u;

    if (state->text_input_active_8ed564 == 0u) {
        spinwin_input_advance_key_states(
            state->reset_state.key_state_008ecd74);
        return result;
    }

    /* Text input gives Return, Escape, then Backspace strict priority. */
    if (state->reset_state.key_state_008ecd74[0x0Du] == 1u) {
        spinwin_input_complete_text(
            state, &result, SPINWIN_TEXT_INPUT_EVENT_ACCEPT, 0);
        /* The original redundantly clears the Return key after the reset. */
        state->reset_state.key_state_008ecd74[0x0Du] = 0u;
        return result;
    }

    if (state->reset_state.key_state_008ecd74[0x1Bu] == 1u) {
        spinwin_input_complete_text(
            state, &result, SPINWIN_TEXT_INPUT_EVENT_CANCEL, -1);
        /* The original redundantly clears the Escape key after the reset. */
        state->reset_state.key_state_008ecd74[0x1Bu] = 0u;
        return result;
    }

    if (state->reset_state.key_state_008ecd74[0x08u] == 1u) {
        if (spinwin_input_signed_dword(state->text_length_8ecef0) > 0) {
            state->text_length_8ecef0 -= 1u;

            if (state->text_buffer_8ecf48 != NULL &&
                (size_t)state->text_length_8ecef0 <
                    state->text_buffer_capacity) {
                state->text_buffer_8ecf48[
                    state->text_length_8ecef0] = 0u;
            } else {
                result.buffer_writes_suppressed += 1u;
            }
        }

        state->reset_state.key_state_008ecd74[0x08u] = 0u;
        result.text_event = SPINWIN_TEXT_INPUT_EVENT_BACKSPACE;
        return result;
    }

    /*
     * The guest scans virtual keys in ascending order. Every fresh key is
     * consumed before the max-length test or character translation.
     */
    for (unsigned key = 0; key < 256u; ++key) {
        uint8_t character;
        int32_t signed_character;
        int32_t signed_max_character;
        uint32_t max_length_before_nul;

        if (state->reset_state.key_state_008ecd74[key] != 1u)
            continue;

        state->reset_state.key_state_008ecd74[key] = 0u;

        max_length_before_nul = state->text_max_length_8ece74 - 1u;
        if (spinwin_input_signed_dword(state->text_length_8ecef0) >=
            spinwin_input_signed_dword(max_length_before_nul)) {
            result.keys_skipped_for_buffer_limit += 1u;
            continue;
        }

        result.keys_translated += 1u;
        character = input->translate_character != NULL
            ? input->translate_character(input->translator_context, key)
            : 0u;
        signed_character = spinwin_input_signed_byte(character);
        signed_max_character =
            spinwin_input_signed_dword(state->text_max_character_8eceec);

        if (signed_character > signed_max_character ||
            signed_character < 0x20) {
            result.characters_rejected += 1u;
            continue;
        }

        if (state->text_buffer_8ecf48 != NULL &&
            (size_t)state->text_length_8ecef0 <
                state->text_buffer_capacity &&
            (size_t)state->text_length_8ecef0 + 1u <
                state->text_buffer_capacity) {
            state->text_buffer_8ecf48[
                state->text_length_8ecef0] = character;
            state->text_buffer_8ecf48[
                (size_t)state->text_length_8ecef0 + 1u] = 0u;
        } else {
            result.buffer_writes_suppressed += 1u;
        }

        state->text_length_8ecef0 += 1u;
        result.characters_appended += 1u;
    }

    return result;
}
