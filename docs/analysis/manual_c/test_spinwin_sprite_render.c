#include "spinwin_sprite_render.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define CALL_CAPACITY 8U

typedef struct FakeCall {
    uint32_t destination_surface;
    uint32_t destination_x;
    uint32_t destination_y;
    uint32_t source_surface;
    SpinWinDirectDrawRect source_rect;
    uint32_t flags;
} FakeCall;

typedef struct FakeBackend {
    uint32_t results[CALL_CAPACITY];
    size_t result_count;
    size_t result_index;
    FakeCall calls[CALL_CAPACITY];
    size_t call_count;
    size_t restore_count;
} FakeBackend;

static uint32_t fake_blt(void *context, uint32_t destination_surface,
                         uint32_t destination_x, uint32_t destination_y,
                         uint32_t source_surface,
                         const SpinWinDirectDrawRect *source_rect,
                         uint32_t flags)
{
    FakeBackend *fake = context;
    FakeCall *call;

    assert(fake != NULL && source_rect != NULL);
    assert(fake->call_count < CALL_CAPACITY);
    assert(fake->result_index < fake->result_count);

    call = &fake->calls[fake->call_count++];
    call->destination_surface = destination_surface;
    call->destination_x = destination_x;
    call->destination_y = destination_y;
    call->source_surface = source_surface;
    call->source_rect = *source_rect;
    call->flags = flags;
    return fake->results[fake->result_index++];
}

static void fake_restore_request(void *context)
{
    FakeBackend *fake = context;
    assert(fake != NULL);
    ++fake->restore_count;
}

static SpinWinBltFastBackend make_backend(FakeBackend *fake)
{
    SpinWinBltFastBackend backend = {
        UINT32_C(0x3000), fake_blt, fake_restore_request, fake
    };
    return backend;
}

static SpinWinSpriteFrameRecord make_frame(void)
{
    SpinWinSpriteFrameRecord frame = {
        20, 30, 9, 8, 0, 0, 9, 8, 0, 0
    };
    return frame;
}

static SpinWinSpriteRenderRequest make_request(
    const SpinWinSpriteResourceView *resource,
    const SpinWinSurfaceRecord *primary,
    const SpinWinSurfaceRecord *secondary,
    const SpinWinBltFastBackend *backend)
{
    SpinWinSpriteRenderRequest request = {0};
    request.resource = resource;
    request.frame_index = 0;
    request.x = 95.0f;
    request.y = 56.0f;
    request.scale_x = 0.0f;
    request.scale_y = 0.0f;
    request.global_origin_x = 0;
    request.global_origin_y = 0;
    request.wrap_width = 100;
    request.wrap_height = 60;
    request.clip_bounds = (SpinWinClipBounds){0, 99, 0, 59};
    request.primary_surface_record = primary;
    request.secondary_surface_record = secondary;
    request.backend = backend;
    return request;
}

static void test_primary_direct_path_clips_then_blits_once(void)
{
    SpinWinSpriteFrameRecord frame = make_frame();
    SpinWinSpriteResourceView resource = {1, &frame, true, false};
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, UINT32_C(0x1111)};
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSpriteRenderRequest request =
        make_request(&resource, &primary, NULL, &backend);
    SpinWinSpriteRenderResult result;

    request.x = 95.0f;
    request.y = 56.0f;
    request.blit_flags = 0;
    fake.result_count = 1;
    fake.results[0] = 0;

    result = spinwin_sprite_render(&request);
    assert(result.draw_plan.draw_requested);
    assert(result.draw_plan.selected_surface == SPINWIN_SPRITE_SURFACE_PRIMARY);
    assert(result.surface_record_available);
    assert(!result.draw_plan.uses_extended_blit_helper);
    assert(result.piece_count == 1);
    assert(result.visible_piece_count == 1);
    assert(result.successful_piece_count == 1);
    assert(result.pieces[0].direct_blit.clip_result == 1);
    assert(result.pieces[0].direct_blit.clipped_rect.destination_x == 95);
    assert(result.pieces[0].direct_blit.clipped_rect.destination_y == 56);
    assert(result.pieces[0].direct_blit.clipped_rect.width == 5);
    assert(result.pieces[0].direct_blit.clipped_rect.height == 4);
    assert(fake.call_count == 1);
    assert(fake.calls[0].source_surface == UINT32_C(0x1111));
    assert(fake.calls[0].destination_x == 95);
    assert(fake.calls[0].destination_y == 56);
    assert(fake.calls[0].source_rect.left == 20);
    assert(fake.calls[0].source_rect.top == 30);
    assert(fake.calls[0].source_rect.right == 25);
    assert(fake.calls[0].source_rect.bottom == 34);
    assert(fake.calls[0].flags == SPINWIN_DDBLTFAST_SRCCOLORKEY);
}

