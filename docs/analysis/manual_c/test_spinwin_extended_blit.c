#include "spinwin_extended_blit.h"

#include <assert.h>
#include <stdio.h>

static int surface_cookie;

static SpinWinExtendedBlitRequest request(int32_t x, int32_t y,
                                           int32_t sx, int32_t sy,
                                           int32_t width, int32_t height,
                                           uint32_t flags)
{
    SpinWinExtendedBlitRequest r;
    r.destination_x = x;
    r.destination_y = y;
    r.surface_record = &surface_cookie;
    r.source_x = sx;
    r.source_y = sy;
    r.width = width;
    r.height = height;
    r.flags = flags;
    return r;
}

static void test_zero_flags_forward_one_unchanged_blit(void)
{
    SpinWinExtendedBlitRequest r = request(95, 57, 10, 20, 13, 8, 0);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.request_valid && p.piece_count == 1);
    assert(!p.horizontal_split && !p.vertical_split);
    assert(p.pieces[0].destination_x == 95);
    assert(p.pieces[0].destination_y == 57);
    assert(p.pieces[0].source_x == 10 && p.pieces[0].source_y == 20);
    assert(p.pieces[0].width == 13 && p.pieces[0].height == 8);
    assert(p.pieces[0].surface_record == r.surface_record);
}

static void test_horizontal_negative_position_wraps_once(void)
{
    SpinWinExtendedBlitRequest r = request(-5, 12, 3, 4, 5, 6,
                                            SPINWIN_EXTENDED_BLIT_WRAP_X);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.adjusted_destination_x == 95);
    assert(!p.horizontal_split && p.piece_count == 1);
    assert(p.pieces[0].destination_x == 95);
}

static void test_horizontal_right_edge_splits_into_two_calls(void)
{
    SpinWinExtendedBlitRequest r = request(95, 12, 20, 7, 9, 6,
                                            SPINWIN_EXTENDED_BLIT_WRAP_X);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.horizontal_split && !p.vertical_split);
    assert(p.first_width == 5 && p.second_width == 4);
    assert(p.piece_count == 2);
    assert(p.pieces[0].destination_x == 95 && p.pieces[0].width == 5);
    assert(p.pieces[0].source_x == 20);
    assert(p.pieces[1].destination_x == 0 && p.pieces[1].width == 4);
    assert(p.pieces[1].source_x == 25);
    assert(p.pieces[1].destination_y == 12 && p.pieces[1].source_y == 7);
}

static void test_horizontal_exact_boundary_does_not_split(void)
{
    SpinWinExtendedBlitRequest r = request(92, 0, 3, 4, 8, 5,
                                            SPINWIN_EXTENDED_BLIT_WRAP_X);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(!p.horizontal_split && p.piece_count == 1);
    assert(p.first_width == 8 && p.second_width == 0);
}

static void test_negative_y_uses_only_its_own_flag(void)
{
    SpinWinExtendedBlitRequest r = request(5, -5, 3, 4, 8, 5,
                         SPINWIN_EXTENDED_BLIT_WRAP_NEGATIVE_Y);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.adjusted_destination_y == 55);
    assert(!p.vertical_split && p.piece_count == 1);
}

static void test_positive_y_wrap_uses_bit_four(void)
{
    SpinWinExtendedBlitRequest r = request(5, 60, 3, 4, 8, 5,
                         SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.adjusted_destination_y == 0);
    assert(!p.vertical_split && p.piece_count == 1);
}

static void test_vertical_only_split_preserves_pe_call_order(void)
{
    SpinWinExtendedBlitRequest r = request(15, 56, 6, 9, 12, 8,
                         SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.vertical_split && !p.horizontal_split);
    assert(p.first_height == 4 && p.second_height == 4);
    assert(p.piece_count == 2);
    /* The executable submits the bottom segment before the top segment. */
    assert(p.pieces[0].destination_y == 0);
    assert(p.pieces[0].source_y == 13 && p.pieces[0].height == 4);
    assert(p.pieces[1].destination_y == 56);
    assert(p.pieces[1].source_y == 9 && p.pieces[1].height == 4);
}

