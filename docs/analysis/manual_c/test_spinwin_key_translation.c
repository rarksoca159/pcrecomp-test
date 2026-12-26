#include "spinwin_key_translation.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

enum {
    CALL_GET_LAYOUT = 1,
    CALL_GET_KEYBOARD_STATE = 2,
    CALL_MAP_VIRTUAL_KEY = 3,
    CALL_TO_ASCII = 4
};

typedef struct KeyboardApiFixture {
    SpinWinKeyboardApi api;
    SpinWinKeyboardLayout keyboard_layout;
    bool keyboard_state_success;
    uint8_t keyboard_state[SPINWIN_KEYBOARD_STATE_SIZE];
    uint32_t scan_code;
    int32_t translated_count;
    uint16_t translated_word;

    unsigned sequence[32];
    unsigned sequence_count;

    uint32_t layout_thread_id;
    uint32_t mapped_virtual_key;
    uint32_t map_type;
    SpinWinKeyboardLayout map_layout;

    uint32_t ascii_virtual_key;
    uint32_t ascii_scan_code;
    uint32_t ascii_flags;
    SpinWinKeyboardLayout ascii_layout;
    uint8_t observed_key_state[SPINWIN_KEYBOARD_STATE_SIZE];
    uint16_t initial_output_word;
    unsigned layout_calls;
    unsigned keyboard_state_calls;
    unsigned map_calls;
    unsigned ascii_calls;
} KeyboardApiFixture;

static void record_call(KeyboardApiFixture *fixture, unsigned call)
{
    assert(fixture->sequence_count <
           sizeof(fixture->sequence) / sizeof(fixture->sequence[0]));
    fixture->sequence[fixture->sequence_count++] = call;
}

static SpinWinKeyboardLayout get_keyboard_layout(
    void *context,
    uint32_t thread_id)
{
    KeyboardApiFixture *fixture = (KeyboardApiFixture *)context;

    record_call(fixture, CALL_GET_LAYOUT);
    fixture->layout_calls += 1u;
    fixture->layout_thread_id = thread_id;
    return fixture->keyboard_layout;
}

static bool get_keyboard_state(
    void *context,
    uint8_t key_state[SPINWIN_KEYBOARD_STATE_SIZE])
{
    KeyboardApiFixture *fixture = (KeyboardApiFixture *)context;

    record_call(fixture, CALL_GET_KEYBOARD_STATE);
    fixture->keyboard_state_calls += 1u;
    if (!fixture->keyboard_state_success)
        return false;

    memcpy(key_state, fixture->keyboard_state, SPINWIN_KEYBOARD_STATE_SIZE);
    return true;
}

static uint32_t map_virtual_key_ex_a(
    void *context,
    uint32_t virtual_key,
    uint32_t map_type,
    SpinWinKeyboardLayout keyboard_layout)
{
    KeyboardApiFixture *fixture = (KeyboardApiFixture *)context;

    record_call(fixture, CALL_MAP_VIRTUAL_KEY);
    fixture->map_calls += 1u;
    fixture->mapped_virtual_key = virtual_key;
    fixture->map_type = map_type;
    fixture->map_layout = keyboard_layout;
    return fixture->scan_code;
}

static int32_t to_ascii_ex(
    void *context,
    uint32_t virtual_key,
    uint32_t scan_code,
    const uint8_t key_state[SPINWIN_KEYBOARD_STATE_SIZE],
    uint16_t *translated_word,
    uint32_t flags,
    SpinWinKeyboardLayout keyboard_layout)
{
    KeyboardApiFixture *fixture = (KeyboardApiFixture *)context;

    record_call(fixture, CALL_TO_ASCII);
    fixture->ascii_calls += 1u;
    fixture->ascii_virtual_key = virtual_key;
    fixture->ascii_scan_code = scan_code;
    fixture->ascii_flags = flags;
    fixture->ascii_layout = keyboard_layout;
    memcpy(fixture->observed_key_state, key_state,
           SPINWIN_KEYBOARD_STATE_SIZE);
    fixture->initial_output_word = *translated_word;
    *translated_word = fixture->translated_word;
    return fixture->translated_count;
}

static void init_fixture(KeyboardApiFixture *fixture)
{
    memset(fixture, 0, sizeof(*fixture));
    fixture->api.context = fixture;
    fixture->api.get_keyboard_layout = get_keyboard_layout;
    fixture->api.get_keyboard_state = get_keyboard_state;
    fixture->api.map_virtual_key_ex_a = map_virtual_key_ex_a;
    fixture->api.to_ascii_ex = to_ascii_ex;
    fixture->keyboard_layout = (SpinWinKeyboardLayout)UINT32_C(0x04090409);
    fixture->keyboard_state_success = true;
    fixture->scan_code = UINT32_C(0x001E);
    fixture->translated_count = 1;
    fixture->translated_word = (uint16_t)'A';
    fixture->keyboard_state[0x10] = 0x80u;
    fixture->keyboard_state[0x41] = 0x01u;
}

