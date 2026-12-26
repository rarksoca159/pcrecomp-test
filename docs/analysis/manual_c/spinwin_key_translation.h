#ifndef SPINWIN_KEY_TRANSLATION_H
#define SPINWIN_KEY_TRANSLATION_H

#include <stdbool.h>
#include <stdint.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_KEYBOARD_STATE_SIZE 256u
#define SPINWIN_KEYBOARD_LAYOUT_CURRENT_THREAD 0u
#define SPINWIN_MAPVK_VK_TO_VSC 0u
#define SPINWIN_TOASCII_FLAGS 0u

#define SPINWIN_IAT_GET_KEYBOARD_LAYOUT  UINT32_C(0x0041D154)
#define SPINWIN_IAT_GET_KEYBOARD_STATE   UINT32_C(0x0041D150)
#define SPINWIN_IAT_MAP_VIRTUAL_KEY_EX_A UINT32_C(0x0041D1AC)
#define SPINWIN_IAT_TO_ASCII_EX          UINT32_C(0x0041D14C)

typedef uintptr_t SpinWinKeyboardLayout;

typedef SpinWinKeyboardLayout (*SpinWinGetKeyboardLayoutFn)(
    void *context,
    uint32_t thread_id);

typedef bool (*SpinWinGetKeyboardStateFn)(
    void *context,
    uint8_t key_state[SPINWIN_KEYBOARD_STATE_SIZE]);

typedef uint32_t (*SpinWinMapVirtualKeyExAFn)(
    void *context,
    uint32_t virtual_key,
    uint32_t map_type,
    SpinWinKeyboardLayout keyboard_layout);

typedef int32_t (*SpinWinToAsciiExFn)(
    void *context,
    uint32_t virtual_key,
    uint32_t scan_code,
    const uint8_t key_state[SPINWIN_KEYBOARD_STATE_SIZE],
    uint16_t *translated_word,
    uint32_t flags,
    SpinWinKeyboardLayout keyboard_layout);

/* Injectable Win32 API boundary, preserving the original call signatures. */
typedef struct SpinWinKeyboardApi {
    void *context;
    SpinWinGetKeyboardLayoutFn get_keyboard_layout;
    SpinWinGetKeyboardStateFn get_keyboard_state;
    SpinWinMapVirtualKeyExAFn map_virtual_key_ex_a;
    SpinWinToAsciiExFn to_ascii_ex;
} SpinWinKeyboardApi;

/*
 * Reconstructs sub_0040EF10. Returns AL from the guest function, or zero when
 * keyboard-state retrieval fails, ToAsciiEx returns zero, or its WORD output
 * is outside the inclusive range 0x0000..0x00FF.
 *
 * The callback table is a portable adapter for the four original Win32 APIs;
 * a null/incomplete table safely returns zero without invoking any callback.
 */
uint8_t spinwin_translate_virtual_key(
    const SpinWinKeyboardApi *api,
    uint32_t virtual_key);

#ifdef __cplusplus
}
#endif

#endif
