#include "spinwin_display_plan.h"

#include <assert.h>
#include <stdio.h>

static void test_low_color_uses_fullscreen_flip_chain(void)
{
    SpinWinDisplayPlan plan;

    assert(spinwin_choose_display_plan(14U, &plan) == 1);
    assert(plan.path == SPINWIN_DISPLAY_FULLSCREEN_LOW_COLOR);
    assert(plan.cooperative_level_flags == 0x11U);
    assert(plan.primary_surface_desc_flags == 0x21U);
    assert(plan.primary_surface_caps == 0x218U);
    assert(plan.backbuffer_count == 1U);
    assert(plan.creates_offscreen_surface == 0);
    assert(plan.creates_window_clipper == 0);
    assert(plan.pixel_format_source == SPINWIN_PIXEL_FORMAT_PRIMARY_SURFACE);
    assert(plan.forced_display_bits_per_pixel == 16U);
}

static void test_15_bit_uses_windowed_offscreen_surface(void)
{
    SpinWinDisplayPlan plan;

    assert(spinwin_choose_display_plan(15U, &plan) == 1);
    assert(plan.path == SPINWIN_DISPLAY_WINDOWED);
    assert(plan.cooperative_level_flags == 0x08U);
    assert(plan.primary_surface_desc_flags == 0x01U);
    assert(plan.primary_surface_caps == 0x200U);
    assert(plan.backbuffer_count == 0U);
    assert(plan.creates_offscreen_surface == 1);
    assert(plan.offscreen_surface_desc_flags == 0x07U);
    assert(plan.offscreen_surface_caps == 0x40U);
    assert(plan.creates_window_clipper == 1);
    assert(plan.pixel_format_source == SPINWIN_PIXEL_FORMAT_OFFSCREEN_SURFACE);
    assert(plan.forced_display_bits_per_pixel == 0U);
}

static void test_32_bit_uses_same_windowed_path(void)
{
    SpinWinDisplayPlan plan;

    assert(spinwin_choose_display_plan(32U, &plan) == 1);
    assert(plan.path == SPINWIN_DISPLAY_WINDOWED);
    assert(plan.cooperative_level_flags == 0x08U);
    assert(plan.creates_offscreen_surface == 1);
    assert(plan.creates_window_clipper == 1);
}

static void test_fullscreen_toggle_requests_windowed_24_bit(void)
{
    SpinWinDisplayToggleRequest request;

    assert(spinwin_choose_display_toggle(32U, UINT32_MAX, &request) == 1);
    assert(request.new_mode_flag == 0U);
    assert(request.new_bits_per_pixel == 24U);
}

static void test_windowed_toggle_requests_fullscreen_16_bit(void)
{
    SpinWinDisplayToggleRequest request;

    assert(spinwin_choose_display_toggle(32U, 0U, &request) == 1);
    assert(request.new_mode_flag == UINT32_MAX);
    assert(request.new_bits_per_pixel == 16U);
}

static void test_low_color_display_suppresses_toggle(void)
{
    SpinWinDisplayToggleRequest request = {123U, 456U};

    assert(spinwin_choose_display_toggle(14U, 0U, &request) == 0);
    assert(request.new_mode_flag == 123U);
    assert(request.new_bits_per_pixel == 456U);
}

static void test_null_output_is_rejected(void)
{
    assert(spinwin_choose_display_plan(32U, NULL) == 0);
}

int main(void)
{
    test_low_color_uses_fullscreen_flip_chain();
    test_15_bit_uses_windowed_offscreen_surface();
    test_32_bit_uses_same_windowed_path();
    test_fullscreen_toggle_requests_windowed_24_bit();
    test_windowed_toggle_requests_fullscreen_16_bit();
    test_low_color_display_suppresses_toggle();
    test_null_output_is_rejected();

    puts("SpinWin display-plan tests: PASS");
    return 0;
}
