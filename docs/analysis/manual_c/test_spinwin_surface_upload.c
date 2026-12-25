#include "spinwin_surface_upload.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct FakeUploadBackend {
    uint32_t lock_addresses[4];
    uint32_t lock_results[4];
    size_t lock_count;
    size_t lock_index;
    uint32_t pitch_bytes[4];
    size_t pitch_count;
    size_t pitch_index;
    uint32_t lock_surfaces[4];
    SpinWinSurfaceRect lock_rects[4];
    uint32_t unlocked_surfaces[4];
    size_t unlock_count;
    uint8_t *resolved[4];
} FakeUploadBackend;

static uint32_t fake_lock(void *context,
                          uint32_t surface,
                          const SpinWinSurfaceRect *rect,
                          SpinWinSurfaceDesc *desc,
                          uint32_t flags,
                          uint32_t event_handle)
{
    FakeUploadBackend *fake = context;
    size_t i = fake->lock_index++;
    (void)flags;
    (void)event_handle;
    if (i >= fake->lock_count) {
        return UINT32_C(0x80004005);
    }
    fake->lock_surfaces[i] = surface;
    fake->lock_rects[i] = *rect;
    if (fake->lock_results[i] == 0U) {
        desc->surface_memory = fake->lock_addresses[i];
    }
    return fake->lock_results[i];
}

static uint32_t fake_get_desc(void *context, uint32_t surface,
                              SpinWinSurfaceDesc *desc)
{
    FakeUploadBackend *fake = context;
    size_t i = fake->pitch_index++;
    (void)surface;
    if (i >= fake->pitch_count) {
        return UINT32_C(0x80004005);
    }
    desc->pitch = (int32_t)fake->pitch_bytes[i];
    return 0U;
}

static uint32_t fake_unlock(void *context, uint32_t surface, uint32_t memory)
{
    FakeUploadBackend *fake = context;
    (void)memory;
    fake->unlocked_surfaces[fake->unlock_count++] = surface;
    return UINT32_C(0x80004005); /* Guest wrapper ignores Unlock HRESULT. */
}

static uint8_t *fake_resolve(void *context, uint32_t guest_address)
{
    FakeUploadBackend *fake = context;
    if (guest_address == UINT32_C(0x1000)) return fake->resolved[0];
    if (guest_address == UINT32_C(0x2000)) return fake->resolved[1];
    return NULL;
}

static SpinWinSurfaceUploadBackend make_backend(FakeUploadBackend *fake,
                                                 unsigned destination_bpp)
{
    SpinWinSurfaceUploadBackend backend;
    memset(&backend, 0, sizeof(backend));
    backend.access.lock = fake_lock;
    backend.access.get_surface_desc = fake_get_desc;
    backend.access.unlock = fake_unlock;
    backend.access.context = fake;
    backend.destination_bits_per_pixel = destination_bpp;
    backend.resolve_surface_pixels = fake_resolve;
    backend.resolve_context = fake;
    return backend;
}

static int test_primary_surface_upload(void)
{
    FakeUploadBackend fake = {0};
    SpinWinSurfaceUploadBackend backend = make_backend(&fake, 16U);
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, 11U};
    const uint8_t source[6] = {255U, 0U, 0U, 0U, 255U, 0U};
    uint8_t destination[6] = {0xCCU, 0xCCU, 0xCCU,
                              0xCCU, 0xCCU, 0xCCU};
    SpinWinSurfaceUploadResource resource = {0};
    SpinWinSurfaceUploadOutcome outcome;

    fake.lock_count = 1U;
    fake.lock_addresses[0] = UINT32_C(0x1000);
    fake.lock_results[0] = 0U;
    fake.pitch_count = 1U;
    fake.pitch_bytes[0] = 6U; /* 3 pixels * 2 bytes. */
    fake.resolved[0] = destination;

    resource.width = 2U;
    resource.height = 1U;
    resource.source_bits_per_pixel = 24U;
    resource.primary_surface = &primary;
    resource.source_pixels = source;

    CHECK(spinwin_upload_resource_surfaces(&resource, &backend, &outcome) ==
          SPINWIN_SURFACE_UPLOAD_OK);
    CHECK(outcome.primary_locked == 1 && outcome.primary_converted == 1);
    CHECK(outcome.secondary_locked == 0);
    CHECK(fake.lock_index == 1U && fake.pitch_index == 1U);
    CHECK(fake.lock_surfaces[0] == 11U);
    CHECK(fake.lock_rects[0].left == 0 && fake.lock_rects[0].top == 0);
    CHECK(fake.lock_rects[0].right == 2 && fake.lock_rects[0].bottom == 1);
    CHECK(fake.unlock_count == 1U && fake.unlocked_surfaces[0] == 11U);
    CHECK(destination[0] == 0x00U && destination[1] == 0xF8U); /* red 565 */
    CHECK(destination[2] == 0xE0U && destination[3] == 0x07U); /* green 565 */
    CHECK(destination[4] == 0xCCU && destination[5] == 0xCCU);
    return 0;
}

