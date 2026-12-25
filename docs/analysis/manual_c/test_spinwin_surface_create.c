#include "spinwin_surface_create.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct FakeCreateBackend {
    SpinWinSurfaceRecord records[4];
    int fail_create[4];
    size_t create_count;
    uint32_t create_width[4];
    uint32_t create_height[4];
    size_t color_key_count;
    uint32_t color_key_surface[4];
    uint32_t color_key_low[4];
    uint32_t color_key_high[4];
    uint32_t color_key_flags[4];
    size_t upload_count;
    int upload_saw_primary;
    int upload_saw_secondary;
    unsigned convert_destination_bpp;
    unsigned convert_source_bpp;
    size_t convert_width;
    size_t convert_height;
    size_t convert_source_pitch;
    size_t convert_destination_pitch;
    unsigned convert_option;
    const uint8_t *convert_palette;
    uint16_t convert_source_pixel;
    int convert_calls;
} FakeCreateBackend;

static SpinWinSurfaceRecord *fake_create_surface(void *context,
                                                  uint32_t width,
                                                  uint32_t height)
{
    FakeCreateBackend *fake = context;
    size_t index = fake->create_count++;

    if (index >= 4U) {
        return NULL;
    }
    fake->create_width[index] = width;
    fake->create_height[index] = height;
    if (fake->fail_create[index]) {
        return NULL;
    }

    fake->records[index].occupied_tag = UINT32_MAX;
    fake->records[index].guest_surface_interface = (uint32_t)(0x100U + index);
    return &fake->records[index];
}

static uint32_t fake_set_color_key(void *context,
                                   uint32_t surface,
                                   uint32_t flags,
                                   const SpinWinSurfaceColorKey *key)
{
    FakeCreateBackend *fake = context;
    size_t index = fake->color_key_count++;

    if (index < 4U) {
        fake->color_key_surface[index] = surface;
        fake->color_key_low[index] = key->low;
        fake->color_key_high[index] = key->high;
        fake->color_key_flags[index] = flags;
    }
    return UINT32_C(0x80004005); /* The original wrapper ignores this HRESULT. */
}

/* Verify the exact single-pixel converter call made by sub_004110D0. */
SpinWinSurfaceConvertResult spinwin_convert_surface_pixels(
    uint8_t *destination,
    unsigned destination_bits_per_pixel,
    size_t destination_pitch_pixels,
    const uint8_t *source,
    unsigned source_bits_per_pixel,
    size_t source_pitch_pixels,
    size_t width,
    size_t height,
    const uint8_t *palette_rgb,
    unsigned conversion_option)
{
    FakeCreateBackend *fake = g_fake;
    fake->convert_calls++;
    fake->convert_destination_bpp = destination_bits_per_pixel;
    fake->convert_source_bpp = source_bits_per_pixel;
    fake->convert_width = width;
    fake->convert_height = height;
    fake->convert_source_pitch = source_pitch_pixels;
    fake->convert_destination_pitch = destination_pitch_pixels;
    fake->convert_option = conversion_option;
    fake->convert_palette = palette_rgb;
    fake->convert_source_pixel = (uint16_t)source[0] |
                                 (uint16_t)((uint16_t)source[1] << 8U);

    /* The RGB565 magenta pixel converts to 24-bpp BGR bytes F8,00,F8. */
    if (destination_bits_per_pixel == 24U &&
        source_bits_per_pixel == 16U &&
        width == 1U && height == 1U) {
        destination[0] = 0xF8U;
        destination[1] = 0x00U;
        destination[2] = 0xF8U;
        return SPINWIN_SURFACE_CONVERT_OK;
    }
    return SPINWIN_SURFACE_CONVERT_UNSUPPORTED_FORMAT;
}

static FakeCreateBackend *g_fake;

SpinWinSurfaceUploadResult spinwin_upload_resource_surfaces(
    const SpinWinSurfaceUploadResource *resource,
    const SpinWinSurfaceUploadBackend *backend,
    SpinWinSurfaceUploadOutcome *outcome)
{
    FakeCreateBackend *fake = g_fake;
    (void)backend;
    ++fake->upload_count;
    fake->upload_saw_primary = resource->primary_surface != NULL;
    fake->upload_saw_secondary = resource->secondary_surface != NULL;
    if (outcome != NULL) {
        memset(outcome, 0, sizeof(*outcome));
    }
    return SPINWIN_SURFACE_UPLOAD_OK;
}

static SpinWinSurfaceCreateBackend make_backend(FakeCreateBackend *fake,
                                                 unsigned destination_bpp)
{
    SpinWinSurfaceCreateBackend backend;
    memset(&backend, 0, sizeof(backend));
    backend.upload.access.set_color_key = fake_set_color_key;
    backend.upload.access.context = fake;
    backend.upload.destination_bits_per_pixel = destination_bpp;
    backend.create_offscreen_surface = fake_create_surface;
    backend.create_context = fake;
    return backend;
}

