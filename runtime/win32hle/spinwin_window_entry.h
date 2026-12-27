#ifndef SPINWIN_WINDOW_ENTRY_H
#define SPINWIN_WINDOW_ENTRY_H

#include <stdint.h>

typedef enum {
    SPINWIN_WINDOW_DEFAULT = 0,
    SPINWIN_WINDOW_DESTROY,
    SPINWIN_WINDOW_KILL_FOCUS,
    SPINWIN_WINDOW_PAINT,
    SPINWIN_WINDOW_ACTIVATE,
    SPINWIN_WINDOW_KEY_DOWN,
    SPINWIN_WINDOW_KEY_UP,
    SPINWIN_WINDOW_MOUSE_MOVE,
    SPINWIN_WINDOW_LEFT_DOWN,
    SPINWIN_WINDOW_LEFT_UP,
    SPINWIN_WINDOW_RIGHT_DOWN,
    SPINWIN_WINDOW_RIGHT_UP,
    SPINWIN_WINDOW_MIDDLE_DOWN,
    SPINWIN_WINDOW_MIDDLE_UP,
    SPINWIN_WINDOW_TOUCH_MOVE,
    SPINWIN_WINDOW_TOUCH_DOWN,
    SPINWIN_WINDOW_TOUCH_UP
} SpinWinWindowAction;

/* The executable's WM_* and Android private-message routing. */
SpinWinWindowAction spinwin_window_classify_message(uint32_t message);
int spinwin_window_escape_quit(uint32_t virtual_key, uint32_t escape_gate);

/* The original main loop targets a four-millisecond frame interval. */
uint32_t spinwin_window_frame_delay(uint32_t frame_start, uint32_t now);

#endif