static void test_secondary_extended_path_splits_four_and_preserves_order(void)
{
    SpinWinSpriteFrameRecord frame = make_frame();
    SpinWinSpriteResourceView resource = {1, &frame, false, true};
    SpinWinSurfaceRecord secondary = {1U, {0U, 0U, 0U}, UINT32_C(0x2222)};
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSpriteRenderRequest request =
        make_request(&resource, NULL, &secondary, &backend);
    SpinWinSpriteRenderResult result;

    /* Secondary transform yields the requested (95,56) origin. */
    request.request_secondary_surface = true;
    request.scale_x = 1.0f;
    request.scale_y = 0.0f;
    request.blit_flags = SPINWIN_EXTENDED_BLIT_WRAP_X |
                         SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y;
    fake.result_count = 4;
    fake.results[0] = 0;
    fake.results[1] = 0;
    fake.results[2] = 0;
    fake.results[3] = 0;

    result = spinwin_sprite_render(&request);
    assert(result.draw_plan.draw_requested);
    assert(result.draw_plan.selected_surface == SPINWIN_SPRITE_SURFACE_SECONDARY);
    assert(result.draw_plan.uses_extended_blit_helper);
    assert(result.extended_plan_valid);
    assert(result.extended_plan.horizontal_split);
    assert(result.extended_plan.vertical_split);
    assert(result.piece_count == 4);
    assert(result.visible_piece_count == 4);
    assert(result.successful_piece_count == 4);
    assert(fake.call_count == 4);

    assert(fake.calls[0].destination_x == 95 && fake.calls[0].destination_y == 56);
    assert(fake.calls[0].source_rect.left == 20 && fake.calls[0].source_rect.top == 30);
    assert(fake.calls[0].source_rect.right == 25 && fake.calls[0].source_rect.bottom == 34);

    assert(fake.calls[1].destination_x == 0 && fake.calls[1].destination_y == 56);
    assert(fake.calls[1].source_rect.left == 25 && fake.calls[1].source_rect.top == 30);
    assert(fake.calls[1].source_rect.right == 29 && fake.calls[1].source_rect.bottom == 34);

    assert(fake.calls[2].destination_x == 95 && fake.calls[2].destination_y == 0);
    assert(fake.calls[2].source_rect.left == 20 && fake.calls[2].source_rect.top == 34);
    assert(fake.calls[2].source_rect.right == 25 && fake.calls[2].source_rect.bottom == 38);

    assert(fake.calls[3].destination_x == 0 && fake.calls[3].destination_y == 0);
    assert(fake.calls[3].source_rect.left == 25 && fake.calls[3].source_rect.top == 34);
    assert(fake.calls[3].source_rect.right == 29 && fake.calls[3].source_rect.bottom == 38);

    for (size_t i = 0; i < fake.call_count; ++i) {
        assert(fake.calls[i].source_surface == UINT32_C(0x2222));
        assert(fake.calls[i].flags == SPINWIN_DDBLTFAST_SRCCOLORKEY);
    }
}

static void test_vertical_only_split_calls_lower_piece_first(void)
{
    SpinWinSpriteFrameRecord frame = make_frame();
    SpinWinSpriteResourceView resource = {1, &frame, true, false};
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, UINT32_C(0x1111)};
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSpriteRenderRequest request =
        make_request(&resource, &primary, NULL, &backend);
    SpinWinSpriteRenderResult result;

    request.x = 15.0f;
    request.y = 56.0f;
    request.blit_flags = SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y;
    fake.result_count = 2;
    fake.results[0] = 0;
    fake.results[1] = 0;

    result = spinwin_sprite_render(&request);
    assert(result.piece_count == 2 && fake.call_count == 2);
    assert(fake.calls[0].destination_y == 0);
    assert(fake.calls[0].source_rect.top == 34);
    assert(fake.calls[0].source_rect.bottom == 38);
    assert(fake.calls[1].destination_y == 56);
    assert(fake.calls[1].source_rect.top == 30);
    assert(fake.calls[1].source_rect.bottom == 34);
}

