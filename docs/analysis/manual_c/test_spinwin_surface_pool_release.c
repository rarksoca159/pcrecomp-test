#include "spinwin_surface_pool_release.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct ReleaseTrace {
    uint32_t interfaces[SPINWIN_SURFACE_POOL_CAPACITY];
    size_t count;
    SpinWinSurfaceRecord *observe_record;
    uint32_t marker_during_callback;
    uint32_t interface_during_callback;
} ReleaseTrace;

static void record_release(void *context, uint32_t guest_interface)
{
    ReleaseTrace *trace = context;

    if (trace->count < SPINWIN_SURFACE_POOL_CAPACITY) {
        trace->interfaces[trace->count] = guest_interface;
    }
    if (trace->observe_record != NULL) {
        trace->marker_during_callback = trace->observe_record->occupied_tag;
        trace->interface_during_callback =
            trace->observe_record->guest_surface_interface;
    }
    ++trace->count;
}

static int test_releases_occupied_records_in_pool_order(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    ReleaseTrace trace = {0};

    records[0].occupied_tag = UINT32_MAX;
    records[0].guest_surface_interface = UINT32_C(0x100);
    records[5].occupied_tag = 1U;
    records[5].guest_surface_interface = UINT32_C(0x105);
    records[63].occupied_tag = UINT32_C(0xFFFFFFFF);
    records[63].guest_surface_interface = UINT32_C(0x13F);

    CHECK(spinwin_release_surface_pool(records, record_release, &trace) == 3U);
    CHECK(trace.count == 3U);
    CHECK(trace.interfaces[0] == UINT32_C(0x100));
    CHECK(trace.interfaces[1] == UINT32_C(0x105));
    CHECK(trace.interfaces[2] == UINT32_C(0x13F));
    CHECK(records[0].occupied_tag == 0U &&
          records[0].guest_surface_interface == 0U);
    CHECK(records[5].occupied_tag == 0U &&
          records[5].guest_surface_interface == 0U);
    CHECK(records[63].occupied_tag == 0U &&
          records[63].guest_surface_interface == 0U);
    return 0;
}

static int test_unoccupied_slot_is_skipped_even_with_interface_token(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    ReleaseTrace trace = {0};

    records[12].guest_surface_interface = UINT32_C(0x212);
    records[12].reserved[0] = UINT32_C(0xAABBCCDD);

    CHECK(spinwin_release_surface_pool(records, record_release, &trace) == 0U);
    CHECK(trace.count == 0U);
    CHECK(records[12].guest_surface_interface == UINT32_C(0x212));
    CHECK(records[12].reserved[0] == UINT32_C(0xAABBCCDD));
    return 0;
}

static int test_occupied_record_calls_release_even_with_null_interface(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    ReleaseTrace trace = {0};

    records[7].occupied_tag = UINT32_MAX;
    records[7].guest_surface_interface = 0U;

    CHECK(spinwin_release_surface_pool(records, record_release, &trace) == 1U);
    CHECK(trace.count == 1U);
    CHECK(trace.interfaces[0] == 0U);
    CHECK(records[7].occupied_tag == 0U);
    CHECK(records[7].guest_surface_interface == 0U);
    return 0;
}

static int test_record_is_cleared_only_after_release_callback(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    ReleaseTrace trace = {0};

    records[3].occupied_tag = UINT32_MAX;
    records[3].guest_surface_interface = UINT32_C(0x303);
    records[3].reserved[0] = UINT32_C(0xAAAA);
    records[3].reserved[1] = UINT32_C(0xBBBB);
    records[3].reserved[2] = UINT32_C(0xCCCC);
    trace.observe_record = &records[3];

    CHECK(spinwin_release_surface_pool(records, record_release, &trace) == 1U);
    CHECK(trace.count == 1U);
    CHECK(trace.marker_during_callback == UINT32_MAX);
    CHECK(trace.interface_during_callback == UINT32_C(0x303));
    CHECK(records[3].occupied_tag == 0U);
    CHECK(records[3].guest_surface_interface == 0U);
    CHECK(records[3].reserved[0] == UINT32_C(0xAAAA));
    CHECK(records[3].reserved[1] == UINT32_C(0xBBBB));
    CHECK(records[3].reserved[2] == UINT32_C(0xCCCC));
    return 0;
}

static int test_invalid_arguments_do_not_mutate_pool(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    const SpinWinSurfaceRecord original = {
        UINT32_MAX, {1U, 2U, 3U}, UINT32_C(0x444)
    };
    ReleaseTrace trace = {0};

    records[0] = original;
    CHECK(spinwin_release_surface_pool(NULL, record_release, &trace) == 0U);
    CHECK(spinwin_release_surface_pool(records, NULL, &trace) == 0U);
    CHECK(trace.count == 0U);
    CHECK(memcmp(&records[0], &original, sizeof(original)) == 0);
    return 0;
}

static int test_single_record_release_is_unconditional_and_preserves_metadata(void)
{
    SpinWinSurfaceRecord record = {
        0U, { UINT32_C(0xAAAA), UINT32_C(0xBBBB), UINT32_C(0xCCCC) },
        UINT32_C(0x321)
    };
    ReleaseTrace trace = {0};

    CHECK(spinwin_release_surface_record(&record, record_release, &trace) == 1);
    CHECK(trace.count == 1U && trace.interfaces[0] == UINT32_C(0x321));
    CHECK(record.occupied_tag == 0U && record.guest_surface_interface == 0U);
    CHECK(record.reserved[0] == UINT32_C(0xAAAA));
    CHECK(record.reserved[1] == UINT32_C(0xBBBB));
    CHECK(record.reserved[2] == UINT32_C(0xCCCC));
    CHECK(spinwin_release_surface_record(NULL, record_release, &trace) == 0);
    CHECK(spinwin_release_surface_record(&record, NULL, &trace) == 0);
    CHECK(trace.count == 1U);
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_releases_occupied_records_in_pool_order();
    failures += test_unoccupied_slot_is_skipped_even_with_interface_token();
    failures += test_occupied_record_calls_release_even_with_null_interface();
    failures += test_record_is_cleared_only_after_release_callback();
    failures += test_invalid_arguments_do_not_mutate_pool();
    failures += test_single_record_release_is_unconditional_and_preserves_metadata();

    if (failures != 0) {
        return 1;
    }

    puts("spinwin_surface_pool_release: 6 tests passed");
    return 0;
}
