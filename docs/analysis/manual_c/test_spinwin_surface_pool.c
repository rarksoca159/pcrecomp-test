#include "spinwin_surface_pool.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct FakeCreateSurface {
    uint32_t result;
    uint32_t interface_value;
    int32_t returned_pitch;
    size_t calls;
    SpinWinCreateSurfaceDesc last_desc;
} FakeCreateSurface;

static uint32_t fake_create_surface(void *context,
                                    SpinWinCreateSurfaceDesc *desc,
                                    uint32_t *surface_interface_out)
{
    FakeCreateSurface *fake = context;
    ++fake->calls;
    if (fake->result == 0U) {
        *surface_interface_out = fake->interface_value;
        desc->pitch = fake->returned_pitch;
    }
    fake->last_desc = *desc;
    return fake->result;
}

static int test_first_free_slot_and_descriptor(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    FakeCreateSurface fake = {0};
    SpinWinSurfacePoolBackend backend = {records, fake_create_surface, &fake};
    SpinWinSurfacePoolCreateOutcome outcome;
    SpinWinSurfaceRecord *created;

    records[0].occupied_tag = UINT32_MAX;
    records[0].guest_surface_interface = 0x111U;
    records[2].occupied_tag = UINT32_MAX;
    fake.interface_value = 0xABCDEF01U;
    fake.returned_pitch = 640;

    created = spinwin_create_offscreen_surface(&backend, 320U, 200U, &outcome);
    CHECK(created == &records[1]);
    CHECK(outcome.status == SPINWIN_SURFACE_POOL_CREATE_OK);
    CHECK(outcome.slot_index == 1U && outcome.hresult == 0U);
    CHECK(fake.calls == 1U);
    CHECK(fake.last_desc.size == 0x6CU);
    CHECK(fake.last_desc.flags == 0x0FU);
    CHECK(fake.last_desc.width == 320U && fake.last_desc.height == 200U);
    CHECK(fake.last_desc.caps == 0x40U);
    CHECK(fake.last_desc.pitch == 640);
    CHECK(created->guest_surface_interface == 0xABCDEF01U);
    CHECK(created->occupied_tag == UINT32_MAX);
    CHECK(created->reserved[0] == 320U);
    CHECK(created->reserved[1] == 200U);
    CHECK(created->reserved[2] == 960U); /* returned lPitch + width */
    return 0;
}

static int test_create_failure_does_not_mark_record(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    FakeCreateSurface fake = {0};
    SpinWinSurfacePoolBackend backend = {records, fake_create_surface, &fake};
    SpinWinSurfacePoolCreateOutcome outcome;

    fake.result = UINT32_C(0x80004005);
    CHECK(spinwin_create_offscreen_surface(&backend, 10U, 20U, &outcome) == NULL);
    CHECK(fake.calls == 1U);
    CHECK(outcome.status == SPINWIN_SURFACE_POOL_CREATE_FAILED);
    CHECK(outcome.hresult == UINT32_C(0x80004005));
    CHECK(outcome.slot_index == 0U);
    CHECK(records[0].occupied_tag == 0U);
    CHECK(records[0].reserved[0] == 0U);
    CHECK(records[0].reserved[1] == 0U);
    return 0;
}

static int test_full_pool_skips_create_call(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    FakeCreateSurface fake = {0};
    SpinWinSurfacePoolBackend backend = {records, fake_create_surface, &fake};
    SpinWinSurfacePoolCreateOutcome outcome;

    for (size_t i = 0U; i < SPINWIN_SURFACE_POOL_CAPACITY; ++i) {
        records[i].occupied_tag = UINT32_MAX;
    }

    CHECK(spinwin_create_offscreen_surface(&backend, 1U, 1U, &outcome) == NULL);
    CHECK(outcome.status == SPINWIN_SURFACE_POOL_CREATE_FULL);
    CHECK(fake.calls == 0U);
    return 0;
}

static int test_callback_adapter(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    FakeCreateSurface fake = {0};
    SpinWinSurfacePoolBackend backend = {records, fake_create_surface, &fake};

    fake.interface_value = 0x1234U;
    fake.returned_pitch = 16;
    CHECK(spinwin_surface_pool_create_callback(&backend, 4U, 3U) == &records[0]);
    CHECK(fake.calls == 1U);
    CHECK(records[0].guest_surface_interface == 0x1234U);
    return 0;
}

static int test_invalid_backend(void)
{
    SpinWinSurfacePoolCreateOutcome outcome;
    CHECK(spinwin_create_offscreen_surface(NULL, 1U, 1U, &outcome) == NULL);
    CHECK(outcome.status == SPINWIN_SURFACE_POOL_CREATE_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_first_free_slot_and_descriptor() == 0);
    CHECK(test_create_failure_does_not_mark_record() == 0);
    CHECK(test_full_pool_skips_create_call() == 0);
    CHECK(test_callback_adapter() == 0);
    CHECK(test_invalid_backend() == 0);
    puts("SpinWin surface-pool tests: PASS");
    return 0;
}
