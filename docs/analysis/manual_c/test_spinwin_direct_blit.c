#include "spinwin_bltfast.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define LOG_CAPACITY 8U

typedef struct FakeBltCall {
    uint32_t destination_surface;
    uint32_t destination_x;
    uint32_t destination_y;
    uint32_t source_surface;
    SpinWinDirectDrawRect source_rect;
    uint32_t flags;
} FakeBltCall;

typedef struct FakeBackend {
    uint32_t results[LOG_CAPACITY];
    size_t result_count;
    size_t result_index;
    FakeBltCall calls[LOG_CAPACITY];
    size_t call_count;
    size_t restore_count;
} FakeBackend;

static uint32_t fake_blt_fast(void *context,
                              uint32_t destination_surface,
                              uint32_t destination_x,
                              uint32_t destination_y,
                              uint32_t source_surface,
                              const SpinWinDirectDrawRect *source_rect,
                              uint32_t flags)
{
    FakeBackend *fake = context;
    FakeBltCall *call;
    uint32_t result;

    assert(fake != NULL && source_rect != NULL);
    assert(fake->call_count < LOG_CAPACITY);
    call = &fake->calls[fake->call_count++];
    call->destination_surface = destination_surface;
    call->destination_x = destination_x;
    call->destination_y = destination_y;
    call->source_surface = source_surface;
    call->source_rect = *source_rect;
    call->flags = flags;

    assert(fake->result_index < fake->result_count);
    result = fake->results[fake->result_index++];
    return result;
}

static void fake_request_restore(void *context)
{
    FakeBackend *fake = context;
    assert(fake != NULL);
    ++fake->restore_count;
}

static SpinWinBltFastBackend make_backend(FakeBackend *fake)
{
    SpinWinBltFastBackend backend;
    backend.destination_surface = UINT32_C(0x3000);
    backend.blt_fast = fake_blt_fast;
    backend.request_surface_restore = fake_request_restore;
    backend.context = fake;
    return backend;
}

static SpinWinSurfaceRecord make_source(void)
{
    SpinWinSurfaceRecord source = {
        1U, {0U, 0U, 0U}, UINT32_C(0x2000)
    };
    return source;
}

static void test_unclipped_rect_reaches_bltfast_unchanged(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {2, 3, 10, 20, 4, 3};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.clip_result == 1);
    assert(outcome.clipped_rect.destination_x == 2);
    assert(outcome.clipped_rect.destination_y == 3);
    assert(outcome.clipped_rect.source_x == 10);
    assert(outcome.clipped_rect.source_y == 20);
    assert(outcome.clipped_rect.width == 4);
    assert(outcome.clipped_rect.height == 3);
    assert(outcome.bltfast.attempts == 1U);
    assert(fake.call_count == 1U);
    assert(fake.calls[0].destination_surface == UINT32_C(0x3000));
    assert(fake.calls[0].destination_x == 2U);
    assert(fake.calls[0].destination_y == 3U);
    assert(fake.calls[0].source_surface == UINT32_C(0x2000));
    assert(fake.calls[0].source_rect.left == 10);
    assert(fake.calls[0].source_rect.top == 20);
    assert(fake.calls[0].source_rect.right == 14);
    assert(fake.calls[0].source_rect.bottom == 23);
    assert(fake.calls[0].flags == SPINWIN_DDBLTFAST_SRCCOLORKEY);
}

static void test_left_clip_advances_source_x_before_call(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {-2, 2, 10, 20, 5, 3};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.clipped_rect.destination_x == 0);
    assert(outcome.clipped_rect.source_x == 12);
    assert(outcome.clipped_rect.width == 3);
    assert(fake.calls[0].source_rect.left == 12);
    assert(fake.calls[0].source_rect.right == 15);
}

static void test_right_clip_shortens_source_rectangle(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {8, 2, 30, 40, 5, 3};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.clipped_rect.width == 2);
    assert(outcome.clipped_rect.source_x == 30);
    assert(fake.calls[0].source_rect.left == 30);
    assert(fake.calls[0].source_rect.right == 32);
}

static void test_top_clip_advances_source_y_before_call(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {2, -1, 10, 20, 4, 4};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.clipped_rect.destination_y == 0);
    assert(outcome.clipped_rect.source_y == 21);
    assert(outcome.clipped_rect.height == 3);
    assert(fake.calls[0].source_rect.top == 21);
    assert(fake.calls[0].source_rect.bottom == 24);
}

