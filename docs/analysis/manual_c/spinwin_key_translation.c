#include "spinwin_key_translation.h"

#include <stddef.h>

uint8_t spinwin_translate_virtual_key(
    const SpinWinKeyboardApi *api,
    uint32_t virtual_key)
{
    uint8_t key_state[SPINWIN_KEYBOARD_STATE_SIZE];
    uint16_t translated_word = 0u;
    SpinWinKeyboardLayout keyboard_layout;
    uint32_t scan_code;
    int32_t translated_count;

    if (api == NULL ||
        api->get_keyboard_layout == NULL ||
        api->get_keyboard_state == NULL ||
        api->map_virtual_key_ex_a == NULL ||
        api->to_ascii_ex == NULL) {
        return 0u;
    }

    /* GetKeyboardLayout(0): use the current thread's keyboard layout. */
    keyboard_layout = api->get_keyboard_layout(
        api->context, SPINWIN_KEYBOARD_LAYOUT_CURRENT_THREAD);

    /* The guest returns AL=0 immediately when GetKeyboardState fails. */
    if (!api->get_keyboard_state(api->context, key_state))
        return 0u;

    /*
     * MapVirtualKeyExA(vk, MAPVK_VK_TO_VSC, hkl).
     * The original does not branch on a zero scan-code result.
     */
    scan_code = api->map_virtual_key_ex_a(
        api->context,
        virtual_key,
        SPINWIN_MAPVK_VK_TO_VSC,
        keyboard_layout);

    /*
     * ToAsciiEx(vk, scan, keyState, &word, 0, hkl).
     * The output WORD is zero-initialized by the original stack setup.
     */
    translated_count = api->to_ascii_ex(
        api->context,
        virtual_key,
        scan_code,
        key_state,
        &translated_word,
        SPINWIN_TOASCII_FLAGS,
        keyboard_layout);

    /* The guest tests for equality with zero, not for a positive count. */
    if (translated_count == 0)
        return 0u;

    /*
     * The guest masks the output to 16 bits and accepts only values <= 0xff.
     * This also rejects packed two-character/dead-key words above one byte.
     */
    if ((uint32_t)translated_word > UINT32_C(0xFF))
        return 0u;

    return (uint8_t)translated_word;
}
