#include "spinwin_bltfast.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct FakeBlt {
    uint32_t results[4];
    uint32_t result_count;
    uint32_t next_result;
    uint32_t calls;
    uint32_t restore_requests;
    uint32_t flags[4];
    uint32_t destination_x[4];
    uint32_t destination_y[4];
    uint32_t source_surface[4];
    SpinWinDirectDrawRect source_rect[4];
} FakeBlt;

static uint32_t fake_blt_fast(
    void *context, uint32_t destination_surface,
    uint32_t destination_x, uint32_t destination_y,
    uint32_t source_surface, const SpinWinDirectDrawRect *source_rect,
    uint32_t flags)
{
    FakeBlt *fake = context;
    uint32_t i = fake->calls++;
    (void)destination_surface;
    assert(i < 4U);
    fake->flags[i] = flags;
    fake->destination_x[i] = destination_x;
    fake->destination_y[i] = destination_y;
    fake->source_surface[i] = source_surface;
    fake->source_rect[i] = *source_rect;
    assert(fake->next_result < fake->result_count);
    return fake->results[fake->next_result++];
}

static void fake_restore(void *context)
{
    ++((FakeBlt *)context)->restore_requests;
}

static SpinWinBltFastBackend make_backend(FakeBlt *fake)
{
    SpinWinBltFastBackend backend = {
        UINT32_C(0x3000), fake_blt_fast, fake_restore, fake
    };
    return backend;
}

static SpinWinSurfaceRecord make_source(void)
{
    SpinWinSurfaceRecord source = {1U, {0U, 0U, 0U}, UINT32_C(0x2000)};
    return source;
}

static void test_flag_zero_copy_and_left_clip(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect request = {-1, 2, 10, 20, 4, 3};
    SpinWinSurfaceRecord source = make_source();
    FakeBlt fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = SPINWIN_DD_OK;
    assert(spinwin_direct_blit_with_flags(
        &bounds, &request, &source, &backend, 0U, &outcome) == -1);
    assert(outcome.clip_result == 1);
    assert(outcome.clipped_rect.destination_x == 0);
    assert(outcome.clipped_rect.source_x == 11);
    assert(outcome.clipped_rect.width == 3);
    assert(fake.calls == 1U);
    assert(fake.destination_x[0] == 0U && fake.destination_y[0] == 2U);
    assert(fake.source_surface[0] == UINT32_C(0x2000));
    assert(fake.source_rect[0].left == 11);
    assert(fake.source_rect[0].top == 20);
    assert(fake.source_rect[0].right == 14);
    assert(fake.source_rect[0].bottom == 23);
    assert(fake.flags[0] == 0U);
}

static void test_zero_sized_rectangle_reaches_bltfast(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect request = {2, 3, 4, 5, 0, 0};
    SpinWinSurfaceRecord source = make_source();
    FakeBlt fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = SPINWIN_DD_OK;
    assert(spinwin_direct_blit_with_flags(
        &bounds, &request, &source, &backend, 0U, &outcome) == -1);
    assert(fake.calls == 1U);
    assert(fake.source_rect[0].left == 4 && fake.source_rect[0].right == 4);
    assert(fake.source_rect[0].top == 5 && fake.source_rect[0].bottom == 5);
}

static void test_busy_retry_and_surface_lost_restore(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect request = {1, 1, 2, 3, 4, 2};
    SpinWinSurfaceRecord source = make_source();
    FakeBlt fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinDirectBlitOutcome outcome;

    fake.result_count = 3U;
    fake.results[0] = SPINWIN_DDERR_WASSTILLDRAWING;
    fake.results[1] = SPINWIN_DDERR_WASSTILLDRAWING;
    fake.results[2] = SPINWIN_DD_OK;
    assert(spinwin_direct_blit_with_flags(
        &bounds, &request, &source, &backend, 0U, &outcome) == -1);
    assert(fake.calls == 3U && outcome.bltfast.attempts == 3U);
    assert(fake.flags[0] == 0U && fake.flags[1] == 0U && fake.flags[2] == 0U);

    memset(&fake, 0, sizeof(fake));
    backend = make_backend(&fake);
    fake.result_count = 1U;
    fake.results[0] = SPINWIN_DDERR_SURFACELOST;
    assert(spinwin_direct_blit_with_flags(
        &bounds, &request, &source, &backend, 0U, &outcome) == 0);
    assert(fake.calls == 1U && fake.restore_requests == 1U);
    assert(outcome.bltfast.restore_requested == 1);
}

static void test_fully_clipped_rectangle_skips_bltfast(void)
{
    const SpinWinClipBounds bounds = {0, 9, 0, 7};
    const SpinWinBlitRect request = {20, 1, 2, 3, 4, 2};
    SpinWinSurfaceRecord source = make_source();
    FakeBlt fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);

    assert(spinwin_direct_blit_with_flags(
        &bounds, &request, &source, &backend, 0U, NULL) == 0);
    assert(fake.calls == 0U);
}

int main(void)
{
    test_flag_zero_copy_and_left_clip();
    test_zero_sized_rectangle_reaches_bltfast();
    test_busy_retry_and_surface_lost_restore();
    test_fully_clipped_rectangle_skips_bltfast();
    puts("SpinWin opaque clipped BltFast tests: 4 passed");
    return 0;
}
