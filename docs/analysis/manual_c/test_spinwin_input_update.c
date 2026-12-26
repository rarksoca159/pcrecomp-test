#include "spinwin_input_update.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct TranslationFixture {
    SpinWinKeyboardApi api;
    uint8_t character[256];
    unsigned calls;
    unsigned keys[256];
} TranslationFixture;

static uint8_t translate_key(void *context, unsigned virtual_key)
{
    TranslationFixture *fixture = (TranslationFixture *)context;
    fixture->keys[fixture->calls] = virtual_key;
    fixture->calls += 1u;
    return fixture->character[virtual_key];
}

static uintptr_t fixture_get_keyboard_layout(void *context, uint32_t thread_id)
{
    (void)context;
    (void)thread_id;
    return (uintptr_t)UINT32_C(0x04090409);
}

static bool fixture_get_keyboard_state(
    void *context,
    uint8_t key_state[SPINWIN_KEYBOARD_STATE_SIZE])
{
    (void)context;
    memset(key_state, 0, SPINWIN_KEYBOARD_STATE_SIZE);
    return true;
}

static uint32_t fixture_map_virtual_key(
    void *context,
    uint32_t virtual_key,
    uint32_t map_type,
    uintptr_t keyboard_layout)
{
    (void)context;
    (void)map_type;
    (void)keyboard_layout;
    return virtual_key;
}

static int32_t fixture_to_ascii(
    void *context,
    uint32_t virtual_key,
    uint32_t scan_code,
    const uint8_t key_state[SPINWIN_KEYBOARD_STATE_SIZE],
    uint16_t *translated_word,
    uint32_t flags,
    uintptr_t keyboard_layout)
{
    const uint8_t character = translate_key(context, virtual_key);

    (void)scan_code;
    (void)key_state;
    (void)flags;
    (void)keyboard_layout;
    *translated_word = character;
    return character == 0u ? 0 : 1;
}

static void initialize_translation_api(TranslationFixture *fixture)
{
    fixture->api.context = fixture;
    fixture->api.get_keyboard_layout = fixture_get_keyboard_layout;
    fixture->api.get_keyboard_state = fixture_get_keyboard_state;
    fixture->api.map_virtual_key_ex_a = fixture_map_virtual_key;
    fixture->api.to_ascii_ex = fixture_to_ascii;
}

static SpinWinInputUpdateInput make_input(void)
{
    SpinWinInputUpdateInput input;

    memset(&input, 0, sizeof(input));
    input.get_cursor_pos_succeeded = true;
    input.screen_cursor_x = 700;
    input.screen_cursor_y = 500;
    input.cursor_x_after_screen_to_client = 100;
    input.cursor_y_after_screen_to_client = 80;
    return input;
}

static void init_state(SpinWinInputUpdateState *state)
{
    memset(state, 0, sizeof(*state));
    state->window_handle_8ecba4 = UINT32_C(0x12345678);
    state->text_max_length_8ece74 = 12u;
    state->text_max_character_8eceec = 255u;
    state->text_buffer_capacity = 16u;
}

static void test_windowed_cursor_conversion_and_transient_clear(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();
    SpinWinInputUpdateResult result;

    init_state(&state);
    state.cursor_x_8ecb88 = -1;
    state.cursor_y_8ecb8c = -1;
    state.reset_state.global_008ece7c = UINT32_MAX;

    result = spinwin_input_update_step(&state, &input);

    assert(result.cursor_updated);
    assert(result.screen_to_client_requested);
    assert(result.screen_to_client_window_handle == UINT32_C(0x12345678));
    assert(state.cursor_x_8ecb88 == 100);
    assert(state.cursor_y_8ecb8c == 80);
    assert(state.reset_state.global_008ece7c == 0u);
}

static void test_fullscreen_keeps_screen_coordinates(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();
    SpinWinInputUpdateResult result;

    init_state(&state);
    state.fullscreen_flag_8ed55c = UINT32_MAX;

    result = spinwin_input_update_step(&state, &input);

    assert(result.cursor_updated);
    assert(!result.screen_to_client_requested);
    assert(state.cursor_x_8ecb88 == 700);
    assert(state.cursor_y_8ecb8c == 500);
}

static void test_failed_cursor_poll_preserves_previous_point(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();

    init_state(&state);
    input.get_cursor_pos_succeeded = false;
    state.cursor_x_8ecb88 = 22;
    state.cursor_y_8ecb8c = 33;
    state.reset_state.global_008ece7c = 99u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(!result.cursor_updated);
    assert(!result.screen_to_client_requested);
    assert(state.cursor_x_8ecb88 == 22);
    assert(state.cursor_y_8ecb8c == 33);
    assert(state.reset_state.global_008ece7c == 0u);
}

