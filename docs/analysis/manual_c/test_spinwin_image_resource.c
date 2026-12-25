#include "spinwin_image_resource.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct ReleaseLog {
    void *released[2];
    size_t count;
} ReleaseLog;

static void record_release(void *surface_interface, void *context)
{
    ReleaseLog *log = (ReleaseLog *)context;

    if (log->count < 2U) {
        log->released[log->count] = surface_interface;
    }
    ++log->count;
}

static int test_cleanup_order_and_zeroing(void)
{
    SpinWinImageResource resource = {0};
    SpinWinImageSurfaceRecord primary = {0};
    SpinWinImageSurfaceRecord secondary = {0};
    ReleaseLog log = {{0}, 0U};
    int primary_token = 1;
    int secondary_token = 2;

    resource.allocation_00 = malloc(8U);
    resource.pixels = (uint8_t *)malloc(16U);
    resource.transparency_mask = (uint8_t *)malloc(4U);
    resource.palette = (uint8_t *)malloc(32U);
    resource.auxiliary_records = malloc(40U);
    resource.allocation_44 = malloc(24U);
    CHECK(resource.allocation_00 != NULL);
    CHECK(resource.pixels != NULL);
    CHECK(resource.transparency_mask != NULL);
    CHECK(resource.palette != NULL);
    CHECK(resource.auxiliary_records != NULL);
    CHECK(resource.allocation_44 != NULL);

    primary.opaque_00 = &primary_token;
    primary.surface_interface_10 = &primary_token;
    secondary.opaque_00 = &secondary_token;
    secondary.surface_interface_10 = &secondary_token;

    resource.width = 640U;
    resource.height = 480U;
    resource.bits_per_pixel = 24U;
    resource.bytes_per_pixel = 3U;
    resource.primary_surface = &primary;
    resource.secondary_surface = &secondary;
    resource.auxiliary_record_count = 1U;
    resource.gfx_metadata_2c = 0x12345678U;

    CHECK(spinwin_image_resource_destroy(&resource, record_release, &log) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(log.count == 2U);
    CHECK(log.released[0] == &primary_token);
    CHECK(log.released[1] == &secondary_token);
    CHECK(primary.opaque_00 == NULL);
    CHECK(primary.surface_interface_10 == NULL);
    CHECK(secondary.opaque_00 == NULL);
    CHECK(secondary.surface_interface_10 == NULL);

    CHECK(resource.allocation_00 == NULL);
    CHECK(resource.width == 0U && resource.height == 0U);
    CHECK(resource.bits_per_pixel == 0U && resource.bytes_per_pixel == 0U);
    CHECK(resource.primary_surface == NULL);
    CHECK(resource.pixels == NULL);
    CHECK(resource.transparency_mask == NULL);
    CHECK(resource.palette == NULL);
    CHECK(resource.gfx_metadata_2c == 0U);
    CHECK(resource.secondary_surface == NULL);
    CHECK(resource.auxiliary_record_count == 0U);
    CHECK(resource.auxiliary_records == NULL);
    CHECK(resource.allocation_44 == NULL);
    return 0;
}

static int test_callback_is_required_before_mutation(void)
{
    SpinWinImageResource resource = {0};
    SpinWinImageSurfaceRecord primary = {0};
    ReleaseLog log = {{0}, 0U};

    resource.allocation_00 = malloc(8U);
    CHECK(resource.allocation_00 != NULL);
    primary.opaque_00 = &resource;
    primary.surface_interface_10 = &primary;
    resource.primary_surface = &primary;
    resource.width = 320U;

    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK);
    CHECK(resource.allocation_00 != NULL);
    CHECK(resource.primary_surface == &primary);
    CHECK(resource.width == 320U);
    CHECK(primary.surface_interface_10 == &primary);

    CHECK(spinwin_image_resource_destroy(&resource, record_release, &log) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(log.count == 1U && log.released[0] == &primary);
    return 0;
}

static int test_empty_resource_and_bad_argument(void)
{
    SpinWinImageResource resource = {0};

    CHECK(spinwin_image_resource_destroy(NULL, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(resource.width == 0U && resource.pixels == NULL);
    return 0;
}

int main(void)
{
    CHECK(test_cleanup_order_and_zeroing() == 0);
    CHECK(test_callback_is_required_before_mutation() == 0);
    CHECK(test_empty_resource_and_bad_argument() == 0);
    puts("SpinWin image-resource cleanup tests: PASS");
    return 0;
}
