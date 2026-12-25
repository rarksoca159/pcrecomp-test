#include "spinwin_surface_access.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

#define LOG_CAPACITY 8U

typedef struct FakeSurfaceBackend {
    uint32_t lock_results[LOG_CAPACITY];
    size_t lock_result_count;
    size_t lock_result_index;
    size_t lock_calls;
    uint32_t surface;
    SpinWinSurfaceRect last_rect;
    uint32_t last_lock_flags;
    uint32_t last_lock_event;
    uint32_t returned_memory;
    int32_t returned_pitch;
    uint32_t get_desc_result;
    uint32_t get_desc_calls;
    uint32_t unlock_calls;
    uint32_t unlock_memory;
    uint32_t set_key_calls;
    uint32_t set_key_flags;
    SpinWinSurfaceColorKey set_key_value;
} FakeSurfaceBackend;

static uint32_t fake_lock(void *context,
                          uint32_t surface,
                          const SpinWinSurfaceRect *rect,
                          SpinWinSurfaceDesc *desc,
                          uint32_t flags,
                          uint32_t event_handle)
{
    FakeSurfaceBackend *fake = context;
    uint32_t hresult;

    assert(fake != NULL && rect != NULL && desc != NULL);
    assert(fake->lock_result_index < fake->lock_result_count);
    ++fake->lock_calls;
    fake->surface = surface;
    fake->last_rect = *rect;
    fake->last_lock_flags = flags;
    fake->last_lock_event = event_handle;
    assert(desc->size == SPINWIN_DDSURFACEDESC_SIZE);
    hresult = fake->lock_results[fake->lock_result_index++];
    if (hresult == 0U) {
        desc->surface_memory = fake->returned_memory;
        desc->pitch = fake->returned_pitch;
    }
    return hresult;
}

static uint32_t fake_get_surface_desc(void *context,
                                      uint32_t surface,
                                      SpinWinSurfaceDesc *desc)
{
    FakeSurfaceBackend *fake = context;
    assert(fake != NULL && desc != NULL);
    ++fake->get_desc_calls;
    fake->surface = surface;
    assert(desc->size == SPINWIN_DDSURFACEDESC_SIZE);
    desc->pitch = fake->returned_pitch;
    return fake->get_desc_result;
}

static uint32_t fake_unlock(void *context, uint32_t surface, uint32_t memory)
{
    FakeSurfaceBackend *fake = context;
    assert(fake != NULL);
    ++fake->unlock_calls;
    fake->surface = surface;
    fake->unlock_memory = memory;
    return UINT32_C(0x80004005); /* The original wrapper ignores this result. */
}

static uint32_t fake_set_color_key(void *context,
                                   uint32_t surface,
                                   uint32_t flags,
                                   const SpinWinSurfaceColorKey *key)
{
    FakeSurfaceBackend *fake = context;
    assert(fake != NULL && key != NULL);
    ++fake->set_key_calls;
    fake->surface = surface;
    fake->set_key_flags = flags;
    fake->set_key_value = *key;
    return UINT32_C(0x80004005); /* The original wrapper ignores this result. */
}

static SpinWinSurfaceAccessBackend make_backend(FakeSurfaceBackend *fake)
{
    SpinWinSurfaceAccessBackend backend;
    backend.lock = fake_lock;
    backend.get_surface_desc = fake_get_surface_desc;
    backend.unlock = fake_unlock;
    backend.set_color_key = fake_set_color_key;
    backend.context = fake;
    return backend;
}

static void test_lock_builds_rect_and_retries_busy(void)
{
    FakeSurfaceBackend fake = {0};
    SpinWinSurfaceAccessBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord record = {1U, {0U, 0U, 0U}, UINT32_C(0x12345678)};
    SpinWinSurfaceLockOutcome outcome;

    fake.lock_result_count = 3U;
    fake.lock_results[0] = SPINWIN_DDERR_WASSTILLDRAWING;
    fake.lock_results[1] = SPINWIN_DDERR_WASSTILLDRAWING;
    fake.lock_results[2] = 0U;
    fake.returned_memory = UINT32_C(0x76543210);
    fake.returned_pitch = 640;

    assert(spinwin_lock_surface_rect(
               &record, 10, 20, 30, 40, &backend, &outcome) ==
           UINT32_C(0x76543210));
    assert(outcome.attempts == 3U);
    assert(outcome.hresult == 0U);
    assert(outcome.desc.size == SPINWIN_DDSURFACEDESC_SIZE);
    assert(fake.lock_calls == 3U);
    assert(fake.surface == UINT32_C(0x12345678));
    assert(fake.last_rect.left == 10 && fake.last_rect.top == 20);
    assert(fake.last_rect.right == 40 && fake.last_rect.bottom == 60);
    assert(fake.last_lock_flags == 0U && fake.last_lock_event == 0U);
}