static int test_16_bpp_key_is_converted_to_display_depth(void)
{
    FakeCreateBackend fake = {0};
    SpinWinSurfaceCreateBackend backend = make_backend(&fake, 24U);
    const uint8_t source[2] = {0x1FU, 0xF8U};
    const uint8_t palette[3] = {1U, 2U, 3U};
    SpinWinSurfaceUploadResource resource = {0};
    SpinWinSurfaceEnsureOutcome outcome;
    const uint32_t expected_key = UINT32_C(0x00F800F8);

    g_fake = &fake;
    resource.width = 7U;
    resource.height = 9U;
    resource.source_bits_per_pixel = 16U;
    resource.source_pixels = source;
    resource.palette_rgb = palette;

    CHECK(spinwin_ensure_resource_surfaces(&resource, 0U, &backend, &outcome) ==
          SPINWIN_SURFACE_ENSURE_OK);
    CHECK(fake.create_count == 1U);
    CHECK(fake.create_width[0] == 7U && fake.create_height[0] == 9U);
    CHECK(resource.primary_surface == &fake.records[0]);
    CHECK(resource.secondary_surface == NULL);
    CHECK(fake.color_key_count == 1U);
    CHECK(fake.color_key_surface[0] == 0x100U);
    CHECK(fake.color_key_low[0] == expected_key &&
          fake.color_key_high[0] == expected_key);
    CHECK(fake.color_key_flags[0] == SPINWIN_DDCKEY_SRCBLT);
    CHECK(outcome.source_color_key == expected_key);
    CHECK(outcome.primary_created == 1 && outcome.secondary_created == 0);
    CHECK(fake.convert_calls == 1);
    CHECK(fake.convert_destination_bpp == 24U);
    CHECK(fake.convert_source_bpp == 16U);
    CHECK(fake.convert_width == 1U && fake.convert_height == 1U);
    CHECK(fake.convert_source_pitch == 1U && fake.convert_destination_pitch == 1U);
    CHECK(fake.convert_option == 0U && fake.convert_palette == palette);
    CHECK(fake.convert_source_pixel == 0xF81FU);
    CHECK(fake.upload_count == 1U && fake.upload_saw_primary == 1);
    CHECK(fake.upload_saw_secondary == 0);
    return 0;
}

static int test_secondary_creation_and_existing_primary_early_return(void)
{
    FakeCreateBackend fake = {0};
    SpinWinSurfaceCreateBackend backend = make_backend(&fake, 16U);
    const uint8_t source[3] = {0xFFU, 0x00U, 0xFFU};
    SpinWinSurfaceUploadResource resource = {0};
    SpinWinSurfaceEnsureOutcome outcome;

    g_fake = &fake;
    resource.width = 2U;
    resource.height = 1U;
    resource.source_bits_per_pixel = 24U;
    resource.source_pixels = source;

    CHECK(spinwin_ensure_resource_surfaces(&resource, 1U, &backend, &outcome) ==
          SPINWIN_SURFACE_ENSURE_OK);
    CHECK(fake.create_count == 2U);
    CHECK(resource.primary_surface == &fake.records[0]);
    CHECK(resource.secondary_surface == &fake.records[1]);
    CHECK(fake.color_key_count == 2U);
    CHECK(fake.color_key_low[0] == 0xF81FU &&
          fake.color_key_low[1] == 0xF81FU);
    CHECK(fake.upload_count == 1U);
    CHECK(fake.upload_saw_primary == 1 && fake.upload_saw_secondary == 1);

    CHECK(spinwin_ensure_resource_surfaces(&resource, 1U, &backend, &outcome) ==
          SPINWIN_SURFACE_ENSURE_ALREADY_INITIALIZED);
    CHECK(fake.create_count == 2U);
    CHECK(fake.color_key_count == 2U);
    CHECK(fake.upload_count == 1U);
    return 0;
}

static int test_secondary_attempt_continues_after_primary_creation_failure(void)
{
    FakeCreateBackend fake = {0};
    SpinWinSurfaceCreateBackend backend = make_backend(&fake, 16U);
    const uint8_t source[3] = {0xFFU, 0x00U, 0xFFU};
    SpinWinSurfaceUploadResource resource = {0};
    SpinWinSurfaceEnsureOutcome outcome;

    g_fake = &fake;
    fake.fail_create[0] = 1;
    resource.width = 1U;
    resource.height = 1U;
    resource.source_bits_per_pixel = 24U;
    resource.source_pixels = source;

    CHECK(spinwin_ensure_resource_surfaces(&resource, 1U, &backend, &outcome) ==
          SPINWIN_SURFACE_ENSURE_OK);
    CHECK(fake.create_count == 2U);
    CHECK(resource.primary_surface == NULL);
    CHECK(resource.secondary_surface == &fake.records[1]);
    CHECK(fake.color_key_count == 1U);
    CHECK(fake.color_key_surface[0] == 0x101U);
    CHECK(fake.upload_count == 1U);
    CHECK(fake.upload_saw_primary == 0 && fake.upload_saw_secondary == 1);
    return 0;
}

int main(void)
{
    CHECK(test_16_bpp_key_is_converted_to_display_depth() == 0);
    CHECK(test_secondary_creation_and_existing_primary_early_return() == 0);
    CHECK(test_secondary_attempt_continues_after_primary_creation_failure() == 0);
    puts("SpinWin surface-create tests: PASS");
    return 0;
}
