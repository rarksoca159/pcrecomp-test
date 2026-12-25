#ifndef SPINWIN_WIN32_INPUT_H
#define SPINWIN_WIN32_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#include "spinwin_interaction.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Mirrors the state writes made by the original WNDPROC. */
bool spinwin_key_down(
    uint8_t key_state[SPINWIN_KEY_COUNT],
    uint32_t *keyboard_changed,
    unsigned virtual_key,
    bool escape_action_enabled);

void spinwin_key_up(
    uint8_t key_state[SPINWIN_KEY_COUNT],
    unsigned virtual_key);

/*
 * Capture reference-count helpers recovered from sub_0040D2C0 and
 * sub_0040D2F0. Return true when the caller should invoke SetCapture or
 * ReleaseCapture respectively.
 */
bool spinwin_capture_acquire(uint32_t *capture_count);
bool spinwin_capture_release(uint32_t *capture_count);

void spinwin_left_button_down(int32_t *left_state, int32_t *double_click_state,
                              bool is_double_click);
void spinwin_left_button_up(int32_t *left_state, int32_t *double_click_state);
void spinwin_right_button_down(int32_t *right_state, int32_t *double_click_state,
                               bool is_double_click);
void spinwin_right_button_up(int32_t *right_state, int32_t *double_click_state);

#ifdef __cplusplus
}
#endif

#endif