static void test_normal_key_state_advance(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();

    init_state(&state);
    state.reset_state.key_state_008ecd74[0] = 1u;
    state.reset_state.key_state_008ecd74[1] = 2u;
    state.reset_state.key_state_008ecd74[2] = 3u;
    state.reset_state.key_state_008ecd74[255] = 1u;

    (void)spinwin_input_update_step(&state, &input);

    assert(state.reset_state.key_state_008ecd74[0] == 2u);
    assert(state.reset_state.key_state_008ecd74[1] == 2u);
    assert(state.reset_state.key_state_008ecd74[2] == 0u);
    assert(state.reset_state.key_state_008ecd74[255] == 2u);
}

static void test_return_accepts_text_and_resets_input(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();

    init_state(&state);
    state.text_input_active_8ed564 = UINT32_MAX;
    state.text_callback_address_8ecef4 = UINT32_C(0x004022C0);
    state.reset_state.key_state_008ecd74[0x0D] = 1u;
    state.reset_state.key_state_008ecd74[65] = 1u;
    state.reset_state.global_008ee678 = UINT32_MAX;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.text_event == SPINWIN_TEXT_INPUT_EVENT_ACCEPT);
    assert(!state.text_input_active_8ed564);
    assert(result.text_callback_requested);
    assert(result.text_callback_address == UINT32_C(0x004022C0));
    assert(result.text_callback_argument == 0);
    assert(state.reset_state.key_state_008ecd74[65] == 0u);
    assert(state.reset_state.global_008ee678 == 0u);
}

static void test_escape_cancels_text(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.text_callback_address_8ecef4 = UINT32_C(0x004022C0);
    state.reset_state.key_state_008ecd74[0x1B] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.text_event == SPINWIN_TEXT_INPUT_EVENT_CANCEL);
    assert(result.text_callback_requested);
    assert(result.text_callback_argument == -1);
    assert(state.text_input_active_8ed564 == 0u);
    assert(state.reset_state.key_state_008ecd74[0x1B] == 0u);
}

static void test_special_text_keys_have_priority(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.text_callback_address_8ecef4 = UINT32_C(0x004022C0);
    state.reset_state.key_state_008ecd74[0x0D] = 1u;
    state.reset_state.key_state_008ecd74[0x1B] = 1u;
    state.reset_state.key_state_008ecd74[0x08] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.text_event == SPINWIN_TEXT_INPUT_EVENT_ACCEPT);
    assert(result.text_callback_argument == 0);
    assert(state.text_length_8ecef0 == 0u);
}

static void test_backspace_removes_one_character_and_returns(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();
    uint8_t buffer[8] = "ABC";
    TranslationFixture fixture;

    memset(&fixture, 0, sizeof(fixture));
    initialize_translation_api(&fixture);
    input.keyboard_api = &fixture.api;

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.text_length_8ecef0 = 3u;
    state.text_buffer_8ecf48 = buffer;
    state.text_buffer_capacity = sizeof(buffer);
    state.reset_state.key_state_008ecd74[0x08] = 1u;
    state.reset_state.key_state_008ecd74[65] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.text_event == SPINWIN_TEXT_INPUT_EVENT_BACKSPACE);
    assert(state.text_length_8ecef0 == 2u);
    assert(buffer[2] == 0u);
    assert(state.reset_state.key_state_008ecd74[0x08] == 0u);
    assert(state.reset_state.key_state_008ecd74[65] == 1u);
    assert(fixture.calls == 0u);
}

static void test_backspace_at_empty_text_still_consumes_key(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.reset_state.key_state_008ecd74[0x08] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.text_event == SPINWIN_TEXT_INPUT_EVENT_BACKSPACE);
    assert(state.text_length_8ecef0 == 0u);
    assert(state.reset_state.key_state_008ecd74[0x08] == 0u);
}

