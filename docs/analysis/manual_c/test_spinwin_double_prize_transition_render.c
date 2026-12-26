#include "spinwin_double_prize_transition_render.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static SpinWinDoublePrizeTransitionInput make_input(void)
{
    SpinWinDoublePrizeTransitionInput input;

    memset(&input, 0, sizeof(input));
    input.object_pointer_nonnull = 1U;
    input.progress_pointer_nonnull = 1U;
    input.object_x = 100;
    input.object_y = 200;
    input.object_width = 309;
    input.object_height = 174;
    input.bits_per_pixel_8eccb0 = 16U;
    input.progress = 0.5F;
    return input;
}

static void test_null_pointers_and_completed_transition(void)
{
    SpinWinDoublePrizeTransitionInput input = make_input();
    SpinWinDoublePrizeTransitionResult result;

    result = spinwin_double_prize_transition_render(NULL);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_INVALID);

    input.object_pointer_nonnull = 0U;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_INVALID);

    input.object_pointer_nonnull = 1U;
    input.progress_pointer_nonnull = 0U;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_INVALID);

    input.progress_pointer_nonnull = 1U;
    input.progress = 1.0F;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_NO_DRAW);

    input.progress = 1.25F;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_NO_DRAW);
}

static void test_half_progress_geometry_and_six_outline_order(void)
{
    SpinWinDoublePrizeTransitionInput input = make_input();
    SpinWinDoublePrizeTransitionResult result;
    static const int32_t expected_x[6] = {177, 178, 179, 180, 181, 182};
    static const int32_t expected_y[6] = {243, 244, 245, 246, 247, 248};
    static const int32_t expected_width[6] = {156, 154, 152, 150, 148, 146};
    static const int32_t expected_height[6] = {88, 86, 84, 82, 80, 78};
    static const uint8_t expected_colors[6][3] = {
        {160U, 100U, 16U},
        {216U, 152U, 72U},
        {216U, 152U, 72U},
        {216U, 152U, 72U},
        {160U, 100U, 16U},
        {0U, 0U, 0U}
    };
    size_t i;

    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_DRAW);
    assert(result.normalized_progress == 0.5F);
    assert(fabsf(result.scale - 0.5F) < 0.00001F);
    assert(result.scaled_width == 154);
    assert(result.scaled_height == 87);
    assert(result.center_x == 177);
    assert(result.center_y == 243);
    assert(result.outline_count == 6U);

    for (i = 0U; i < 6U; ++i) {
        assert(result.borders[i].rect.x == expected_x[i]);
        assert(result.borders[i].rect.y == expected_y[i]);
        assert(result.borders[i].rect.width == expected_width[i]);
        assert(result.borders[i].rect.height == expected_height[i]);
        assert(result.borders[i].red == expected_colors[i][0]);
        assert(result.borders[i].green == expected_colors[i][1]);
        assert(result.borders[i].blue == expected_colors[i][2]);
    }

    assert(result.borders[0].packed_color == UINT32_C(0xA322));
    assert(result.borders[1].packed_color == UINT32_C(0xDCC9));
    assert(result.borders[5].packed_color == 0U);
}

static void test_opening_and_close_sentinel_normalization(void)
{
    SpinWinDoublePrizeTransitionInput input = make_input();
    SpinWinDoublePrizeTransitionResult result;

    input.progress = -0.5F;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_DRAW);
    assert(result.normalized_progress == 0.5F);
    assert(fabsf(result.scale - 0.5F) < 0.00001F);

    input.progress = -0.01F;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_DRAW);
    assert(fabsf(result.normalized_progress - 0.99F) < 0.00001F);
    assert(result.scale > 0.0F && result.scale < 0.001F);
    assert(result.scaled_width == 0);
    assert(result.scaled_height == 0);

    input.progress = -1.25F;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.normalized_progress == 0.0F);
    assert(fabsf(result.scale - 1.0F) < 0.00001F);
}

static void test_nan_follows_original_unordered_comparison_path(void)
{
    SpinWinDoublePrizeTransitionInput input = make_input();
    SpinWinDoublePrizeTransitionResult result;
    const uint32_t nan_bits = UINT32_C(0x7FC00000);

    memcpy(&input.progress, &nan_bits, sizeof(nan_bits));
    result = spinwin_double_prize_transition_render(&input);
    assert(result.status == SPINWIN_DOUBLE_PRIZE_TRANSITION_DRAW);
    assert(result.normalized_progress == 0.0F);
    assert(fabsf(result.scale - 1.0F) < 0.00001F);
}

static void test_pack_colors_for_each_supported_display_depth(void)
{
    SpinWinDoublePrizeTransitionInput input = make_input();
    SpinWinDoublePrizeTransitionResult result;

    input.bits_per_pixel_8eccb0 = 15U;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.borders[0].packed_color == UINT32_C(0x5182));
    assert(result.borders[1].packed_color == UINT32_C(0x6E89));

    input.bits_per_pixel_8eccb0 = 24U;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.borders[0].packed_color == UINT32_C(0xA06410));
    assert(result.borders[1].packed_color == UINT32_C(0xD89848));

    input.bits_per_pixel_8eccb0 = 32U;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.borders[0].packed_color == UINT32_C(0xA06410));
    assert(result.borders[1].packed_color == UINT32_C(0xD89848));

    input.bits_per_pixel_8eccb0 = 8U;
    result = spinwin_double_prize_transition_render(&input);
    assert(result.borders[0].packed_color == UINT32_C(0x80));
    assert(result.borders[1].packed_color == UINT32_C(0x80));
}

int main(void)
{
    test_null_pointers_and_completed_transition();
    test_half_progress_geometry_and_six_outline_order();
    test_opening_and_close_sentinel_normalization();
    test_nan_follows_original_unordered_comparison_path();
    test_pack_colors_for_each_supported_display_depth();
    puts("Spin & Win Double Prize transition-render tests: PASS");
    return 0;
}