static void test_both_axes_split_into_four_ordered_quadrants(void)
{
    SpinWinExtendedBlitRequest r = request(95, 56, 20, 30, 9, 8,
        SPINWIN_EXTENDED_BLIT_WRAP_X |
        SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.horizontal_split && p.vertical_split);
    assert(p.first_width == 5 && p.second_width == 4);
    assert(p.first_height == 4 && p.second_height == 4);
    assert(p.piece_count == 4);
    /* Top-left. */
    assert(p.pieces[0].destination_x == 95 && p.pieces[0].destination_y == 56);
    assert(p.pieces[0].source_x == 20 && p.pieces[0].source_y == 30);
    assert(p.pieces[0].width == 5 && p.pieces[0].height == 4);
    /* Top-right. */
    assert(p.pieces[1].destination_x == 0 && p.pieces[1].destination_y == 56);
    assert(p.pieces[1].source_x == 25 && p.pieces[1].source_y == 30);
    /* Bottom-left. */
    assert(p.pieces[2].destination_x == 95 && p.pieces[2].destination_y == 0);
    assert(p.pieces[2].source_x == 20 && p.pieces[2].source_y == 34);
    /* Bottom-right. */
    assert(p.pieces[3].destination_x == 0 && p.pieces[3].destination_y == 0);
    assert(p.pieces[3].source_x == 25 && p.pieces[3].source_y == 34);
    for (size_t i = 0; i < p.piece_count; ++i)
        assert(p.pieces[i].surface_record == r.surface_record);
}

static void test_flag_two_does_not_normalize_positive_y(void)
{
    SpinWinExtendedBlitRequest r = request(1, 65, 0, 0, 8, 4,
                         SPINWIN_EXTENDED_BLIT_WRAP_NEGATIVE_Y);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.adjusted_destination_y == 65);
    assert(p.vertical_split);
    assert(p.piece_count == 2);
}

static void test_flag_four_does_not_normalize_negative_y(void)
{
    SpinWinExtendedBlitRequest r = request(1, -3, 0, 0, 8, 2,
                         SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.adjusted_destination_y == -3);
    assert(!p.vertical_split && p.piece_count == 1);
}

static void test_vertical_flag_bits_can_both_be_set(void)
{
    SpinWinExtendedBlitRequest r = request(1, -65, 0, 0, 8, 2,
        SPINWIN_EXTENDED_BLIT_WRAP_NEGATIVE_Y |
        SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    /* The original makes one negative correction, then tests the upper bound. */
    assert(p.adjusted_destination_y == -5);
}

static void test_unknown_flag_bits_do_not_change_geometry(void)
{
    SpinWinExtendedBlitRequest r = request(-15, 70, 2, 3, 8, 9, 0x80u);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.piece_count == 1);
    assert(p.adjusted_destination_x == -15 && p.adjusted_destination_y == 70);
    assert(p.pieces[0].width == 8 && p.pieces[0].height == 9);
}

static void test_horizontal_adjustment_is_only_one_period(void)
{
    SpinWinExtendedBlitRequest r = request(-205, 0, 0, 0, 10, 10,
                                            SPINWIN_EXTENDED_BLIT_WRAP_X);
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(&r, 100, 60);
    assert(p.adjusted_destination_x == -105);
    assert(p.piece_count == 1);
}

static void test_null_request_returns_empty_plan(void)
{
    SpinWinExtendedBlitPlan p = spinwin_extended_blit_plan(NULL, 100, 60);
    assert(!p.request_valid && p.piece_count == 0);
}

static void test_metadata_addresses_and_capacity(void)
{
    assert(SPINWIN_EXTENDED_BLIT_FUNCTION == 0x0040E5E0u);
    assert(SPINWIN_DIRECT_BLIT_FUNCTION == 0x0040E0E0u);
    assert(SPINWIN_EXTENDED_BLIT_WIDTH_GLOBAL == 0x008ECBA8u);
    assert(SPINWIN_EXTENDED_BLIT_HEIGHT_GLOBAL == 0x008ECE84u);
    assert(SPINWIN_EXTENDED_BLIT_MAX_PIECES == 4u);
}

int main(void)
{
    test_zero_flags_forward_one_unchanged_blit();
    test_horizontal_negative_position_wraps_once();
    test_horizontal_right_edge_splits_into_two_calls();
    test_horizontal_exact_boundary_does_not_split();
    test_negative_y_uses_only_its_own_flag();
    test_positive_y_wrap_uses_bit_four();
    test_vertical_only_split_preserves_pe_call_order();
    test_both_axes_split_into_four_ordered_quadrants();
    test_flag_two_does_not_normalize_positive_y();
    test_flag_four_does_not_normalize_negative_y();
    test_vertical_flag_bits_can_both_be_set();
    test_unknown_flag_bits_do_not_change_geometry();
    test_horizontal_adjustment_is_only_one_period();
    test_null_request_returns_empty_plan();
    test_metadata_addresses_and_capacity();
    puts("spinwin_extended_blit: 15 tests passed");
    return 0;
}