static void test_text_translation_appends_printable_bytes_in_key_order(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();
    TranslationFixture fixture;
    uint8_t buffer[8] = {0};

    memset(&fixture, 0, sizeof(fixture));
    fixture.character[65] = (uint8_t)'A';
    fixture.character[66] = (uint8_t)'B';
    fixture.character[67] = (uint8_t)'\n';
    initialize_translation_api(&fixture);
    input.keyboard_api = &fixture.api;

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.text_max_length_8ece74 = 8u;
    state.text_buffer_8ecf48 = buffer;
    state.text_buffer_capacity = sizeof(buffer);
    state.reset_state.key_state_008ecd74[67] = 1u;
    state.reset_state.key_state_008ecd74[66] = 1u;
    state.reset_state.key_state_008ecd74[65] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.keys_translated == 3u);
    assert(result.characters_appended == 2u);
    assert(result.characters_rejected == 1u);
    assert(fixture.calls == 3u);
    assert(fixture.keys[0] == 65u);
    assert(fixture.keys[1] == 66u);
    assert(fixture.keys[2] == 67u);
    assert(buffer[0] == (uint8_t)'A');
    assert(buffer[1] == (uint8_t)'B');
    assert(buffer[2] == 0u);
    assert(state.text_length_8ecef0 == 2u);
    assert(state.reset_state.key_state_008ecd74[65] == 0u);
    assert(state.reset_state.key_state_008ecd74[66] == 0u);
    assert(state.reset_state.key_state_008ecd74[67] == 0u);
}

static void test_max_length_skips_translation_and_keeps_nul_space(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();
    TranslationFixture fixture;
    uint8_t buffer[5] = "ABCD";

    memset(&fixture, 0, sizeof(fixture));
    fixture.character[65] = (uint8_t)'X';
    initialize_translation_api(&fixture);
    input.keyboard_api = &fixture.api;

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.text_max_length_8ece74 = 5u;
    state.text_length_8ecef0 = 4u;
    state.text_buffer_8ecf48 = buffer;
    state.text_buffer_capacity = sizeof(buffer);
    state.reset_state.key_state_008ecd74[65] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.keys_skipped_for_buffer_limit == 1u);
    assert(result.keys_translated == 0u);
    assert(fixture.calls == 0u);
    assert(state.text_length_8ecef0 == 4u);
    assert(state.reset_state.key_state_008ecd74[65] == 0u);
    assert(buffer[4] == 0u);
}

static void test_signed_byte_filter_rejects_high_ascii(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();
    TranslationFixture fixture;
    uint8_t buffer[8] = {0};

    memset(&fixture, 0, sizeof(fixture));
    fixture.character[65] = 0xE9u;
    initialize_translation_api(&fixture);
    input.keyboard_api = &fixture.api;

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.text_buffer_8ecf48 = buffer;
    state.text_buffer_capacity = sizeof(buffer);
    state.reset_state.key_state_008ecd74[65] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.characters_rejected == 1u);
    assert(result.characters_appended == 0u);
    assert(state.text_length_8ecef0 == 0u);
    assert(buffer[0] == 0u);
}

static void test_missing_callback_still_closes_text_input(void)
{
    SpinWinInputUpdateState state;
    SpinWinInputUpdateInput input = make_input();

    init_state(&state);
    state.text_input_active_8ed564 = 1u;
    state.text_callback_address_8ecef4 = 0u;
    state.reset_state.key_state_008ecd74[0x0D] = 1u;

    const SpinWinInputUpdateResult result =
        spinwin_input_update_step(&state, &input);

    assert(result.text_event == SPINWIN_TEXT_INPUT_EVENT_ACCEPT);
    assert(!result.text_callback_requested);
    assert(state.text_input_active_8ed564 == 0u);
}

static void test_null_inputs_are_safe(void)
{
    SpinWinInputUpdateInput input = make_input();
    const SpinWinInputUpdateResult a =
        spinwin_input_update_step(NULL, &input);
    const SpinWinInputUpdateResult b =
        spinwin_input_update_step(NULL, NULL);

    assert(!a.cursor_updated);
    assert(a.text_event == SPINWIN_TEXT_INPUT_EVENT_NONE);
    assert(!b.cursor_updated);
}

int main(void)
{
    test_windowed_cursor_conversion_and_transient_clear();
    test_fullscreen_keeps_screen_coordinates();
    test_failed_cursor_poll_preserves_previous_point();
    test_normal_key_state_advance();
    test_return_accepts_text_and_resets_input();
    test_escape_cancels_text();
    test_special_text_keys_have_priority();
    test_backspace_removes_one_character_and_returns();
    test_backspace_at_empty_text_still_consumes_key();
    test_text_translation_appends_printable_bytes_in_key_order();
    test_max_length_skips_translation_and_keeps_nul_space();
    test_signed_byte_filter_rejects_high_ascii();
    test_missing_callback_still_closes_text_input();
    test_null_inputs_are_safe();
    return 0;
}
