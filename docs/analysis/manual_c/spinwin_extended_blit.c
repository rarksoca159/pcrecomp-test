#include "spinwin_extended_blit.h"

#include <string.h>

static int32_t wrap_add_i32(int32_t a, int32_t b)
{
    const uint32_t bits = (uint32_t)a + (uint32_t)b;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

static int32_t wrap_subtract_i32(int32_t a, int32_t b)
{
    const uint32_t bits = (uint32_t)a - (uint32_t)b;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

static void append_piece(SpinWinExtendedBlitPlan *plan,
                         const SpinWinExtendedBlitRequest *request,
                         int32_t destination_x,
                         int32_t destination_y,
                         int32_t source_x,
                         int32_t source_y,
                         int32_t width,
                         int32_t height)
{
    SpinWinBlitPiece *piece;

    if (plan->piece_count >= SPINWIN_EXTENDED_BLIT_MAX_PIECES)
        return;

    piece = &plan->pieces[plan->piece_count++];
    piece->destination_x = destination_x;
    piece->destination_y = destination_y;
    piece->surface_record = request->surface_record;
    piece->source_x = source_x;
    piece->source_y = source_y;
    piece->width = width;
    piece->height = height;
}

SpinWinExtendedBlitPlan spinwin_extended_blit_plan(
    const SpinWinExtendedBlitRequest *request,
    int32_t wrap_width,
    int32_t wrap_height)
{
    SpinWinExtendedBlitPlan plan = {0};
    int32_t x;
    int32_t y;
    int32_t first_width;
    int32_t second_width = 0;
    int32_t first_height;
    int32_t second_height = 0;

    if (request == NULL)
        return plan;

    plan.request_valid = true;
    x = request->destination_x;
    y = request->destination_y;
    first_width = request->width;
    first_height = request->height;

    /* The original code performs at most one adjustment in each direction. */
    if ((request->flags & SPINWIN_EXTENDED_BLIT_WRAP_X) != 0u) {
        int32_t right;

        if (x < 0)
            x = wrap_add_i32(x, wrap_width);
        if (x >= wrap_width)
            x = wrap_subtract_i32(x, wrap_width);

        right = wrap_add_i32(x, request->width);
        if (right > wrap_width) {
            second_width = wrap_subtract_i32(
                wrap_add_i32(x, request->width), wrap_width);
            first_width = wrap_subtract_i32(request->width, second_width);
            plan.horizontal_split = second_width != 0;
        }
    }

    if ((request->flags & (SPINWIN_EXTENDED_BLIT_WRAP_NEGATIVE_Y |
                           SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y)) != 0u) {
        int32_t bottom;

        if ((request->flags & SPINWIN_EXTENDED_BLIT_WRAP_NEGATIVE_Y) != 0u &&
            y < 0)
            y = wrap_add_i32(y, wrap_height);
        if ((request->flags & SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y) != 0u &&
            y >= wrap_height)
            y = wrap_subtract_i32(y, wrap_height);

        bottom = wrap_add_i32(y, request->height);
        if (bottom > wrap_height) {
            second_height = wrap_subtract_i32(
                wrap_add_i32(y, request->height), wrap_height);
            first_height = wrap_subtract_i32(request->height, second_height);
            plan.vertical_split = second_height != 0;
        }
    }

    plan.adjusted_destination_x = x;
    plan.adjusted_destination_y = y;
    plan.first_width = first_width;
    plan.second_width = second_width;
    plan.first_height = first_height;
    plan.second_height = second_height;

    if (plan.horizontal_split) {
        /* Horizontal split path: upper-left, upper-right, then lower row. */
        append_piece(&plan, request, x, y,
                     request->source_x, request->source_y,
                     first_width, first_height);
        append_piece(&plan, request, 0, y,
                     wrap_add_i32(request->source_x, first_width),
                     request->source_y,
                     second_width, first_height);

        if (plan.vertical_split) {
            append_piece(&plan, request, x, 0,
                         request->source_x,
                         wrap_add_i32(request->source_y, first_height),
                         first_width, second_height);
            append_piece(&plan, request, 0, 0,
                         wrap_add_i32(request->source_x, first_width),
                         wrap_add_i32(request->source_y, first_height),
                         second_width, second_height);
        }
    } else if (plan.vertical_split) {
        /* The PE issues the lower piece first when only Y is split. */
        append_piece(&plan, request, x, 0,
                     request->source_x,
                     wrap_add_i32(request->source_y, first_height),
                     request->width, second_height);
        append_piece(&plan, request, x, y,
                     request->source_x, request->source_y,
                     request->width, first_height);
    } else {
        append_piece(&plan, request, x, y,
                     request->source_x, request->source_y,
                     request->width, request->height);
    }

    return plan;
}
