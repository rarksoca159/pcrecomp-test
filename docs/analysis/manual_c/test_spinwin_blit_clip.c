#include "spinwin_blit_clip.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_left_clip_advances_source_x(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    SpinWinBlitRect rect = {-3, 2, 10, 20, 8, 3};

    assert(spinwin_clip_blit_rect(&bounds, &rect) == 1);
    assert(rect.destination_x == 0);
    assert(rect.destination_y == 2);
    assert(rect.source_x == 13);
    assert(rect.source_y == 20);
    assert(rect.width == 5);
    assert(rect.height == 3);
}

static void test_right_clip_reduces_width(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    SpinWinBlitRect rect = {7, 2, 30, 40, 5, 3};

    assert(spinwin_clip_blit_rect(&bounds, &rect) == 1);
    assert(rect.destination_x == 7);
    assert(rect.source_x == 30);
    assert(rect.width == 3);
    assert(rect.height == 3);
}

static void test_top_clip_advances_source_y(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    SpinWinBlitRect rect = {2, -2, 4, 10, 4, 5};

    assert(spinwin_clip_blit_rect(&bounds, &rect) == 1);
    assert(rect.destination_y == 0);
    assert(rect.source_y == 12);
    assert(rect.width == 4);
    assert(rect.height == 3);
}

static void test_bottom_clip_reduces_height(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    SpinWinBlitRect rect = {2, 6, 7, 8, 4, 4};

    assert(spinwin_clip_blit_rect(&bounds, &rect) == 1);
    assert(rect.destination_y == 6);
    assert(rect.source_y == 8);
    assert(rect.width == 4);
    assert(rect.height == 2);
}

static void test_corner_clip_moves_both_source_axes(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    SpinWinBlitRect rect = {-2, -1, 10, 20, 5, 4};

    assert(spinwin_clip_blit_rect(&bounds, &rect) == 1);
    assert(rect.destination_x == 0 && rect.destination_y == 0);
    assert(rect.source_x == 12 && rect.source_y == 21);
    assert(rect.width == 3 && rect.height == 3);
}

static void test_exact_inclusive_edges_are_not_clipped(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    SpinWinBlitRect rect = {8, 6, 40, 50, 2, 2};

    assert(spinwin_clip_blit_rect(&bounds, &rect) == 1);
    assert(rect.destination_x == 8 && rect.destination_y == 6);
    assert(rect.width == 2 && rect.height == 2);
}

static void test_fully_outside_rectangles_are_unchanged(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    SpinWinBlitRect left = {-10, 1, 3, 4, 3, 2};
    SpinWinBlitRect below = {1, 20, 3, 4, 2, 2};
    const SpinWinBlitRect left_before = left;
    const SpinWinBlitRect below_before = below;

    assert(spinwin_clip_blit_rect(&bounds, &left) == 0);
    assert(spinwin_clip_blit_rect(&bounds, &below) == 0);
    assert(left.destination_x == left_before.destination_x);
    assert(left.source_x == left_before.source_x);
    assert(left.width == left_before.width);
    assert(below.destination_y == below_before.destination_y);
    assert(below.source_y == below_before.source_y);
    assert(below.height == below_before.height);
}

static void test_invalid_inputs_and_source_overflow(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinClipBounds invalid_bounds = {5, 4, 0, 7};
    SpinWinBlitRect rect = {1, 1, INT32_MAX - 1, 0, 4, 2};
    const SpinWinBlitRect before = rect;

    assert(spinwin_clip_blit_rect(NULL, &rect) == -1);
    assert(spinwin_clip_blit_rect(&invalid_bounds, &rect) == -1);
    assert(spinwin_clip_blit_rect(&bounds, NULL) == -1);
    assert(spinwin_clip_blit_rect(&bounds, &rect) == -1);
    assert(rect.source_x == before.source_x && rect.width == before.width);
}

int main(void)
{
    test_left_clip_advances_source_x();
    test_right_clip_reduces_width();
    test_top_clip_advances_source_y();
    test_bottom_clip_reduces_height();
    test_corner_clip_moves_both_source_axes();
    test_exact_inclusive_edges_are_not_clipped();
    test_fully_outside_rectangles_are_unchanged();
    test_invalid_inputs_and_source_overflow();

    puts("SpinWin Blit clipping tests: PASS");
    return 0;
}
