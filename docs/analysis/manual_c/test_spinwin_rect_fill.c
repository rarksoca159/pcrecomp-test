#include "spinwin_rect_fill.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct FillTrace {
    SpinWinRectFillRect rects[8];
    uint32_t results[8];
    uint32_t result_count;
    uint32_t result_index;
    uint32_t calls;
    uint32_t restore_marks;
} FillTrace;

static uint32_t trace_fill(void *context, const SpinWinRectFillRect *rect)
{
    FillTrace *trace = (FillTrace *)context;
    uint32_t index = trace->calls++;
    if (index < 8U) trace->rects[index] = *rect;
    if (trace->result_index < trace->result_count) {
        return trace->results[trace->result_index++];
    }
    return SPINWIN_DD_OK;
}

static void mark_restore_pending(void *context)
{
    ++((FillTrace *)context)->restore_marks;
}

static SpinWinRectFillInput input_rect(int32_t x, int32_t y,
                                       int32_t width, int32_t height)
{
    SpinWinRectFillInput input;
    input.x = x;
    input.y = y;
    input.width = width;
    input.height = height;
    input.clip_left = 0;
    input.clip_top = 0;
    input.clip_right = 9;
    input.clip_bottom = 7;
    input.color = UINT32_C(0x12345678);
    return input;
}

static SpinWinRectFillResult run_fill(
    const SpinWinRectFillInput *input, FillTrace *trace,
    SpinWinRectFillOutcome *outcome)
{
    SpinWinRectFillBackend backend = {trace_fill, mark_restore_pending, trace};
    return spinwin_rect_fill(input, &backend, outcome);
}

static void test_left_and_top_clipping(void)
{
    SpinWinRectFillInput input = input_rect(-2, -1, 5, 4);
    FillTrace trace = {0};
    SpinWinRectFillOutcome outcome;

    assert(run_fill(&input, &trace, &outcome) == SPINWIN_RECT_FILL_DRAWN);
    assert(trace.calls == 1U);
    assert(outcome.rect.left == 0 && outcome.rect.top == 0);
    assert(outcome.rect.right == 3 && outcome.rect.bottom == 3);
    assert(outcome.rect.color == UINT32_C(0x12345678));
}

static void test_right_and_bottom_clipping(void)
{
    SpinWinRectFillInput input = input_rect(8, 6, 5, 4);
    FillTrace trace = {0};
    SpinWinRectFillOutcome outcome;

    assert(run_fill(&input, &trace, &outcome) == SPINWIN_RECT_FILL_DRAWN);
    assert(outcome.rect.left == 8 && outcome.rect.top == 6);
    assert(outcome.rect.right == 10 && outcome.rect.bottom == 8);
}

static void test_all_four_edges_and_nonzero_clip_origin(void)
{
    SpinWinRectFillInput input = input_rect(0, 1, 12, 12);
    FillTrace trace = {0};
    SpinWinRectFillOutcome outcome;

    input.clip_left = 2;
    input.clip_top = 3;
    input.clip_right = 8;
    input.clip_bottom = 9;
    assert(run_fill(&input, &trace, &outcome) == SPINWIN_RECT_FILL_DRAWN);
    assert(outcome.rect.left == 2 && outcome.rect.top == 3);
    assert(outcome.rect.right == 9 && outcome.rect.bottom == 10);
}

static void test_fully_clipped_rectangles_do_not_call_blt(void)
{
    SpinWinRectFillInput input = input_rect(-6, 1, 4, 2);
    FillTrace trace = {0};

    assert(run_fill(&input, &trace, NULL) == SPINWIN_RECT_FILL_EMPTY);
    input = input_rect(10, 1, 2, 2);
    assert(run_fill(&input, &trace, NULL) == SPINWIN_RECT_FILL_EMPTY);
    input = input_rect(1, -5, 2, 3);
    assert(run_fill(&input, &trace, NULL) == SPINWIN_RECT_FILL_EMPTY);
    input = input_rect(1, 8, 2, 3);
    assert(run_fill(&input, &trace, NULL) == SPINWIN_RECT_FILL_EMPTY);
    assert(trace.calls == 0U);
}

