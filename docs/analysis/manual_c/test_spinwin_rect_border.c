#include "spinwin_rect_border.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct FillTrace {
    SpinWinRectBorderFill fills[4];
    uint32_t calls;
} FillTrace;

static void trace_fill(void *context, const SpinWinRectBorderFill *fill)
{
    FillTrace *trace = (FillTrace *)context;
    assert(trace->calls < 4U);
    trace->fills[trace->calls++] = *fill;
}

static void assert_fill(const SpinWinRectBorderFill *actual,
                        const SpinWinRectBorderFill *wanted)
{
    assert(memcmp(actual, wanted, sizeof(*actual)) == 0);
}

static uint32_t run(const SpinWinRectBorderInput *input, FillTrace *trace)
{
    SpinWinRectBorderBackend backend = {trace_fill, trace};
    return spinwin_rect_border_draw(input, &backend);
}

static void test_four_edges_and_order(void)
{
    SpinWinRectBorderInput input = {10U, 20U, 30U, 40U, 0x12345678U};
    FillTrace trace = {0};
    const SpinWinRectBorderFill wanted[4] = {
        {10U, 20U, 30U, 1U, 0x12345678U},
        {10U, 20U, 1U, 40U, 0x12345678U},
        {10U, 59U, 30U, 1U, 0x12345678U},
        {39U, 20U, 1U, 40U, 0x12345678U}
    };

    assert(run(&input, &trace) == UINT32_MAX);
    assert(trace.calls == 4U);
    for (uint32_t i = 0; i < 4U; ++i) {
        assert_fill(&trace.fills[i], &wanted[i]);
    }
}

static void test_one_pixel_rectangle_keeps_all_four_calls(void)
{
    SpinWinRectBorderInput input = {7U, 9U, 1U, 1U, 0xAABBCCDDU};
    FillTrace trace = {0};
    const SpinWinRectBorderFill wanted =
        {7U, 9U, 1U, 1U, 0xAABBCCDDU};

    assert(run(&input, &trace) == UINT32_MAX);
    assert(trace.calls == 4U);
    for (uint32_t i = 0; i < 4U; ++i) {
        assert_fill(&trace.fills[i], &wanted);
    }
}

static void test_zero_dimensions_are_not_prevalidated(void)
{
    SpinWinRectBorderInput input = {4U, 5U, 0U, 0U, 0x55U};
    FillTrace trace = {0};
    const SpinWinRectBorderFill wanted[4] = {
        {4U, 5U, 0U, 1U, 0x55U},
        {4U, 5U, 1U, 0U, 0x55U},
        {4U, 4U, 0U, 1U, 0x55U},
        {3U, 5U, 1U, 0U, 0x55U}
    };

    assert(run(&input, &trace) == UINT32_MAX);
    assert(trace.calls == 4U);
    for (uint32_t i = 0; i < 4U; ++i) {
        assert_fill(&trace.fills[i], &wanted[i]);
    }
}

static void test_coordinates_wrap_like_32_bit_x86(void)
{
    SpinWinRectBorderInput input = {
        UINT32_MAX - 2U, UINT32_MAX - 3U, 6U, 8U, 0x99U
    };
    FillTrace trace = {0};
    const SpinWinRectBorderFill wanted[4] = {
        {UINT32_MAX - 2U, UINT32_MAX - 3U, 6U, 1U, 0x99U},
        {UINT32_MAX - 2U, UINT32_MAX - 3U, 1U, 8U, 0x99U},
        {UINT32_MAX - 2U, 3U, 6U, 1U, 0x99U},
        {2U, UINT32_MAX - 3U, 1U, 8U, 0x99U}
    };

    assert(run(&input, &trace) == UINT32_MAX);
    assert(trace.calls == 4U);
    for (uint32_t i = 0; i < 4U; ++i) {
        assert_fill(&trace.fills[i], &wanted[i]);
    }
}

static void test_invalid_backend_is_rejected(void)
{
    SpinWinRectBorderInput input = {0U, 0U, 1U, 1U, 0U};
    SpinWinRectBorderBackend backend = {NULL, NULL};

    assert(spinwin_rect_border_draw(&input, &backend) == 0U);
    assert(spinwin_rect_border_draw(NULL, &backend) == 0U);
    assert(spinwin_rect_border_draw(&input, NULL) == 0U);
}

int main(void)
{
    test_four_edges_and_order();
    test_one_pixel_rectangle_keeps_all_four_calls();
    test_zero_dimensions_are_not_prevalidated();
    test_coordinates_wrap_like_32_bit_x86();
    test_invalid_backend_is_rejected();
    puts("SpinWin rectangle-border tests: 5 passed");
    return 0;
}