static int test_secondary_mirror_and_primary_lock_failure(void)
{
    FakeUploadBackend fake = {0};
    SpinWinSurfaceUploadBackend backend = make_backend(&fake, 16U);
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, 11U};
    SpinWinSurfaceRecord secondary = {1U, {0U, 0U, 0U}, 22U};
    const uint8_t source[24] = {
        255U, 0U, 0U,   0U, 255U, 0U,   0U, 0U, 255U,   255U, 255U, 255U,
        255U, 255U, 0U, 255U, 0U, 255U, 0U, 255U, 255U, 64U, 64U, 64U
    };
    uint8_t destination[20];
    SpinWinAuxiliaryRect rects[2] = {0};
    SpinWinSurfaceUploadResource resource = {0};
    SpinWinSurfaceUploadOutcome outcome;

    memset(destination, 0xCC, sizeof(destination));
    fake.lock_count = 2U;
    fake.lock_results[0] = UINT32_C(0x80004005); /* Primary Lock fails. */
    fake.lock_results[1] = 0U;
    fake.lock_addresses[1] = UINT32_C(0x2000);
    fake.pitch_count = 1U;
    fake.pitch_bytes[0] = 10U; /* 5 pixels * 2 bytes. */
    fake.resolved[1] = destination;

    rects[0].x = 1;
    rects[0].y = 0;
    rects[0].width = 2;
    rects[0].height = 2;
    rects[0].flags = 0U;
    rects[1].x = 0;
    rects[1].y = 0;
    rects[1].width = 1;
    rects[1].height = 1;
    rects[1].flags = 1U; /* Bit 0 set: PE skips this rectangle. */

    resource.width = 4U;
    resource.height = 2U;
    resource.source_bits_per_pixel = 24U;
    resource.conversion_option = 0U;
    resource.primary_surface = &primary;
    resource.secondary_surface = &secondary;
    resource.source_pixels = source;
    resource.auxiliary_rect_count = 2;
    resource.auxiliary_rects = rects;

    CHECK(spinwin_upload_resource_surfaces(&resource, &backend, &outcome) ==
          SPINWIN_SURFACE_UPLOAD_OK);
    CHECK(outcome.primary_locked == 0 && outcome.primary_converted == 0);
    CHECK(outcome.secondary_locked == 1 && outcome.secondary_converted == 1);
    CHECK(outcome.mirrored_rectangles == 1U);
    CHECK(outcome.skipped_flagged_rectangles == 1U);
    CHECK(fake.lock_index == 2U && fake.pitch_index == 1U);
    CHECK(fake.unlock_count == 1U && fake.unlocked_surfaces[0] == 22U);

    /* x=1..2 is mirrored on both rows, without moving row-padding pixels. */
    CHECK(destination[0] != 0xCCU || destination[1] != 0xCCU);
    CHECK(destination[2] == 0x1FU && destination[3] == 0x00U); /* blue */
    CHECK(destination[4] == 0xE0U && destination[5] == 0x07U); /* green */
    CHECK(destination[12] == 0xFFU && destination[13] == 0x07U); /* cyan */
    CHECK(destination[14] == 0x1FU && destination[15] == 0xF8U); /* magenta */
    CHECK(destination[8] == 0xCCU && destination[9] == 0xCCU);
    CHECK(destination[18] == 0xCCU && destination[19] == 0xCCU);
    return 0;
}

static int test_invalid_arguments_and_unmapped_surface(void)
{
    FakeUploadBackend fake = {0};
    SpinWinSurfaceUploadBackend backend = make_backend(&fake, 16U);
    SpinWinSurfaceRecord primary = {1U, {0U, 0U, 0U}, 11U};
    uint8_t source[3] = {0U, 0U, 0U};
    SpinWinSurfaceUploadResource resource = {0};
    SpinWinSurfaceUploadOutcome outcome;

    CHECK(spinwin_upload_resource_surfaces(NULL, &backend, &outcome) ==
          SPINWIN_SURFACE_UPLOAD_INVALID_ARGUMENT);
    resource.width = 1U;
    resource.height = 1U;
    resource.source_bits_per_pixel = 24U;
    resource.primary_surface = &primary;
    resource.source_pixels = source;
    fake.lock_count = 1U;
    fake.lock_addresses[0] = UINT32_C(0xDEAD);
    fake.lock_results[0] = 0U;
    fake.pitch_count = 1U;
    fake.pitch_bytes[0] = 2U;

    CHECK(spinwin_upload_resource_surfaces(&resource, &backend, &outcome) ==
          SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED);
    CHECK(outcome.primary_locked == 1 && outcome.primary_converted == 0);
    CHECK(fake.unlock_count == 1U && fake.unlocked_surfaces[0] == 11U);
    return 0;
}

int main(void)
{
    CHECK(test_primary_surface_upload() == 0);
    CHECK(test_secondary_mirror_and_primary_lock_failure() == 0);
    CHECK(test_invalid_arguments_and_unmapped_surface() == 0);
    puts("SpinWin surface-upload tests: PASS");
    return 0;
}
