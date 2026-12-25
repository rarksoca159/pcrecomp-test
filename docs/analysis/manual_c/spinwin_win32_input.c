#include "spinwin_win32_input.h"

#include <stddef.h>

bool spinwin_key_down(
    uint8_t key_state[SPINWIN_KEY_COUNT],
    uint32_t *keyboard_changed,
    unsigned virtual_key,
    bool escape_action_enabled)
{
    if (virtual_key < SPINWIN_KEY_COUNT) {
        if (key_state != NULL)
            key_state[virtual_key] = 1u;
        if (keyboard_changed != NULL)
            *keyboard_changed = UINT32_MAX;
    }

    /* VK_ESCAPE (0x1B) asks the WNDPROC to shut down when enabled. */
    return virtual_key == 0x1Bu && escape_action_enabled;
}

void spinwin_key_up(
    uint8_t key_state[SPINWIN_KEY_COUNT],
    unsigned virtual_key)
{
    if (key_state == NULL || virtual_key >= SPINWIN_KEY_COUNT)
        return;

    if (key_state[virtual_key] != 0u)
        key_state[virtual_key] = 3u;
}

bool spinwin_capture_acquire(uint32_t *capture_count)
{
    if (capture_count == NULL)
        return false;

    if (*capture_count > 0u) {
        ++*capture_count;
        return false;
    }

    *capture_count = 1u;
    return true;
}

bool spinwin_capture_release(uint32_t *capture_count)
{
    if (capture_count == NULL)
        return false;

    if (*capture_count > 0u)
        --*capture_count;

    if (*capture_count > 0u)
        return false;

    *capture_count = 0u;
    return true;
}

void spinwin_left_button_down(int32_t *left_state, int32_t *double_click_state,
                              bool is_double_click)
{
    if (is_double_click && double_click_state != NULL)
        *double_click_state = -1;
    if (left_state != NULL)
        *left_state = -1;
}

void spinwin_left_button_up(int32_t *left_state, int32_t *double_click_state)
{
    if (double_click_state != NULL)
        *double_click_state = 0;
    if (left_state != NULL)
        *left_state = 0;
}

void spinwin_right_button_down(int32_t *right_state, int32_t *double_click_state,
                               bool is_double_click)
{
    if (is_double_click && double_click_state != NULL)
        *double_click_state = -1;
    if (right_state != NULL)
        *right_state = -1;
}

void spinwin_right_button_up(int32_t *right_state, int32_t *double_click_state)
{
    if (double_click_state != NULL)
        *double_click_state = 0;
    if (right_state != NULL)
        *right_state = 0;
}
