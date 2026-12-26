#include "spinwin_text_input_setup.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void init_state(SpinWinInputUpdateState *state)
{
    memset(state, 0xA5, sizeof(*state));
}

static SpinWinTextInputSetupInput make_setup(
    uint8_t *buffer,
    size_t capacity)
{
    SpinWinTextInputSetupInput input;

    input.buffer = buffer;
    input.buffer_capacity = capacity;
    input.maximum_length = 12u;
    input.callback_address = UINT32_C(0x004022C0);
    input.maximum_character = 255u;
    input.finish_on_mouse_move = 0u;
    return input;
}

static void test_empty_buffer_initializes_all_setup_globals(void)
{
    SpinWinInputUpdateState state;
    uint8_t buffer[12] = {0};
    SpinWinTextInputSetupInput input = make_setup(buffer, sizeof(buffer));

    init_state(&state);
    const SpinWinTextInputSetupResult result =
        spinwin_text_input_setup(&state, &input);

    assert(result.status == SPINWIN_TEXT_INPUT_SETUP_OK);
    assert(result.initial_text_length == 0u);
    assert(state.text_input_active_8ed564 == UINT32_MAX);
    assert(state.text_buffer_8ecf48 == buffer);
    assert(state.text_max_length_8ece74 == 12u);
    assert(state.text_length_8ecef0 == 0u);
    assert(state.text_callback_address_8ecef4 == UINT32_C(0x004022C0));
    assert(state.text_max_character_8eceec == 255u);
    assert(state.text_finish_on_mouse_move_8ecf2c == 0u);
    assert(buffer[0] == 0u);
}

static void test_existing_text_length_is_counted_without_mutating_buffer(void)
{
    SpinWinInputUpdateState state;
    uint8_t buffer[12] = {'h', 'e', 'l', 'l', 'o', 0, 'X', 'Y', 0, 0, 0, 0};
    uint8_t original[sizeof(buffer)];
    SpinWinTextInputSetupInput input = make_setup(buffer, sizeof(buffer));

    memcpy(original, buffer, sizeof(buffer));
    input.maximum_length = 9u;
    input.callback_address = UINT32_C(0x12345678);
    input.maximum_character = 0x7Fu;
    input.finish_on_mouse_move = UINT32_MAX;

    init_state(&state);
    const SpinWinTextInputSetupResult result =
        spinwin_text_input_setup(&state, &input);

    assert(result.status == SPINWIN_TEXT_INPUT_SETUP_OK);
    assert(result.initial_text_length == 5u);
    assert(state.text_length_8ecef0 == 5u);
    assert(state.text_max_length_8ece74 == 9u);
    assert(state.text_callback_address_8ecef4 == UINT32_C(0x12345678));
    assert(state.text_max_character_8eceec == 0x7Fu);
    assert(state.text_finish_on_mouse_move_8ecf2c == UINT32_MAX);
    assert(memcmp(buffer, original, sizeof(buffer)) == 0);
}

static void test_caller_profile_from_sub_00402310(void)
{
    SpinWinInputUpdateState state;
    uint8_t buffer[12];
    SpinWinTextInputSetupInput input;

    memset(buffer, 0, sizeof(buffer));
    buffer[0] = 0u;
    input = make_setup(buffer, sizeof(buffer));
    init_state(&state);

    const SpinWinTextInputSetupResult result =
        spinwin_text_input_setup(&state, &input);

    assert(result.status == SPINWIN_TEXT_INPUT_SETUP_OK);
    assert(state.text_input_active_8ed564 == UINT32_MAX);
    assert(state.text_buffer_8ecf48 == buffer);
    assert(state.text_max_length_8ece74 == 12u);
    assert(state.text_length_8ecef0 == 0u);
    assert(state.text_callback_address_8ecef4 == UINT32_C(0x004022C0));
    assert(state.text_max_character_8eceec == 255u);
    assert(state.text_finish_on_mouse_move_8ecf2c == 0u);
}

static void test_unterminated_buffer_is_rejected_without_state_changes(void)
{
    SpinWinInputUpdateState state;
    uint8_t buffer[4] = {'A', 'B', 'C', 'D'};
    SpinWinTextInputSetupInput input = make_setup(buffer, sizeof(buffer));
    SpinWinInputUpdateState before;

    init_state(&state);
    before = state;

    const SpinWinTextInputSetupResult result =
        spinwin_text_input_setup(&state, &input);

    assert(result.status == SPINWIN_TEXT_INPUT_SETUP_UNTERMINATED_BUFFER);
    assert(result.initial_text_length == 0u);
    assert(memcmp(&state, &before, sizeof(state)) == 0);
}

static void test_null_arguments_and_empty_capacity_are_rejected(void)
{
    SpinWinInputUpdateState state;
    uint8_t buffer[1] = {0};
    SpinWinTextInputSetupInput input = make_setup(buffer, sizeof(buffer));

    init_state(&state);

    assert(spinwin_text_input_setup(NULL, &input).status ==
           SPINWIN_TEXT_INPUT_SETUP_INVALID_ARGUMENT);
    assert(spinwin_text_input_setup(&state, NULL).status ==
           SPINWIN_TEXT_INPUT_SETUP_INVALID_ARGUMENT);

    input.buffer = NULL;
    assert(spinwin_text_input_setup(&state, &input).status ==
           SPINWIN_TEXT_INPUT_SETUP_INVALID_ARGUMENT);

    input.buffer = buffer;
    input.buffer_capacity = 0u;
    assert(spinwin_text_input_setup(&state, &input).status ==
           SPINWIN_TEXT_INPUT_SETUP_INVALID_ARGUMENT);
}

static void test_one_byte_buffer_and_full_buffer_termination(void)
{
    SpinWinInputUpdateState state;
    uint8_t empty[1] = {0};
    uint8_t full[3] = {'A', 'B', 0};

    init_state(&state);
    SpinWinTextInputSetupInput input = make_setup(empty, sizeof(empty));
    assert(spinwin_text_input_setup(&state, &input).status ==
           SPINWIN_TEXT_INPUT_SETUP_OK);
    assert(state.text_length_8ecef0 == 0u);

    input = make_setup(full, sizeof(full));
    assert(spinwin_text_input_setup(&state, &input).status ==
           SPINWIN_TEXT_INPUT_SETUP_OK);
    assert(state.text_length_8ecef0 == 2u);
}

int main(void)
{
    test_empty_buffer_initializes_all_setup_globals();
    test_existing_text_length_is_counted_without_mutating_buffer();
    test_caller_profile_from_sub_00402310();
    test_unterminated_buffer_is_rejected_without_state_changes();
    test_null_arguments_and_empty_capacity_are_rejected();
    test_one_byte_buffer_and_full_buffer_termination();
    return 0;
}
