#include "spinwin_win32_input.h"

#include <assert.h>
#include <stdint.h>

int main(void)
{
    uint8_t keys[SPINWIN_KEY_COUNT] = {0};
    uint32_t changed = 0;

    assert(!spinwin_key_down(keys, &changed, 65u, true));
    assert(keys[65] == 1u);
    assert(changed == UINT32_MAX);
    spinwin_key_up(keys, 65u);
    assert(keys[65] == 3u);
    spinwin_key_up(keys, 66u);
    assert(keys[66] == 0u);
    assert(spinwin_key_down(keys, &changed, 0x1Bu, true));
    assert(!spinwin_key_down(keys, &changed, 0x1Bu, false));

    /* SetCapture only on the 0 -> 1 transition. */
    uint32_t capture_count = 0;
    assert(spinwin_capture_acquire(&capture_count));
    assert(capture_count == 1u);
    assert(!spinwin_capture_acquire(&capture_count));
    assert(capture_count == 2u);
    assert(!spinwin_capture_release(&capture_count));
    assert(capture_count == 1u);
    assert(spinwin_capture_release(&capture_count));
    assert(capture_count == 0u);
    /* A release at zero still asks the host to release, as the guest does. */
    assert(spinwin_capture_release(&capture_count));
    assert(capture_count == 0u);

    int32_t left = 0, left_double = 0;
    spinwin_left_button_down(&left, &left_double, true);
    assert(left == -1 && left_double == -1);
    spinwin_left_button_up(&left, &left_double);
    assert(left == 0 && left_double == 0);

    int32_t right = 0, right_double = 0;
    spinwin_right_button_down(&right, &right_double, false);
    assert(right == -1 && right_double == 0);
    spinwin_right_button_up(&right, &right_double);
    assert(right == 0 && right_double == 0);

    return 0;
}
