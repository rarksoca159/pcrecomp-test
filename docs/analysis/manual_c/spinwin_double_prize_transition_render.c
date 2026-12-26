#include "spinwin_double_prize_transition_render.h"

#include "spinwin_pixel_ops.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

static int32_t truncate_to_int32(long double value)
{
    return (int32_t)value;
}

static int32_t add_checked(int32_t left, int32_t right, int32_t *result)
{
    const int64_t sum = (int64_t)left + (int64_t)right;

    if (result == NULL || sum < INT32_MIN || sum > INT32_MAX) {
        return 0;
    }

    *result = (int32_t)sum;
    return 1;
}

static SpinWinDoublePrizeTransitionBorder make_border(
    int32_t x,
    int32_t y,
    int32_t width,
    int32_t height,
    uint8_t red,
    uint8_t green,
    uint8_t blue,
    uint32_t bits_per_pixel)
{
    SpinWinDoublePrizeTransitionBorder border;

    border.rect.x = x;
    border.rect.y = y;
    border.rect.width = width;
    border.rect.height = height;
    border.red = red;
    border.green = green;
    border.blue = blue;
    border.packed_color = spinwin_pack_rgb_for_depth(
        red, green, blue, bits_per_pixel);
    return border;
}

SpinWinDoublePrizeTransitionResult spinwin_double_prize_transition_render(
    const SpinWinDoublePrizeTransitionInput *input)
{
    SpinWinDoublePrizeTransitionResult result;
    long double progress;
    long double scale;
    int32_t width_difference;
    int32_t height_difference;
    int32_t scaled_half_width;
    int32_t scaled_half_height;
    size_t i;

    memset(&result, 0, sizeof(result));
    result.status = SPINWIN_DOUBLE_PRIZE_TRANSITION_INVALID;

    if (input == NULL ||
        input->object_pointer_nonnull == 0U ||
        input->progress_pointer_nonnull == 0U) {
        return result;
    }

    if (input->progress >= 1.0F) {
        result.status = SPINWIN_DOUBLE_PRIZE_TRANSITION_NO_DRAW;
        return result;
    }

    progress = (long double)input->progress;

    /* Match the original x87 unordered/negative comparison branches. */
    if (!(progress >= 0.0L)) {
        progress += 1.0L;
    }
    if (!(progress >= 0.0L)) {
        progress = 0.0L;
    } else if (progress > 1.0L) {
        progress = 1.0L;
    }

    /* The PE constants are stored as binary32 values and promoted by x87. */
    scale = 0.5L *
        (sinl(progress * (long double)3.1415927F +
              (long double)1.5707964F) + 1.0L);

    result.normalized_progress = (float)progress;
    result.scale = (float)scale;
    result.scaled_width = truncate_to_int32(
        (long double)input->object_width * scale);
    result.scaled_height = truncate_to_int32(
        (long double)input->object_height * scale);

    scaled_half_width = result.scaled_width / 2;
    scaled_half_height = result.scaled_height / 2;

    if (!add_checked(input->object_x, scaled_half_width,
                     &result.center_x) ||
        !add_checked(input->object_y, scaled_half_height,
                     &result.center_y)) {
        result.status = SPINWIN_DOUBLE_PRIZE_TRANSITION_INVALID;
        return result;
    }

    width_difference = input->object_width - result.scaled_width;
    height_difference = input->object_height - result.scaled_height;

    for (i = 0U; i < SPINWIN_DOUBLE_PRIZE_TRANSITION_BORDER_COUNT; ++i) {
        static const uint8_t colors[SPINWIN_DOUBLE_PRIZE_TRANSITION_BORDER_COUNT][3] = {
            {160U, 100U, 16U},
            {216U, 152U, 72U},
            {216U, 152U, 72U},
            {216U, 152U, 72U},
            {160U, 100U, 16U},
            {0U, 0U, 0U}
        };
        const int32_t inset = (int32_t)i;
        const int32_t dimension_adjustment =
            i == 0U ? -1 : (int32_t)(2U * i - 1U);
        int32_t border_x;
        int32_t border_y;
        int32_t border_width;
        int32_t border_height;

        if (!add_checked(result.center_x, inset, &border_x) ||
            !add_checked(result.center_y, inset, &border_y)) {
            result.status = SPINWIN_DOUBLE_PRIZE_TRANSITION_INVALID;
            return result;
        }

        border_width = width_difference - dimension_adjustment;
        border_height = height_difference - dimension_adjustment;

        result.borders[i] = make_border(
            border_x,
            border_y,
            border_width,
            border_height,
            colors[i][0],
            colors[i][1],
            colors[i][2],
            input->bits_per_pixel_8eccb0);
    }

    result.outline_count = SPINWIN_DOUBLE_PRIZE_TRANSITION_BORDER_COUNT;
    result.status = SPINWIN_DOUBLE_PRIZE_TRANSITION_DRAW;
    return result;
}