static void test_lock_uses_x86_wrapping_rect_addition(void)
{
    FakeSurfaceBackend fake = {0};
    SpinWinSurfaceAccessBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord record = {1U, {0U, 0U, 0U}, UINT32_C(0x12345678)};
    SpinWinSurfaceLockOutcome outcome;

    fake.lock_result_count = 1U;
    fake.lock_results[0] = UINT32_C(0x80004005);
    assert(spinwin_lock_surface_rect(
               &record, INT32_MAX, INT32_MIN, 1, -1, &backend, &outcome) == 0U);
    assert(fake.last_rect.left == INT32_MAX);
    assert(fake.last_rect.right == INT32_MIN);
    assert(fake.last_rect.top == INT32_MIN);
    assert(fake.last_rect.bottom == INT32_MAX);
    assert(outcome.attempts == 1U);
    assert(outcome.hresult == UINT32_C(0x80004005));
}

static void test_pitch_is_reported_in_pixels(void)
{
    FakeSurfaceBackend fake = {0};
    SpinWinSurfaceAccessBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord record = {1U, {0U, 0U, 0U}, UINT32_C(0x12345678)};
    uint32_t hresult = UINT32_MAX;

    fake.returned_pitch = 12;
    fake.get_desc_result = 0U;
    assert(spinwin_get_surface_pitch_pixels(&record, 16, &backend, &hresult) == 6);
    assert(hresult == 0U);
    assert(fake.get_desc_calls == 1U);

    fake.returned_pitch = 16;
    assert(spinwin_get_surface_pitch_pixels(&record, 24, &backend, &hresult) == 5);
}

static void test_unlock_passes_null_and_ignores_hresult(void)
{
    FakeSurfaceBackend fake = {0};
    SpinWinSurfaceAccessBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord record = {1U, {0U, 0U, 0U}, UINT32_C(0x12345678)};

    spinwin_unlock_surface(&record, &backend);
    assert(fake.unlock_calls == 1U);
    assert(fake.surface == UINT32_C(0x12345678));
    assert(fake.unlock_memory == 0U);
}

static void test_source_color_key_uses_srcblt_flag_and_equal_bounds(void)
{
    FakeSurfaceBackend fake = {0};
    SpinWinSurfaceAccessBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord record = {1U, {0U, 0U, 0U}, UINT32_C(0x12345678)};

    spinwin_set_source_color_key(&record, UINT32_C(0xF81F), &backend);
    assert(fake.set_key_calls == 1U);
    assert(fake.set_key_flags == SPINWIN_DDCKEY_SRCBLT);
    assert(fake.set_key_value.low == UINT32_C(0xF81F));
    assert(fake.set_key_value.high == UINT32_C(0xF81F));
}

static void test_invalid_inputs_are_noops(void)
{
    FakeSurfaceBackend fake = {0};
    SpinWinSurfaceAccessBackend backend = make_backend(&fake);
    SpinWinSurfaceRecord record = {1U, {0U, 0U, 0U}, 0U};
    SpinWinSurfaceLockOutcome outcome;
    uint32_t hresult = 0U;

    assert(spinwin_lock_surface_rect(&record, 0, 0, 1, 1,
                                     &backend, &outcome) == 0U);
    assert(spinwin_get_surface_pitch_pixels(&record, 16,
                                            &backend, &hresult) == 0);
    spinwin_unlock_surface(&record, &backend);
    spinwin_set_source_color_key(&record, 0U, &backend);
    assert(fake.lock_calls == 0U && fake.get_desc_calls == 0U);
    assert(fake.unlock_calls == 0U && fake.set_key_calls == 0U);
}

int main(void)
{
    test_lock_builds_rect_and_retries_busy();
    test_lock_uses_x86_wrapping_rect_addition();
    test_pitch_is_reported_in_pixels();
    test_unlock_passes_null_and_ignores_hresult();
    test_source_color_key_uses_srcblt_flag_and_equal_bounds();
    test_invalid_inputs_are_noops();

    puts("SpinWin surface-access tests: PASS");
    return 0;
}
