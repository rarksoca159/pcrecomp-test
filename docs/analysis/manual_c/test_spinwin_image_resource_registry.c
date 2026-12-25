#include "spinwin_image_resource_registry.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct ReleaseLog {
    void *released[8];
    size_t count;
} ReleaseLog;

static void record_release(void *surface_interface, void *context)
{
    ReleaseLog *log = (ReleaseLog *)context;

    if (log->count < sizeof(log->released) / sizeof(log->released[0])) {
        log->released[log->count] = surface_interface;
    }
    ++log->count;
}

static SpinWinImageResource *new_resource(void)
{
    return (SpinWinImageResource *)calloc(1U, sizeof(SpinWinImageResource));
}

static int test_registry_order_and_outer_free(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageSurfaceRecord primary_a = {0};
    SpinWinImageSurfaceRecord secondary_a = {0};
    SpinWinImageSurfaceRecord primary_b = {0};
    ReleaseLog log = {{0}, 0U};
    size_t destroyed = 99U;
    int token_a1 = 1;
    int token_a2 = 2;
    int token_b1 = 3;

    registry.slots[4] = new_resource();
    registry.slots[200] = new_resource();
    CHECK(registry.slots[4] != NULL && registry.slots[200] != NULL);

    registry.slots[4]->allocation_00 = malloc(8U);
    registry.slots[4]->pixels = (uint8_t *)malloc(4U);
    CHECK(registry.slots[4]->allocation_00 != NULL);
    CHECK(registry.slots[4]->pixels != NULL);
    primary_a.opaque_00 = &token_a1;
    primary_a.surface_interface_10 = &token_a1;
    secondary_a.opaque_00 = &token_a2;
    secondary_a.surface_interface_10 = &token_a2;
    registry.slots[4]->primary_surface = &primary_a;
    registry.slots[4]->secondary_surface = &secondary_a;

    primary_b.opaque_00 = &token_b1;
    primary_b.surface_interface_10 = &token_b1;
    registry.slots[200]->primary_surface = &primary_b;

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, record_release, &log, &destroyed) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(destroyed == 2U);
    CHECK(registry.slots[4] == NULL && registry.slots[200] == NULL);
    CHECK(log.count == 3U);
    CHECK(log.released[0] == &token_a1);
    CHECK(log.released[1] == &token_a2);
    CHECK(log.released[2] == &token_b1);
    CHECK(primary_a.opaque_00 == NULL &&
          primary_a.surface_interface_10 == NULL);
    CHECK(secondary_a.opaque_00 == NULL &&
          secondary_a.surface_interface_10 == NULL);
    CHECK(primary_b.opaque_00 == NULL &&
          primary_b.surface_interface_10 == NULL);
    return 0;
}

static int test_missing_callback_preflight_is_atomic(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageSurfaceRecord primary = {0};
    ReleaseLog log = {{0}, 0U};
    size_t destroyed = 55U;
    int token = 4;

    registry.slots[1] = new_resource();
    registry.slots[2] = new_resource();
    CHECK(registry.slots[1] != NULL && registry.slots[2] != NULL);
    registry.slots[1]->pixels = (uint8_t *)malloc(5U);
    CHECK(registry.slots[1]->pixels != NULL);
    registry.slots[1]->width = 320U;

    primary.opaque_00 = &token;
    primary.surface_interface_10 = &token;
    registry.slots[2]->primary_surface = &primary;

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, &destroyed) ==
          SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK);
    CHECK(destroyed == 0U);
    CHECK(registry.slots[1] != NULL && registry.slots[2] != NULL);
    CHECK(registry.slots[1]->pixels != NULL);
    CHECK(registry.slots[1]->width == 320U);
    CHECK(primary.surface_interface_10 == &token);
    CHECK(log.count == 0U);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, record_release, &log, &destroyed) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(destroyed == 2U && log.count == 1U);
    CHECK(registry.slots[1] == NULL && registry.slots[2] == NULL);
    return 0;
}

static int test_duplicate_resource_pointer_is_rejected(void)
{
    SpinWinImageResourceRegistry registry = {0};
    size_t destroyed = 77U;

    registry.slots[10] = new_resource();
    CHECK(registry.slots[10] != NULL);
    registry.slots[20] = registry.slots[10];

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, &destroyed) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE);
    CHECK(destroyed == 0U);
    CHECK(registry.slots[10] == registry.slots[20]);
    free(registry.slots[10]);
    registry.slots[10] = NULL;
    registry.slots[20] = NULL;
    return 0;
}

static int test_empty_and_invalid_registry(void)
{
    SpinWinImageResourceRegistry registry = {0};
    size_t destroyed = 10U;

    CHECK(spinwin_destroy_image_resource_registry(
              NULL, NULL, NULL, &destroyed) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(destroyed == 0U);
    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, &destroyed) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(destroyed == 0U);
    return 0;
}

int main(void)
{
    CHECK(test_registry_order_and_outer_free() == 0);
    CHECK(test_missing_callback_preflight_is_atomic() == 0);
    CHECK(test_duplicate_resource_pointer_is_rejected() == 0);
    CHECK(test_empty_and_invalid_registry() == 0);
    puts("SpinWin image-resource registry tests: PASS");
    return 0;
}