static void test_exact_successful_api_order_and_arguments(void)
{
    KeyboardApiFixture fixture;
    uint8_t result;

    init_fixture(&fixture);
    result = spinwin_translate_virtual_key(&fixture.api, 0x41u);

    assert(result == (uint8_t)'A');
    assert(fixture.sequence_count == 4u);
    assert(fixture.sequence[0] == CALL_GET_LAYOUT);
    assert(fixture.sequence[1] == CALL_GET_KEYBOARD_STATE);
    assert(fixture.sequence[2] == CALL_MAP_VIRTUAL_KEY);
    assert(fixture.sequence[3] == CALL_TO_ASCII);

    assert(fixture.layout_calls == 1u);
    assert(fixture.layout_thread_id == 0u);
    assert(fixture.keyboard_state_calls == 1u);
    assert(fixture.map_calls == 1u);
    assert(fixture.mapped_virtual_key == 0x41u);
    assert(fixture.map_type == SPINWIN_MAPVK_VK_TO_VSC);
    assert(fixture.map_layout == fixture.keyboard_layout);
    assert(fixture.ascii_calls == 1u);
    assert(fixture.ascii_virtual_key == 0x41u);
    assert(fixture.ascii_scan_code == fixture.scan_code);
    assert(fixture.ascii_flags == 0u);
    assert(fixture.ascii_layout == fixture.keyboard_layout);
    assert(fixture.initial_output_word == 0u);
    assert(fixture.observed_key_state[0x10] == 0x80u);
    assert(fixture.observed_key_state[0x41] == 0x01u);
}

static void test_get_keyboard_state_failure_stops_remaining_calls(void)
{
    KeyboardApiFixture fixture;

    init_fixture(&fixture);
    fixture.keyboard_state_success = false;

    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == 0u);
    assert(fixture.sequence_count == 2u);
    assert(fixture.sequence[0] == CALL_GET_LAYOUT);
    assert(fixture.sequence[1] == CALL_GET_KEYBOARD_STATE);
    assert(fixture.map_calls == 0u);
    assert(fixture.ascii_calls == 0u);
}

static void test_zero_keyboard_layout_is_forwarded_without_abort(void)
{
    KeyboardApiFixture fixture;

    init_fixture(&fixture);
    fixture.keyboard_layout = (SpinWinKeyboardLayout)0;
    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == (uint8_t)'A');
    assert(fixture.map_layout == (SpinWinKeyboardLayout)0);
    assert(fixture.ascii_layout == (SpinWinKeyboardLayout)0);
    assert(fixture.sequence_count == 4u);
}

static void test_zero_scan_code_does_not_skip_to_ascii(void)
{
    KeyboardApiFixture fixture;

    init_fixture(&fixture);
    fixture.scan_code = 0u;
    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == (uint8_t)'A');
    assert(fixture.ascii_calls == 1u);
    assert(fixture.ascii_scan_code == 0u);
}

static void test_zero_to_ascii_count_returns_zero(void)
{
    KeyboardApiFixture fixture;

    init_fixture(&fixture);
    fixture.translated_count = 0;
    fixture.translated_word = (uint16_t)'A';

    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == 0u);
    assert(fixture.sequence_count == 4u);
}

static void test_nonzero_negative_to_ascii_count_is_not_zero(void)
{
    KeyboardApiFixture fixture;

    init_fixture(&fixture);
    fixture.translated_count = -1;
    fixture.translated_word = (uint16_t)'A';

    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) ==
           (uint8_t)'A');
}

static void test_output_word_boundaries(void)
{
    KeyboardApiFixture fixture;

    init_fixture(&fixture);
    fixture.translated_word = 0x0000u;
    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == 0u);

    fixture.translated_word = 0x00FFu;
    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == 0xFFu);

    fixture.translated_word = 0x0100u;
    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == 0u);

    fixture.translated_word = 0x8000u;
    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == 0u);

    fixture.translated_word = 0xFFFFu;
    assert(spinwin_translate_virtual_key(&fixture.api, 0x41u) == 0u);
}

static void test_incomplete_api_table_returns_zero(void)
{
    KeyboardApiFixture fixture;
    SpinWinKeyboardApi incomplete;

    init_fixture(&fixture);
    incomplete = fixture.api;
    incomplete.to_ascii_ex = NULL;

    assert(spinwin_translate_virtual_key(&incomplete, 0x41u) == 0u);
    assert(fixture.sequence_count == 0u);
}

static void test_null_api_returns_zero(void)
{
    assert(spinwin_translate_virtual_key(NULL, 0x41u) == 0u);
}

int main(void)
{
    test_exact_successful_api_order_and_arguments();
    test_get_keyboard_state_failure_stops_remaining_calls();
    test_zero_keyboard_layout_is_forwarded_without_abort();
    test_zero_scan_code_does_not_skip_to_ascii();
    test_zero_to_ascii_count_returns_zero();
    test_nonzero_negative_to_ascii_count_is_not_zero();
    test_output_word_boundaries();
    test_incomplete_api_table_returns_zero();
    test_null_api_returns_zero();
    return 0;
}