static void test_bottom_clip_shortens_height(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {2, 6, 10, 20, 4, 4};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.clipped_rect.height == 2);
    assert(outcome.clipped_rect.source_y == 20);
    assert(fake.calls[0].source_rect.top == 20);
    assert(fake.calls[0].source_rect.bottom == 22);
}

static void test_corner_clip_adjusts_both_source_axes(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {-2, -1, 10, 20, 5, 4};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.clipped_rect.destination_x == 0);
    assert(outcome.clipped_rect.destination_y == 0);
    assert(outcome.clipped_rect.source_x == 12);
    assert(outcome.clipped_rect.source_y == 21);
    assert(outcome.clipped_rect.width == 3);
    assert(outcome.clipped_rect.height == 3);
    assert(fake.calls[0].source_rect.left == 12);
    assert(fake.calls[0].source_rect.top == 21);
    assert(fake.calls[0].source_rect.right == 15);
    assert(fake.calls[0].source_rect.bottom == 24);
}

static void test_exact_inclusive_edges_are_not_clipped(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {8, 6, 40, 50, 2, 2};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.clipped_rect.width == 2);
    assert(outcome.clipped_rect.height == 2);
    assert(fake.calls[0].source_rect.right == 42);
    assert(fake.calls[0].source_rect.bottom == 52);
}

static void test_fully_clipped_rect_does_not_call_bltfast(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {-10, 1, 3, 4, 3, 2};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == 0);
    assert(outcome.clip_result == 0);
    assert(outcome.bltfast.attempts == 0U);
    assert(fake.call_count == 0U);
}

static void test_invalid_bounds_do_not_call_bltfast(void)
{
    const SpinWinClipBounds bounds = {5, 4, 0, 7};
    const SpinWinBlitRect requested = {1, 1, 3, 4, 2, 2};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == 0);
    assert(outcome.clip_result == -1);
    assert(outcome.bltfast.attempts == 0U);
    assert(fake.call_count == 0U);
}

static void test_busy_retries_and_surface_loss_requests_deferred_restore(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect requested = {1, 1, 2, 3, 4, 2};
    SpinWinSurfaceRecord source = make_source();
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 2U;
    fake.results[0] = SPINWIN_DDERR_WASSTILLDRAWING;
    fake.results[1] = 0U;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == -1);
    assert(outcome.bltfast.attempts == 2U);
    assert(fake.call_count == 2U);
    assert(memcmp(&fake.calls[0], &fake.calls[1], sizeof(FakeBltCall)) == 0);
    assert(fake.restore_count == 0U);

    memset(&fake, 0, sizeof(fake));
    backend = make_backend(&fake);
    fake.result_count = 1U;
    fake.results[0] = SPINWIN_DDERR_SURFACELOST;
    assert(spinwin_direct_blit(&bounds, &requested, &source,
                               &backend, &outcome) == 0);
    assert(outcome.bltfast.restore_requested == 1);
    assert(fake.restore_count == 1U);
    assert(fake.call_count == 1U);
}

static void test_metadata_addresses_match_original_globals(void)
{
    assert(SPINWIN_CLIP_LEFT_GLOBAL == UINT32_C(0x008ECCC0));
    assert(SPINWIN_CLIP_RIGHT_GLOBAL == UINT32_C(0x008ECE78));
    assert(SPINWIN_CLIP_TOP_GLOBAL == UINT32_C(0x008ECF1C));
    assert(SPINWIN_CLIP_BOTTOM_GLOBAL == UINT32_C(0x008ECF40));
    assert(SPINWIN_DESTINATION_SURFACE_GLOBAL == UINT32_C(0x008ECE80));
}

int main(void)
{
    test_unclipped_rect_reaches_bltfast_unchanged();
    test_left_clip_advances_source_x_before_call();
    test_right_clip_shortens_source_rectangle();
    test_top_clip_advances_source_y_before_call();
    test_bottom_clip_shortens_height();
    test_corner_clip_adjusts_both_source_axes();
    test_exact_inclusive_edges_are_not_clipped();
    test_fully_clipped_rect_does_not_call_bltfast();
    test_invalid_bounds_do_not_call_bltfast();
    test_busy_retries_and_surface_loss_requests_deferred_restore();
    test_metadata_addresses_match_original_globals();
    puts("SpinWin complete sub_0040E0E0 tests: 11 passed");
    return 0;
}
