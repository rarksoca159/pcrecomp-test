#include "spinwin_mask_blit.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static SpinWinMaskBlitRequest base_request(void)
{
    SpinWinMaskBlitRequest request = {0};
    request.width = 3;
    request.height = 2;
    request.mask_width = 4;
    request.mask_height = 3;
    request.clip_left = 0;
    request.clip_right = 7;
    request.clip_top = 0;
    request.clip_bottom = 5;
    return request;
}

static void test_mask_paints_only_nonzero_pixels_and_respects_pitch(void)
{
    const uint8_t mask[12] = {
        0U, 0xFFU, 0xFFU, 0U,
        0xFFU, 0U, 0xFFU, 0U,
        0xFFU, 0xFFU, 0U, 0U
    };
    uint8_t destination[24];
    SpinWinMaskBlitRequest request = base_request();
    SpinWinMaskBlitPlan plan;
    size_t painted = 0U;

    memset(destination, 0xAA, sizeof(destination));
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_READY);
    assert(spinwin_mask_blit_render(&plan, mask, sizeof(mask), destination,
                                    sizeof(destination), 8U, 16U, &painted) ==
           SPINWIN_MASK_BLIT_RENDER_OK);
    assert(painted == 4U);
    assert(destination[0] == 0xAAU && destination[1] == 0xAAU);
    assert(destination[2] == 0x9EU && destination[3] == 0xF7U);
    assert(destination[4] == 0x9EU && destination[5] == 0xF7U);
    assert(destination[6] == 0xAAU && destination[7] == 0xAAU);
    assert(destination[8] == 0x9EU && destination[9] == 0xF7U);
    assert(destination[10] == 0xAAU && destination[11] == 0xAAU);
    assert(destination[12] == 0x9EU && destination[13] == 0xF7U);
    assert(destination[14] == 0xAAU && destination[15] == 0xAAU);
    assert(destination[16] == 0xAAU && destination[17] == 0xAAU);
    assert(destination[18] == 0xAAU && destination[19] == 0xAAU);
    assert(destination[20] == 0xAAU && destination[21] == 0xAAU);
    assert(destination[22] == 0xAAU && destination[23] == 0xAAU);
}

static void test_left_top_clipping_only_adjusts_source_when_flag_is_set(void)
{
    SpinWinMaskBlitRequest request = base_request();
    SpinWinMaskBlitPlan plan;

    request.destination_x = -1;
    request.destination_y = -1;
    request.source_x = 1;
    request.source_y = 1;
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_READY);
    assert(plan.destination_x == 0 && plan.destination_y == 0);
    assert(plan.width == 2 && plan.height == 1);
    assert(plan.source_x == 1 && plan.source_y == 1);

    request.adjust_source_when_clipped = 1;
    request.secondary_surface_available = false;
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_READY);
    assert(plan.source_x == 2 && plan.source_y == 2);
    assert(!plan.reverse_source_columns);
}

static void test_secondary_surface_selects_reverse_source_traversal(void)
{
    const uint8_t mask[12] = {
        0xFFU, 0U, 0U, 0U,
        0U, 0U, 0xFFU, 0U,
        0xFFU, 0U, 0U, 0U
    };
    uint8_t destination[12];
    SpinWinMaskBlitRequest request = base_request();
    SpinWinMaskBlitPlan plan;
    size_t painted = 0U;

    request.width = 3;
    request.height = 1;
    request.secondary_surface_available = true;
    request.adjust_source_when_clipped = 1;
    memset(destination, 0xAA, sizeof(destination));
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_READY);
    assert(plan.reverse_source_columns);
    assert(spinwin_mask_blit_render(&plan, mask, sizeof(mask), destination,
                                    sizeof(destination), 6U, 16U, &painted) ==
           SPINWIN_MASK_BLIT_RENDER_OK);
    assert(painted == 1U);
    assert(destination[0] == 0xAAU && destination[1] == 0xAAU);
    assert(destination[2] == 0xAAU && destination[3] == 0xAAU);
    assert(destination[4] == 0x9EU && destination[5] == 0xF7U);
}

