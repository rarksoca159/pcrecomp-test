#ifndef SPINWIN_SCREEN_HOVER_ANIMATION_H
#define SPINWIN_SCREEN_HOVER_ANIMATION_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SPINWIN_HOVER_SCREEN_SPIN 2
#define SPINWIN_HOVER_SCREEN_GAME 3
#define SPINWIN_HOVER_PROGRESS_GLOBAL 0x008EAD3Cu
#define SPINWIN_HOVER_GAME_MODE_GLOBAL 0x008EA718u
#define SPINWIN_HOVER_SPRITES_HANDLE_GLOBAL 0x008EA600u
#define SPINWIN_HOVER_ROOT_OBJECT_GLOBAL 0x008EEEA0u
#define SPINWIN_HOVER_CURRENT_OBJECT_GLOBAL 0x008EC48Cu
#define SPINWIN_HOVER_CURSOR_X_GLOBAL 0x008ECB88u
#define SPINWIN_HOVER_CURSOR_Y_GLOBAL 0x008ECB8Cu
#define SPINWIN_HOVER_DRAW_HELPER 0x00413120u
#define SPINWIN_HOVER_EXPAND_X 3
#define SPINWIN_HOVER_EXPAND_Y 111
#define SPINWIN_HOVER_EXPAND_WIDTH 111
#define SPINWIN_HOVER_EXPAND_HEIGHT 25
#define SPINWIN_HOVER_HOLD_X 3
#define SPINWIN_HOVER_HOLD_Y 162
#define SPINWIN_HOVER_HOLD_WIDTH 162
#define SPINWIN_HOVER_HOLD_HEIGHT 127
#define SPINWIN_HOVER_DRAW_Y 295.0f
#define SPINWIN_HOVER_PROGRESS_SCALE 200.0f
#define SPINWIN_HOVER_PROGRESS_OFFSET 196.0f
#define SPINWIN_HOVER_PROGRESS_STEP 0.1f
typedef struct SpinWinSharedScreenHoverPlan {
    bool applicable;
    bool draw_requested;
    bool pointer_in_expand_region;
    bool pointer_in_hold_region;
    int32_t sprite_frame_index;
    float progress_before;
    float progress_after;
    float sprite_x;
    float sprite_y;
} SpinWinSharedScreenHoverPlan;
/* Root 0x008EEEA0 is registered at (0,0), size 640x480. */
SpinWinSharedScreenHoverPlan spinwin_shared_screen_hover_step(
    int32_t screen_selector, int32_t game_mode, float progress_8ead3c,
    bool root_is_current_hover_target, int32_t cursor_x, int32_t cursor_y);
#ifdef __cplusplus
}
#endif
#endif
