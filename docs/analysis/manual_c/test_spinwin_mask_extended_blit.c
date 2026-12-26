#include "spinwin_mask_extended_blit.h"
#include <assert.h>
#include <stdio.h>

static int surface_cookie;

static SpinWinExtendedBlitRequest make_request(int32_t x, int32_t y,
                                                int32_t source_x,
                                                int32_t source_y,
                                                int32_t width,
                                                int32_t height,
                                                uint32_t flags)
{
    SpinWinExtendedBlitRequest request = {
        x, y, &surface_cookie, source_x, source_y, width, height, flags
    };
    return request;
}

static void test_normal_horizontal_segments_keep_left_to_right_source_order(void)
{
    SpinWinExtendedBlitRequest request =
        make_request(95, 12, 7, 4, 9, 3, SPINWIN_EXTENDED_BLIT_WRAP_X);
    SpinWinExtendedBlitPlan plan =
        spinwin_mask_extended_blit_plan(&request, 100, 60, false);
    assert(plan.request_valid && plan.horizontal_split);
    assert(plan.piece_count == 2U);
    assert(plan.first_width == 5 && plan.second_width == 4);
    assert(plan.pieces[0].source_x == 7);
    assert(plan.pieces[1].source_x == 12);
}

static void test_mirrored_horizontal_segments_reverse_the_source_chunks(void)
{
    SpinWinExtendedBlitRequest request =
        make_request(95, 12, 7, 4, 9, 3, SPINWIN_EXTENDED_BLIT_WRAP_X);
    SpinWinExtendedBlitPlan plan =
        spinwin_mask_extended_blit_plan(&request, 100, 60, true);
    assert(plan.request_valid && plan.horizontal_split);
    assert(plan.piece_count == 2U);
    assert(plan.pieces[0].destination_x == 95);
    assert(plan.pieces[0].source_x == 11);
    assert(plan.pieces[1].destination_x == 0);
    assert(plan.pieces[1].source_x == 7);
    assert(plan.pieces[0].width == 5 && plan.pieces[1].width == 4);
}

static void test_mirrored_mapping_applies_to_both_rows_of_four_way_wrap(void)
{
    SpinWinExtendedBlitRequest request = make_request(
        95, 56, 7, 9, 9, 8,
        SPINWIN_EXTENDED_BLIT_WRAP_X |
        SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y);
    SpinWinExtendedBlitPlan plan =
        spinwin_mask_extended_blit_plan(&request, 100, 60, true);
    assert(plan.horizontal_split && plan.vertical_split);
    assert(plan.piece_count == 4U);
    assert(plan.pieces[0].source_x == 11);
    assert(plan.pieces[1].source_x == 7);
    assert(plan.pieces[2].source_x == 11);
    assert(plan.pieces[3].source_x == 7);
    assert(plan.pieces[0].source_y == 9);
    assert(plan.pieces[1].source_y == 9);
    assert(plan.pieces[2].source_y == 13);
    assert(plan.pieces[3].source_y == 13);
    assert(plan.pieces[0].destination_y == 56);
    assert(plan.pieces[2].destination_y == 0);
}

static void test_vertical_only_split_keeps_source_and_pe_order(void)
{
    SpinWinExtendedBlitRequest request = make_request(
        5, 56, 11, 9, 4, 8,
        SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y);
    SpinWinExtendedBlitPlan plan =
        spinwin_mask_extended_blit_plan(&request, 100, 60, true);
    assert(!plan.horizontal_split && plan.vertical_split);
    assert(plan.piece_count == 2U);
    assert(plan.pieces[0].destination_y == 0);
    assert(plan.pieces[0].source_y == 13);
    assert(plan.pieces[1].destination_y == 56);
    assert(plan.pieces[1].source_y == 9);
    assert(plan.pieces[0].source_x == 11);
    assert(plan.pieces[1].source_x == 11);
}

static void test_metadata_and_null_request(void)
{
    SpinWinExtendedBlitPlan plan =
        spinwin_mask_extended_blit_plan(NULL, 100, 60, true);
    assert(!plan.request_valid && plan.piece_count == 0U);
    assert(SPINWIN_MASK_EXTENDED_BLIT_FUNCTION == UINT32_C(0x0040E780));
}

int main(void)
{
    test_normal_horizontal_segments_keep_left_to_right_source_order();
    test_mirrored_horizontal_segments_reverse_the_source_chunks();
    test_mirrored_mapping_applies_to_both_rows_of_four_way_wrap();
    test_vertical_only_split_keeps_source_and_pe_order();
    test_metadata_and_null_request();
    puts("spinwin_mask_extended_blit: 5 tests passed");
    return 0;
}
