#include "spinwin_screen_hover_animation.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static SpinWinSharedScreenHoverPlan step(int32_t screen, float progress,
    bool active, int32_t x, int32_t y)
{
    return spinwin_shared_screen_hover_step(screen, 2, progress, active, x, y);
}
static void test_screen_gate(void)
{
    SpinWinSharedScreenHoverPlan p = step(1, 1.0f, true, 10, 120);
    assert(!p.applicable && !p.draw_requested && p.progress_before == 0.0f);
    assert(step(2, 0.0f, false, 0, 0).applicable);
    assert(step(3, 0.0f, false, 0, 0).applicable);
}
static void test_draw_order_and_mode_frame(void)
{
    SpinWinSharedScreenHoverPlan p = step(3, 0.9f, true, 10, 120);
    assert(p.draw_requested && p.sprite_frame_index == 67);
    assert(p.sprite_x == -16.0f && p.sprite_y == 295.0f);
    assert(p.pointer_in_expand_region && p.progress_after > p.progress_before);
    p = spinwin_shared_screen_hover_step(2, 4, 0.5f, true, 10, 120);
    assert(p.sprite_frame_index == 69 && p.sprite_x == -96.0f);
    assert(p.progress_after == 0.6f);
}
static void test_nonpositive_does_not_draw_but_input_updates(void)
{
    SpinWinSharedScreenHoverPlan p = step(2, 0.0f, true, 10, 120);
    assert(!p.draw_requested && p.progress_after == 0.1f);
    p = step(3, -0.2f, false, 500, 500);
    assert(!p.draw_requested && p.progress_after == 0.0f);
}
static void test_expand_region_half_open_edges(void)
{
    SpinWinSharedScreenHoverPlan p = step(3, 0.4f, true, 3, 111);
    assert(p.pointer_in_expand_region && p.progress_after == 0.5f);
    p = step(3, 0.4f, true, 113, 135);
    assert(p.pointer_in_expand_region && p.progress_after == 0.5f);
    p = step(3, 0.4f, true, 114, 135);
    assert(!p.pointer_in_expand_region &&
           fabsf(p.progress_after - 0.3f) < 0.00001f);
    p = step(3, 0.4f, true, 113, 136);
    assert(!p.pointer_in_expand_region &&
           fabsf(p.progress_after - 0.3f) < 0.00001f);
}
static void test_root_must_be_current_hover_target(void)
{
    SpinWinSharedScreenHoverPlan p = step(3, 0.5f, false, 10, 120);
    assert(!p.pointer_in_expand_region && !p.pointer_in_hold_region);
    assert(fabsf(p.progress_after - 0.4f) < 0.00001f);
}
static void test_increment_gate_and_original_overshoot(void)
{
    SpinWinSharedScreenHoverPlan p = step(3, 1.0f, true, 10, 120);
    assert(p.progress_after == 1.0f);
    p = step(3, 0.95f, true, 10, 120);
    assert(p.progress_after > 1.0f);
    assert(fabsf(p.progress_after - 1.05f) < 0.00001f);
}
static void test_hold_region_prevents_decrement(void)
{
    SpinWinSharedScreenHoverPlan p = step(3, 0.7f, true, 3, 162);
    assert(p.pointer_in_hold_region && !p.pointer_in_expand_region);
    assert(p.progress_after == 0.7f);
    p = step(3, 0.7f, true, 164, 288);
    assert(p.pointer_in_hold_region && p.progress_after == 0.7f);
}
static void test_hold_region_half_open_edges(void)
{
    SpinWinSharedScreenHoverPlan p = step(3, 0.7f, true, 164, 288);
    assert(p.pointer_in_hold_region);
    p = step(3, 0.7f, true, 165, 288);
    assert(!p.pointer_in_hold_region &&
           fabsf(p.progress_after - 0.6f) < 0.00001f);
    p = step(3, 0.7f, true, 164, 289);
    assert(!p.pointer_in_hold_region &&
           fabsf(p.progress_after - 0.6f) < 0.00001f);
}
static void test_unhovered_decrement_and_zero_clamp(void)
{
    SpinWinSharedScreenHoverPlan p = step(2, 0.5f, true, 400, 400);
    assert(!p.pointer_in_expand_region && !p.pointer_in_hold_region);
    assert(fabsf(p.progress_after - 0.4f) < 0.00001f);
    p = step(2, 0.05f, true, 400, 400);
    assert(p.progress_after == 0.0f);
}
static void test_expand_from_zero_and_negative(void)
{
    SpinWinSharedScreenHoverPlan p = step(3, 0.0f, true, 10, 120);
    assert(p.progress_after == 0.1f);
    p = step(3, -0.1f, true, 10, 120);
    assert(p.progress_after == 0.0f);
}
static void test_nan_matches_unordered_x87_branches(void)
{
    const float value = NAN;
    SpinWinSharedScreenHoverPlan p = step(3, value, true, 10, 120);
    assert(!p.draw_requested && isnan(p.progress_after));
    p = step(3, value, false, 400, 400);
    assert(p.progress_after == 0.0f);
}
static void test_all_five_mode_indices(void)
{
    int32_t mode;
    for (mode = 0; mode <= 4; ++mode) {
        SpinWinSharedScreenHoverPlan p =
            spinwin_shared_screen_hover_step(3, mode, 0.25f, true, 400, 400);
        assert(p.sprite_frame_index == mode + 65);
    }
}
int main(void)
{
    test_screen_gate();
    test_draw_order_and_mode_frame();
    test_nonpositive_does_not_draw_but_input_updates();
    test_expand_region_half_open_edges();
    test_root_must_be_current_hover_target();
    test_increment_gate_and_original_overshoot();
    test_hold_region_prevents_decrement();
    test_hold_region_half_open_edges();
    test_unhovered_decrement_and_zero_clamp();
    test_expand_from_zero_and_negative();
    test_nan_matches_unordered_x87_branches();
    test_all_five_mode_indices();
    puts("spinwin_screen_hover_animation: 12 tests passed");
    return 0;
}