static void test_one_failed_split_piece_does_not_stop_later_blits(void)
{
    SpinWinSpriteFrameRecord frame = make_frame();
    SpinWinSpriteResourceView resource = {1, &frame, true, false};
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, UINT32_C(0x1111)};
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSpriteRenderRequest request =
        make_request(&resource, &primary, NULL, &backend);
    SpinWinSpriteRenderResult result;

    request.x = 95.0f;
    request.y = 56.0f;
    request.blit_flags = SPINWIN_EXTENDED_BLIT_WRAP_X |
                         SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y;
    fake.result_count = 4;
    fake.results[0] = SPINWIN_DDERR_SURFACELOST;
    fake.results[1] = 0;
    fake.results[2] = 0;
    fake.results[3] = 0;

    result = spinwin_sprite_render(&request);
    assert(result.piece_count == 4);
    assert(fake.call_count == 4);
    assert(result.successful_piece_count == 3);
    assert(result.failed_piece_count == 1);
    assert(result.restore_request_count == 1);
    assert(fake.restore_count == 1);
}

static void test_nonzero_unrecognized_flag_still_selects_extended_helper(void)
{
    SpinWinSpriteFrameRecord frame = make_frame();
    SpinWinSpriteResourceView resource = {1, &frame, true, false};
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, UINT32_C(0x1111)};
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSpriteRenderRequest request =
        make_request(&resource, &primary, NULL, &backend);
    SpinWinSpriteRenderResult result;

    request.x = 10.0f;
    request.y = 10.0f;
    request.blit_flags = UINT32_C(0x80);
    fake.result_count = 1;
    fake.results[0] = 0;

    result = spinwin_sprite_render(&request);
    assert(result.draw_plan.uses_extended_blit_helper);
    assert(result.piece_count == 1);
    assert(fake.call_count == 1);
}

static void test_missing_selected_surface_record_is_not_dereferenced(void)
{
    SpinWinSpriteFrameRecord frame = make_frame();
    SpinWinSpriteResourceView resource = {1, &frame, true, true};
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, UINT32_C(0x1111)};
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSpriteRenderRequest request =
        make_request(&resource, &primary, NULL, &backend);
    SpinWinSpriteRenderResult result;

    request.request_secondary_surface = true;
    request.blit_flags = 0;
    result = spinwin_sprite_render(&request);
    assert(result.draw_plan.selected_surface == SPINWIN_SPRITE_SURFACE_SECONDARY);
    assert(!result.surface_record_available);
    assert(result.piece_count == 0);
    assert(fake.call_count == 0);
}

static void test_invalid_frame_has_no_draws(void)
{
    SpinWinSpriteFrameRecord frame = make_frame();
    SpinWinSpriteResourceView resource = {1, &frame, true, false};
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, UINT32_C(0x1111)};
    FakeBackend fake = {0};
    SpinWinBltFastBackend backend = make_backend(&fake);
    SpinWinSpriteRenderRequest request =
        make_request(&resource, &primary, NULL, &backend);
    SpinWinSpriteRenderResult result;

    request.frame_index = 1;
    result = spinwin_sprite_render(&request);
    assert(!result.draw_plan.draw_requested);
    assert(result.piece_count == 0);
    assert(fake.call_count == 0);
}

int main(void)
{
    test_primary_direct_path_clips_then_blits_once();
    test_secondary_extended_path_splits_four_and_preserves_order();
    test_vertical_only_split_calls_lower_piece_first();
    test_one_failed_split_piece_does_not_stop_later_blits();
    test_nonzero_unrecognized_flag_still_selects_extended_helper();
    test_missing_selected_surface_record_is_not_dereferenced();
    test_invalid_frame_has_no_draws();
    puts("spinwin_sprite_render: 7 tests passed");
    return 0;
}
