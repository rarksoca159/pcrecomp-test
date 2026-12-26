#include "spinwin_mask_extended_blit.h"
#include <string.h>

static int32_t wrap_add_i32(int32_t left, int32_t right)
{
    const uint32_t bits = (uint32_t)left + (uint32_t)right;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

SpinWinExtendedBlitPlan spinwin_mask_extended_blit_plan(
    const SpinWinExtendedBlitRequest *request,
    int32_t wrap_width,
    int32_t wrap_height,
    bool reverse_horizontal_source)
{
    SpinWinExtendedBlitPlan plan = spinwin_extended_blit_plan(
        request, wrap_width, wrap_height);

    if (request == NULL || !plan.request_valid ||
        !reverse_horizontal_source || !plan.horizontal_split) {
        return plan;
    }

    /*
     * The mirrored resource is traversed right-to-left across the seam.
     * E210 reverses columns inside each selected segment, so only segment
     * bases change here. Pieces 0/2 are the left column, 1/3 the right.
     */
    for (size_t i = 0U; i < plan.piece_count; i += 2U) {
        plan.pieces[i].source_x = wrap_add_i32(
            request->source_x, plan.second_width);
        if (i + 1U < plan.piece_count) {
            plan.pieces[i + 1U].source_x = request->source_x;
        }
    }
    return plan;
}