static void test_right_bottom_clipping_advances_source_in_flagged_mode(void)
{
    SpinWinMaskBlitRequest request = base_request();
    SpinWinMaskBlitPlan plan;

    request.destination_x = 6;
    request.destination_y = 4;
    request.width = 3;
    request.height = 3;
    request.source_x = 0;
    request.source_y = 0;
    request.adjust_source_when_clipped = 1;
    request.secondary_surface_available = true;
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_READY);
    assert(plan.width == 2 && plan.height == 2);
    assert(plan.source_x == 1 && plan.source_y == 0);
    assert(plan.reverse_source_columns);
}

static void test_pixel_formats_15_24_and_32_bit(void)
{
    const uint8_t mask[1] = {0xFFU};
    SpinWinMaskBlitRequest request = base_request();
    SpinWinMaskBlitPlan plan;
    uint8_t destination[4] = {0U, 0U, 0U, 0U};

    request.width = 1;
    request.height = 1;
    request.mask_width = 1;
    request.mask_height = 1;
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_READY);

    assert(spinwin_mask_blit_render(&plan, mask, sizeof(mask), destination,
                                    sizeof(destination), 2U, 15U, NULL) ==
           SPINWIN_MASK_BLIT_RENDER_OK);
    assert(destination[0] == 0xDEU && destination[1] == 0x7BU);

    memset(destination, 0, sizeof(destination));
    assert(spinwin_mask_blit_render(&plan, mask, sizeof(mask), destination,
                                    sizeof(destination), 3U, 24U, NULL) ==
           SPINWIN_MASK_BLIT_RENDER_OK);
    assert(destination[0] == 0xF0U && destination[1] == 0xF0U &&
           destination[2] == 0xF0U);

    memset(destination, 0, sizeof(destination));
    assert(spinwin_mask_blit_render(&plan, mask, sizeof(mask), destination,
                                    sizeof(destination), 4U, 32U, NULL) ==
           SPINWIN_MASK_BLIT_RENDER_OK);
    assert(destination[0] == 0xF0U && destination[1] == 0xF0U &&
           destination[2] == 0xF0U && destination[3] == 0x00U);
}

static void test_clipped_and_invalid_requests(void)
{
    SpinWinMaskBlitRequest request = base_request();
    SpinWinMaskBlitPlan plan;
    const uint8_t mask[12] = {0};
    uint8_t destination[24] = {0};

    request.destination_x = 20;
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_CLIPPED);
    request.destination_x = 0;
    request.source_x = 3;
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_INVALID);

    request.source_x = 0;
    assert(spinwin_mask_blit_plan(&request, &plan) == SPINWIN_MASK_BLIT_PLAN_READY);
    assert(spinwin_mask_blit_render(&plan, mask, sizeof(mask), destination,
                                    sizeof(destination), 8U, 8U, NULL) ==
           SPINWIN_MASK_BLIT_RENDER_UNSUPPORTED_DEPTH);
    assert(spinwin_mask_blit_render(&plan, mask, sizeof(mask), destination,
                                    1U, 8U, 16U, NULL) ==
           SPINWIN_MASK_BLIT_RENDER_BUFFER_TOO_SMALL);
}

int main(void)
{
    test_mask_paints_only_nonzero_pixels_and_respects_pitch();
    test_left_top_clipping_only_adjusts_source_when_flag_is_set();
    test_secondary_surface_selects_reverse_source_traversal();
    test_right_bottom_clipping_advances_source_in_flagged_mode();
    test_pixel_formats_15_24_and_32_bit();
    test_clipped_and_invalid_requests();
    puts("SpinWin masked-backbuffer blit tests: PASS");
    return 0;
}
