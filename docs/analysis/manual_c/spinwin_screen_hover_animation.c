#include "spinwin_screen_hover_animation.h"
static bool point_in_half_open_rect(int32_t x, int32_t y, int32_t left,
                                    int32_t top, int32_t width, int32_t height)
{
    const int64_t right = (int64_t)left + (int64_t)width;
    const int64_t bottom = (int64_t)top + (int64_t)height;
    return (int64_t)x >= (int64_t)left && (int64_t)x < right &&
           (int64_t)y >= (int64_t)top && (int64_t)y < bottom;
}
SpinWinSharedScreenHoverPlan spinwin_shared_screen_hover_step(
    int32_t screen_selector, int32_t game_mode, float progress_8ead3c,
    bool root_is_current_hover_target, int32_t cursor_x, int32_t cursor_y)
{
    SpinWinSharedScreenHoverPlan plan = {0};
    float next_progress = progress_8ead3c;
    if (screen_selector != SPINWIN_HOVER_SCREEN_SPIN &&
        screen_selector != SPINWIN_HOVER_SCREEN_GAME)
        return plan;
    plan.applicable = true;
    plan.progress_before = progress_8ead3c;
    plan.progress_after = progress_8ead3c;
    plan.sprite_frame_index = game_mode + 65;
    plan.sprite_y = SPINWIN_HOVER_DRAW_Y;
    /* Draw uses incoming progress, before this frame's pointer update. */
    if (progress_8ead3c > 0.0f) {
        plan.draw_requested = true;
        plan.sprite_x = SPINWIN_HOVER_PROGRESS_SCALE * progress_8ead3c -
                        SPINWIN_HOVER_PROGRESS_OFFSET;
    }
    if (root_is_current_hover_target) {
        plan.pointer_in_expand_region = point_in_half_open_rect(
            cursor_x, cursor_y, SPINWIN_HOVER_EXPAND_X, SPINWIN_HOVER_EXPAND_Y,
            SPINWIN_HOVER_EXPAND_WIDTH, SPINWIN_HOVER_EXPAND_HEIGHT);
        plan.pointer_in_hold_region = point_in_half_open_rect(
            cursor_x, cursor_y, SPINWIN_HOVER_HOLD_X, SPINWIN_HOVER_HOLD_Y,
            SPINWIN_HOVER_HOLD_WIDTH, SPINWIN_HOVER_HOLD_HEIGHT);
    }
    if (plan.pointer_in_expand_region) {
        /* An unordered x87 comparison also takes this increment branch. */
        if (!(next_progress >= 1.0f))
            next_progress += SPINWIN_HOVER_PROGRESS_STEP;
    } else if (!plan.pointer_in_hold_region) {
        next_progress -= SPINWIN_HOVER_PROGRESS_STEP;
        /* x87 unordered compare follows the less-than-zero reset branch. */
        if (!(next_progress >= 0.0f))
            next_progress = 0.0f;
    }
    plan.progress_after = next_progress;
    return plan;
}
