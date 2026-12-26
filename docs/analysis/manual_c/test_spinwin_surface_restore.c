#include "spinwin_surface_restore.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct RestoreTrace {
    uint32_t surfaces[SPINWIN_SURFACE_POOL_CAPACITY + 4U];
    size_t count;
} RestoreTrace;

static void record_restore(void *context, uint32_t surface)
{
    RestoreTrace *trace = context;

    if (trace->count < sizeof(trace->surfaces) / sizeof(trace->surfaces[0])) {
        trace->surfaces[trace->count] = surface;
    }
    ++trace->count;
}

static int test_restores_display_surfaces_then_marked_pool_entries(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    SpinWinSurfaceRestoreState state = {
        UINT32_C(0x100), UINT32_C(0x200), records, UINT32_MAX
    };
    RestoreTrace trace = {{0}, 0U};
    SpinWinSurfaceRestoreBackend backend = {record_restore, &trace};
    SpinWinSurfaceRestoreOutcome outcome;

    records[0].occupied_tag = UINT32_MAX;
    records[0].guest_surface_interface = UINT32_C(0x300);
    records[0].reserved[0] = UINT32_C(0xAABBCCDD);
    records[1].guest_surface_interface = UINT32_C(0x301);
    records[2].occupied_tag = UINT32_MAX;
    records[63].occupied_tag = 1U;
    records[63].guest_surface_interface = UINT32_C(0x33F);

    CHECK(spinwin_restore_surfaces(&state, &backend, &outcome) ==
          SPINWIN_SURFACE_RESTORE_OK);
    CHECK(trace.count == 4U);
    CHECK(trace.surfaces[0] == UINT32_C(0x100));
    CHECK(trace.surfaces[1] == UINT32_C(0x200));
    CHECK(trace.surfaces[2] == UINT32_C(0x300));
    CHECK(trace.surfaces[3] == UINT32_C(0x33F));
    CHECK(outcome.display_surfaces_restored == 2U);
    CHECK(outcome.pool_records_scanned == SPINWIN_SURFACE_POOL_CAPACITY);
    CHECK(outcome.pool_surfaces_restored == 2U);
    CHECK(state.restore_pending == 0U);
    CHECK(records[0].reserved[0] == UINT32_C(0xAABBCCDD));
    CHECK(records[0].occupied_tag == UINT32_MAX);
    CHECK(records[0].guest_surface_interface == UINT32_C(0x300));
    return 0;
}

static int test_restore_is_not_gated_by_pending_flag(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    SpinWinSurfaceRestoreState state = {0U, 0U, records, 0U};
    RestoreTrace trace = {{0}, 0U};
    SpinWinSurfaceRestoreBackend backend = {record_restore, &trace};
    SpinWinSurfaceRestoreOutcome outcome;

    records[4].occupied_tag = 1U;
    records[4].guest_surface_interface = UINT32_C(0x404);

    CHECK(spinwin_restore_surfaces(&state, &backend, &outcome) ==
          SPINWIN_SURFACE_RESTORE_OK);
    CHECK(trace.count == 1U && trace.surfaces[0] == UINT32_C(0x404));
    CHECK(outcome.display_surfaces_restored == 0U);
    CHECK(outcome.pool_records_scanned == SPINWIN_SURFACE_POOL_CAPACITY);
    CHECK(outcome.pool_surfaces_restored == 1U);
    CHECK(state.restore_pending == 0U);
    return 0;
}

static int test_duplicate_interfaces_are_restored_each_time(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    SpinWinSurfaceRestoreState state = {
        UINT32_C(0x777), UINT32_C(0x777), records, UINT32_MAX
    };
    RestoreTrace trace = {{0}, 0U};
    SpinWinSurfaceRestoreBackend backend = {record_restore, &trace};

    records[0].occupied_tag = 1U;
    records[0].guest_surface_interface = UINT32_C(0x777);

    CHECK(spinwin_restore_surfaces(&state, &backend, NULL) ==
          SPINWIN_SURFACE_RESTORE_OK);
    CHECK(trace.count == 3U);
    CHECK(trace.surfaces[0] == UINT32_C(0x777));
    CHECK(trace.surfaces[1] == UINT32_C(0x777));
    CHECK(trace.surfaces[2] == UINT32_C(0x777));
    return 0;
}

static int test_empty_pass_still_clears_pending(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    SpinWinSurfaceRestoreState state = {0U, 0U, records, UINT32_MAX};
    RestoreTrace trace = {{0}, 0U};
    SpinWinSurfaceRestoreBackend backend = {record_restore, &trace};
    SpinWinSurfaceRestoreOutcome outcome;

    CHECK(spinwin_restore_surfaces(&state, &backend, &outcome) ==
          SPINWIN_SURFACE_RESTORE_OK);
    CHECK(trace.count == 0U);
    CHECK(outcome.pool_records_scanned == SPINWIN_SURFACE_POOL_CAPACITY);
    CHECK(state.restore_pending == 0U);
    return 0;
}

static int test_invalid_arguments_do_not_clear_pending(void)
{
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY] = {{0}};
    SpinWinSurfaceRestoreState state = {0U, 0U, records, UINT32_MAX};
    RestoreTrace trace = {{0}, 0U};
    SpinWinSurfaceRestoreBackend backend = {record_restore, &trace};
    SpinWinSurfaceRestoreOutcome outcome = {99U, 99U, 99U};
    SpinWinSurfaceRestoreBackend missing_callback = {NULL, NULL};

    CHECK(spinwin_restore_surfaces(NULL, &backend, &outcome) ==
          SPINWIN_SURFACE_RESTORE_INVALID_ARGUMENT);
    CHECK(outcome.display_surfaces_restored == 0U);
    CHECK(outcome.pool_records_scanned == 0U);
    CHECK(spinwin_restore_surfaces(&state, &missing_callback, NULL) ==
          SPINWIN_SURFACE_RESTORE_INVALID_ARGUMENT);
    CHECK(state.restore_pending == UINT32_MAX);
    CHECK(trace.count == 0U);
    state.records = NULL;
    CHECK(spinwin_restore_surfaces(&state, &backend, NULL) ==
          SPINWIN_SURFACE_RESTORE_INVALID_ARGUMENT);
    CHECK(state.restore_pending == UINT32_MAX);
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_restores_display_surfaces_then_marked_pool_entries();
    failures += test_restore_is_not_gated_by_pending_flag();
    failures += test_duplicate_interfaces_are_restored_each_time();
    failures += test_empty_pass_still_clears_pending();
    failures += test_invalid_arguments_do_not_clear_pending();

    if (failures != 0) {
        return 1;
    }

    puts("spinwin_surface_restore: 5 tests passed");
    return 0;
}
