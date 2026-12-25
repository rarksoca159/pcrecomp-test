#include "spinwin_resource_surfaces.h"

#include <assert.h>
#include <stdio.h>

#define LOG_CAPACITY 8U

typedef struct ReleaseLog {
    uint32_t values[LOG_CAPACITY];
    size_t count;
} ReleaseLog;

static void record_release(void *context, uint32_t guest_surface_interface)
{
    ReleaseLog *log = context;

    assert(log != NULL);
    assert(log->count < LOG_CAPACITY);
    log->values[log->count] = guest_surface_interface;
    ++log->count;
}

static void test_registry_releases_in_guest_order(void)
{
    SpinWinSurfaceRecord record_a = {1U, {11U, 12U, 13U}, 0x1000U};
    SpinWinSurfaceRecord record_b = {1U, {21U, 22U, 23U}, 0x2000U};
    SpinWinSurfaceRecord record_c = {1U, {31U, 32U, 33U}, 0x3000U};
    SpinWinRegisteredResource resource_a = {&record_a, &record_b};
    SpinWinRegisteredResource resource_c = {&record_c, NULL};
    SpinWinRegisteredResource *registry[SPINWIN_RESOURCE_REGISTRY_CAPACITY] = {0};
    ReleaseLog log = {{0U}, 0U};

    registry[0] = &resource_a;
    registry[2] = &resource_c;

    assert(spinwin_release_registered_surfaces(registry, record_release, &log) == 3U);
    assert(log.count == 3U);
    assert(log.values[0] == 0x1000U);
    assert(log.values[1] == 0x2000U);
    assert(log.values[2] == 0x3000U);

    assert(resource_a.surface_record_1c == NULL);
    assert(resource_a.surface_record_34 == NULL);
    assert(resource_c.surface_record_1c == NULL);
    assert(resource_c.surface_record_34 == NULL);

    assert(record_a.occupied_tag == 0U && record_a.guest_surface_interface == 0U);
    assert(record_b.occupied_tag == 0U && record_b.guest_surface_interface == 0U);
    assert(record_c.occupied_tag == 0U && record_c.guest_surface_interface == 0U);

    /* The original helper leaves the middle three record DWORDs untouched. */
    assert(record_a.reserved[0] == 11U);
    assert(record_b.reserved[1] == 22U);
    assert(record_c.reserved[2] == 33U);
}

static void test_null_registry_or_callback_is_safe(void)
{
    SpinWinSurfaceRecord record = {1U, {0U, 0U, 0U}, 0xABCDU};
    SpinWinRegisteredResource resource = {&record, NULL};
    SpinWinRegisteredResource *registry[SPINWIN_RESOURCE_REGISTRY_CAPACITY] = {0};

    registry[255] = &resource;

    assert(spinwin_release_registered_surfaces(NULL, record_release, NULL) == 0U);
    assert(spinwin_release_registered_surfaces(registry, NULL, NULL) == 0U);
    assert(resource.surface_record_1c == &record);
    assert(record.occupied_tag == 1U);
    assert(record.guest_surface_interface == 0xABCDU);
}

static void test_empty_registry_releases_nothing(void)
{
    SpinWinRegisteredResource *registry[SPINWIN_RESOURCE_REGISTRY_CAPACITY] = {0};
    ReleaseLog log = {{0U}, 0U};

    assert(spinwin_release_registered_surfaces(registry, record_release, &log) == 0U);
    assert(log.count == 0U);
}

int main(void)
{
    test_registry_releases_in_guest_order();
    test_null_registry_or_callback_is_safe();
    test_empty_registry_releases_nothing();

    puts("SpinWin resource-surface tests: PASS");
    return 0;
}
