#ifndef SPINWIN_INPUT_UPDATE_H
#define SPINWIN_INPUT_UPDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "spinwin_input_reset.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t (*SpinWinInputCharacterTranslator)(
    void *context,
    unsigned virtual_key);

typedef enum SpinWinTextInputEvent {
    SPINWIN_TEXT_INPUT_EVENT_NONE = 0,
    SPINWIN_TEXT_INPUT_EVENT_ACCEPT = 1,
    SPINWIN_TEXT_INPUT_EVENT_CANCEL = 2,
    SPINWIN_TEXT_INPUT_EVENT_BACKSPACE = 3
} SpinWinTextInputEvent;

/*
 * Host-side state read/written by sub_0040F000. The embedded reset state
 * contains the 256-byte key table and the address-named transient globals.
 */
typedef struct SpinWinInputUpdateState {
    SpinWinInputResetState reset_state;

    int32_t cursor_x_8ecb88;
    int32_t cursor_y_8ecb8c;
    uint32_t window_handle_8ecba4;
    uint32_t fullscreen_flag_8ed55c;

    uint32_t text_input_active_8ed564;
    uint32_t text_max_length_8ece74;
    uint32_t text_length_8ecef0;
    uint32_t text_max_character_8eceec;
    uint8_t *text_buffer_8ecf48;
    size_t text_buffer_capacity;
    uint32_t text_callback_address_8ecef4;
} SpinWinInputUpdateState;

/*
 * Values observed during the cursor poll. When windowed, the caller supplies
 * the POINT values after ScreenToClient has run. The original ignores that
 * API's BOOL return and stores the POINT regardless.
 */
typedef struct SpinWinInputUpdateInput {
    bool get_cursor_pos_succeeded;
    int32_t screen_cursor_x;
    int32_t screen_cursor_y;
    int32_t cursor_x_after_screen_to_client;
    int32_t cursor_y_after_screen_to_client;

    SpinWinInputCharacterTranslator translate_character;
    void *translator_context;
} SpinWinInputUpdateInput;

typedef struct SpinWinInputUpdateResult {
    bool cursor_updated;
    bool screen_to_client_requested;
    uint32_t screen_to_client_window_handle;

    SpinWinTextInputEvent text_event;
    bool text_callback_requested;
    uint32_t text_callback_address;
    int32_t text_callback_argument;

    uint32_t keys_translated;
    uint32_t characters_appended;
    uint32_t characters_rejected;
    uint32_t keys_skipped_for_buffer_limit;
    uint32_t buffer_writes_suppressed;
} SpinWinInputUpdateResult;

/* Reconstructs guest function sub_0040F000 (0x0040F000). */
SpinWinInputUpdateResult spinwin_input_update_step(
    SpinWinInputUpdateState *state,
    const SpinWinInputUpdateInput *input);

#ifdef __cplusplus
}
#endif

#endif