static void test_legacy_nonpositive_size_is_not_prevalidated(void)
{
    SpinWinRectFillInput input = input_rect(3, 3, 0, -2);
    FillTrace trace = {0};
    SpinWinRectFillOutcome outcome;

    assert(run_fill(&input, &trace, &outcome) == SPINWIN_RECT_FILL_DRAWN);
    assert(trace.calls == 1U);
    assert(outcome.rect.left == 3 && outcome.rect.right == 3);
    assert(outcome.rect.top == 3 && outcome.rect.bottom == 1);
}

static void test_still_drawing_retries_until_result_changes(void)
{
    SpinWinRectFillInput input = input_rect(1, 2, 3, 2);
    FillTrace trace = {0};
    SpinWinRectFillOutcome outcome;

    trace.results[0] = SPINWIN_DDERR_WASSTILLDRAWING;
    trace.results[1] = SPINWIN_DDERR_WASSTILLDRAWING;
    trace.results[2] = SPINWIN_DD_OK;
    trace.result_count = 3U;

    assert(run_fill(&input, &trace, &outcome) == SPINWIN_RECT_FILL_DRAWN);
    assert(trace.calls == 3U && outcome.attempts == 3U);
    assert(outcome.last_hresult == SPINWIN_DD_OK);
    assert(memcmp(&trace.rects[0], &trace.rects[1],
                  sizeof(trace.rects[0])) == 0);
    assert(memcmp(&trace.rects[1], &trace.rects[2],
                  sizeof(trace.rects[0])) == 0);
}

static void test_surface_lost_marks_pending_and_returns_false(void)
{
    SpinWinRectFillInput input = input_rect(1, 2, 3, 2);
    FillTrace trace = {0};
    SpinWinRectFillOutcome outcome;

    trace.results[0] = SPINWIN_DDERR_SURFACELOST;
    trace.result_count = 1U;
    assert(run_fill(&input, &trace, &outcome) ==
           SPINWIN_RECT_FILL_SURFACE_LOST);
    assert(trace.calls == 1U && trace.restore_marks == 1U);
    assert(outcome.last_hresult == SPINWIN_DDERR_SURFACELOST);
}

static void test_other_directdraw_errors_return_false(void)
{
    SpinWinRectFillInput input = input_rect(1, 2, 3, 2);
    FillTrace trace = {0};

    trace.results[0] = UINT32_C(0x88760005);
    trace.result_count = 1U;
    assert(run_fill(&input, &trace, NULL) == SPINWIN_RECT_FILL_FAILED);
    assert(trace.calls == 1U && trace.restore_marks == 0U);
}

static void test_invalid_backend_is_rejected(void)
{
    SpinWinRectFillInput input = input_rect(0, 0, 1, 1);
    SpinWinRectFillBackend backend = {NULL, NULL, NULL};

    assert(spinwin_rect_fill(&input, &backend, NULL) ==
           SPINWIN_RECT_FILL_INVALID_ARGUMENT);
    assert(spinwin_rect_fill(NULL, &backend, NULL) ==
           SPINWIN_RECT_FILL_INVALID_ARGUMENT);
}

int main(void)
{
    test_left_and_top_clipping();
    test_right_and_bottom_clipping();
    test_all_four_edges_and_nonzero_clip_origin();
    test_fully_clipped_rectangles_do_not_call_blt();
    test_legacy_nonpositive_size_is_not_prevalidated();
    test_still_drawing_retries_until_result_changes();
    test_surface_lost_marks_pending_and_returns_false();
    test_other_directdraw_errors_return_false();
    test_invalid_backend_is_rejected();
    puts("SpinWin rectangle-fill tests: 9 passed");
    return 0;
}
