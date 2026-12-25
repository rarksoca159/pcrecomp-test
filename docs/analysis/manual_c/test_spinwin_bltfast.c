#include "spinwin_bltfast.h"

#include <assert.h>
#include <stdint.h>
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

static void test_success_uses_original_bltfast_arguments_and_source_key_flag(void)
{
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord source = {1U, {0U, 0U, 0U}, UINT32_C(0x2000)};
    SpinWinBlitRect rect = {5, 6, 10, 11, 3, 4};
    SpinWinBltFastOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    assert(spinwin_execute_bltfast(&rect, &source, &backend, &outcome) == -1);
    assert(outcome.hresult == 0U);
    assert(outcome.attempts == 1U);
    assert(outcome.restore_requested == 0);
    assert(fake.call_count == 1U);
    assert(fake.calls[0].destination_surface == UINT32_C(0x3000));
    assert(fake.calls[0].destination_x == 5U);
    assert(fake.calls[0].destination_y == 6U);
    assert(fake.calls[0].source_surface == UINT32_C(0x2000));
    assert(fake.calls[0].source_rect.left == 10);
    assert(fake.calls[0].source_rect.top == 11);
    assert(fake.calls[0].source_rect.right == 13);
    assert(fake.calls[0].source_rect.bottom == 15);
    assert(fake.calls[0].flags == SPINWIN_DDBLTFAST_SRCCOLORKEY);
}

static void test_busy_result_retries_same_blt(void)
{
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord source = {1U, {0U, 0U, 0U}, UINT32_C(0x2000)};
    SpinWinBlitRect rect = {5, 6, 10, 11, 3, 4};
    SpinWinBltFastOutcome outcome;

    fake.result_count = 2U;
    fake.results[0] = SPINWIN_DDERR_WASSTILLDRAWING;
    fake.results[1] = 0U;
    assert(spinwin_execute_bltfast(&rect, &source, &backend, &outcome) == -1);
    assert(outcome.attempts == 2U);
    assert(fake.call_count == 2U);
    assert(memcmp(&fake.calls[0], &fake.calls[1], sizeof(FakeBltCall)) == 0);
    assert(fake.restore_count == 0U);
}

static void test_surface_lost_requests_deferred_restore(void)
{
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord source = {1U, {0U, 0U, 0U}, UINT32_C(0x2000)};
    SpinWinBlitRect rect = {1, 2, 3, 4, 5, 6};
    SpinWinBltFastOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = SPINWIN_DDERR_SURFACELOST;
    assert(spinwin_execute_bltfast(&rect, &source, &backend, &outcome) == 0);
    assert(outcome.hresult == SPINWIN_DDERR_SURFACELOST);
    assert(outcome.attempts == 1U);
    assert(outcome.restore_requested == 1);
    assert(fake.restore_count == 1U);
    assert(fake.call_count == 1U);
}

static void test_other_error_does_not_retry_or_restore(void)
{
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord source = {1U, {0U, 0U, 0U}, UINT32_C(0x2000)};
    SpinWinBlitRect rect = {1, 2, 3, 4, 5, 6};
    SpinWinBltFastOutcome outcome;

    fake.result_count = 1U;
    fake.results[0] = UINT32_C(0x80004005);
    assert(spinwin_execute_bltfast(&rect, &source, &backend, &outcome) == 0);
    assert(outcome.attempts == 1U);
    assert(outcome.restore_requested == 0);
    assert(fake.call_count == 1U);
    assert(fake.restore_count == 0U);
}

static void test_glyph_callback_uses_clipped_request_and_surface_record(void)
{
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinBltFastGlyphRenderer renderer;
    SpinWinSurfaceRecord source = {1U, {0U, 0U, 0U}, UINT32_C(0x2000)};
    SpinWinGlyphDrawRequest request;

    memset(&request, 0, sizeof(request));
    request.surface_record = &source;
    request.destination_x = 0U;
    request.destination_y = 1U;
    request.source_x = 102U;
    request.source_y = 40U;
    request.source_width = 6U;
    request.source_height = 6U;

    fake.result_count = 1U;
    fake.results[0] = 0U;
    spinwin_bltfast_glyph_renderer_init(&renderer, &backend);
    spinwin_bltfast_glyph_draw_callback(&renderer, &request);

    assert(renderer.draw_requests == 1U);
    assert(renderer.blit_attempts == 1U);
    assert(renderer.successful_blits == 1U);
    assert(renderer.failed_blits == 0U);
    assert(renderer.last_result == -1);
    assert(renderer.last_hresult == 0U);
    assert(fake.call_count == 1U);
    assert(fake.calls[0].destination_x == 0U);
    assert(fake.calls[0].destination_y == 1U);
    assert(fake.calls[0].source_rect.left == 102);
    assert(fake.calls[0].source_rect.top == 40);
    assert(fake.calls[0].source_rect.right == 108);
    assert(fake.calls[0].source_rect.bottom == 46);
}

static void test_bad_rect_and_null_backend_do_not_call(void)
{
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord source = {1U, {0U, 0U, 0U}, UINT32_C(0x2000)};
    SpinWinBlitRect bad = {0, 0, INT32_MAX, 0, 1, 1};
    SpinWinBltFastOutcome outcome;

    assert(spinwin_execute_bltfast(&bad, &source, &backend, &outcome) == 0);
    assert(outcome.attempts == 0U);
    assert(fake.call_count == 0U);
    assert(spinwin_execute_bltfast(&bad, &source, NULL, &outcome) == 0);
    assert(fake.call_count == 0U);
}

int main(void)
{
    test_success_uses_original_bltfast_arguments_and_source_key_flag();
    test_busy_result_retries_same_blt();
    test_surface_lost_requests_deferred_restore();
    test_other_error_does_not_retry_or_restore();
    test_glyph_callback_uses_clipped_request_and_surface_record();
    test_bad_rect_and_null_backend_do_not_call();

    puts("SpinWin BltFast execution tests: PASS");
    return 0;
}
