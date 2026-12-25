#include "spinwin_image_resource_registry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct LoaderState {
    size_t calls;
    int return_value;
    const char *expected_path;
} LoaderState;

typedef struct ActionState {
    size_t calls;
    int return_value;
} ActionState;

typedef struct ReleaseLog {
    void *released[16];
    size_t count;
} ReleaseLog;

static int metadata_loader(SpinWinImageResource *resource,
                           const char *path,
                           void *context)
{
    LoaderState *state = (LoaderState *)context;

    ++state->calls;
    if (state->expected_path != NULL &&
        strcmp(path, state->expected_path) != 0) {
        return 0;
    }

    resource->width = 64U;
    resource->height = 32U;
    resource->bits_per_pixel = 24U;
    resource->bytes_per_pixel = 3U;
    return state->return_value;
}

typedef struct RefreshContext {
    LoaderState loader;
    ActionState surface_actions;
    ActionState mask_actions;
    ReleaseLog releases;
} RefreshContext;

static int refresh_pixel_loader(SpinWinImageResource *resource,
                                const char *path,
                                void *context)
{
    RefreshContext *refresh = (RefreshContext *)context;
    LoaderState *state = &refresh->loader;

    ++state->calls;
    if (state->expected_path != NULL &&
        strcmp(path, state->expected_path) != 0) {
        return 0;
    }

    if (resource->pixels == NULL) {
        resource->pixels = (uint8_t *)malloc(1U);
        if (resource->pixels == NULL) {
            return 0;
        }
        resource->pixels[0] = 0xA5U;
    }
    resource->width = 64U;
    resource->height = 32U;
    resource->bits_per_pixel = 24U;
    resource->bytes_per_pixel = 3U;
    return state->return_value;
}

static int ensure_surface(SpinWinImageResource *resource, void *context)
{
    RefreshContext *refresh = (RefreshContext *)context;
    (void)resource;
    ++refresh->surface_actions.calls;
    return refresh->surface_actions.return_value;
}

static int build_mask(SpinWinImageResource *resource, void *context)
{
    RefreshContext *refresh = (RefreshContext *)context;

    ++refresh->mask_actions.calls;
    if (resource->transparency_mask == NULL) {
        resource->transparency_mask = (uint8_t *)malloc(1U);
        if (resource->transparency_mask == NULL) {
            return 0;
        }
        resource->transparency_mask[0] = 0xFFU;
    }
    return refresh->mask_actions.return_value;
}

static void record_release(void *surface_interface, void *context)
{
    RefreshContext *refresh = (RefreshContext *)context;
    ReleaseLog *log = &refresh->releases;

    if (log->count < sizeof(log->released) / sizeof(log->released[0])) {
        log->released[log->count] = surface_interface;
    }
    ++log->count;
}

static int test_lookup_and_existing_registration(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    SpinWinImageResource *found = NULL;
    LoaderState loader = {0U, 1, "images/title.bmp"};
    int created = 0;
    const char name[] = "images/title.bmp";

    CHECK(spinwin_find_image_resource_by_name(&registry, name) == NULL);
    CHECK(spinwin_find_image_resource_by_name(&registry, NULL) == NULL);
    CHECK(spinwin_find_image_resource_by_name(&registry, "") == NULL);

    CHECK(spinwin_register_image_resource(
              &registry, name, 7U, metadata_loader, &loader,
              &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(resource != NULL && created == 1);
    CHECK(registry.slots[0] == resource);
    CHECK(resource->allocation_00 != NULL);
    CHECK(resource->allocation_00 != (void *)name);
    CHECK(strcmp((const char *)resource->allocation_00, name) == 0);
    CHECK(resource->conversion_option == 7U);
    CHECK(resource->opaque_14 == 0U);
    CHECK(loader.calls == 1U);
    CHECK(spinwin_find_image_resource_by_name(&registry, name) == resource);

    /* Existing names update +0x18 but do not invoke the file loader. */
    resource->opaque_14 = 0xAABBCCDDU;
    created = 1;
    CHECK(spinwin_register_image_resource(
              &registry, name, 99U, NULL, NULL,
              &found, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(found == resource && created == 0);
    CHECK(resource->conversion_option == 99U);
    CHECK(resource->opaque_14 == 0xAABBCCDDU);
    CHECK(loader.calls == 1U);

    /* During refresh, touching an existing entry clears its stale mark. */
    CHECK(spinwin_begin_image_resource_refresh(&registry) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(resource->opaque_14 == UINT32_MAX);
    CHECK(spinwin_register_image_resource(
              &registry, name, 101U, NULL, NULL,
              &found, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(found == resource && created == 0);
    CHECK(resource->opaque_14 == 0U);
    CHECK(resource->conversion_option == 101U);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(registry.refresh_active == 0);
    return 0;
}

static int test_new_registration_load_success(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    LoaderState loader = {0U, 1, "images/background.gfx"};
    int created = 0;

    CHECK(spinwin_register_image_resource(
              &registry, "images/background.gfx", 0x55U,
              metadata_loader, &loader, &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(created == 1 && resource != NULL);
    CHECK(registry.slots[0] == resource);
    CHECK(loader.calls == 1U);
    CHECK(resource->width == 64U && resource->height == 32U);
    CHECK(resource->bits_per_pixel == 24U);
    CHECK(resource->conversion_option == 0x55U);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_load_failure_keeps_registered_entry(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    SpinWinImageResource *found = NULL;
    LoaderState loader = {0U, 0, "images/missing.bmp"};
    int created = 0;

    CHECK(spinwin_register_image_resource(
              &registry, "images/missing.bmp", 3U,
              metadata_loader, &loader, &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_LOAD_FAILED);
    CHECK(created == 1 && resource != NULL);
    CHECK(registry.slots[0] == resource);
    CHECK(loader.calls == 1U);
    CHECK(spinwin_find_image_resource_by_name(
              &registry, "images/missing.bmp") == resource);

    /* A second request finds the retained object and does not retry loading. */
    found = NULL;
    created = 1;
    CHECK(spinwin_register_image_resource(
              &registry, "images/missing.bmp", 4U, NULL, NULL,
              &found, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(found == resource && created == 0);
    CHECK(loader.calls == 1U);
    CHECK(resource->conversion_option == 4U);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_invalid_arguments_and_missing_loader(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    int created = 1;

    CHECK(spinwin_register_image_resource(
              &registry, NULL, 0U, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(resource == NULL && created == 0);
    CHECK(spinwin_register_image_resource(
              &registry, "", 0U, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(spinwin_register_image_resource(
              &registry, "x", 0U, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(registry.slots[0] == NULL);
    CHECK(spinwin_register_image_resource(
              NULL, "x", 0U, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(spinwin_register_image_resource(
              &registry, "x", 0U, NULL, NULL,
              NULL, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);

    CHECK(spinwin_begin_image_resource_refresh(NULL) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    return 0;
}

static int test_first_free_slot_and_full_registry(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    char names[SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY][16];
    int created = 0;

    CHECK(spinwin_begin_image_resource_refresh(&registry) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        (void)snprintf(names[i], sizeof(names[i]), "item_%03u", (unsigned)i);
        CHECK(spinwin_register_image_resource(
                  &registry, names[i], (uint32_t)i, NULL, NULL,
                  &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);
        CHECK(created == 1);
        CHECK(registry.slots[i] == resource);
        CHECK(resource->opaque_14 == 0U);
    }

    /* A later match wins over an earlier empty slot; lookup scans all 256. */
    {
        SpinWinImageResource *later = registry.slots[200];
        CHECK(spinwin_image_resource_destroy(registry.slots[73], NULL, NULL) ==
              SPINWIN_IMAGE_RESOURCE_OK);
        free(registry.slots[73]);
        registry.slots[73] = NULL;

        CHECK(spinwin_register_image_resource(
                  &registry, names[200], 999U, NULL, NULL,
                  &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);
        CHECK(resource == later && created == 0);
        CHECK(registry.slots[73] == NULL);
    }

    /* A genuinely new name reuses the first hole. */
    CHECK(spinwin_register_image_resource(
              &registry, "replacement", 0U, NULL, NULL,
              &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(created == 1 && registry.slots[73] == resource);

    CHECK(spinwin_register_image_resource(
              &registry, "overflow", 0U, NULL, NULL,
              &resource, &created) == SPINWIN_IMAGE_RESOURCE_REGISTRY_FULL);
    CHECK(resource == NULL && created == 0);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_refresh_mark_sweep_and_post_actions(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *stale_plain = NULL;
    SpinWinImageResource *stale_surface = NULL;
    SpinWinImageResource *keep = NULL;
    SpinWinImageResource *added_during_refresh = NULL;
    LoaderState initial_loads = {0U, 1, NULL};
    RefreshContext callbacks = {{0U, 1, NULL}, {0U, 1}, {0U, 1}, {{0}, 0U}};
    SpinWinImageSurfaceRecord stale_primary = {0};
    SpinWinImageSurfaceRecord keep_primary = {0};
    SpinWinImageSurfaceRecord keep_secondary = {0};
    SpinWinImageResourceRefreshStats stats;
    int stale_token = 1;
    int keep_primary_token = 2;
    int keep_secondary_token = 3;
    int created = 0;

    CHECK(spinwin_register_image_resource(
              &registry, "stale-plain.bmp", 1U, metadata_loader,
              &initial_loads, &stale_plain, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(spinwin_register_image_resource(
              &registry, "stale-surface.bmp", 2U, metadata_loader,
              &initial_loads, &stale_surface, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(spinwin_register_image_resource(
              &registry, "keep.gfx", 3U, metadata_loader,
              &initial_loads, &keep, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(initial_loads.calls == 3U);

    stale_primary.surface_interface_10 = &stale_token;
    keep_primary.surface_interface_10 = &keep_primary_token;
    keep_secondary.surface_interface_10 = &keep_secondary_token;
    stale_surface->primary_surface = &stale_primary;
    keep->primary_surface = &keep_primary;
    keep->secondary_surface = &keep_secondary;

    CHECK(spinwin_begin_image_resource_refresh(&registry) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(registry.refresh_active == 1);
    CHECK(stale_plain->opaque_14 == UINT32_MAX);
    CHECK(stale_surface->opaque_14 == UINT32_MAX);
    CHECK(keep->opaque_14 == UINT32_MAX);

    /* Only touched resources survive; a new resource is also retained. */
    {
        SpinWinImageResource *touched = NULL;
        CHECK(spinwin_register_image_resource(
                  &registry, "keep.gfx", 30U, NULL, NULL,
                  &touched, &created) == SPINWIN_IMAGE_RESOURCE_OK);
        CHECK(touched == keep && created == 0);
        CHECK(keep->opaque_14 == 0U);
    }

    CHECK(spinwin_register_image_resource(
              &registry, "added-during-refresh.ilbm", 4U, NULL, NULL,
              &added_during_refresh, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(created == 1 && added_during_refresh != NULL);
    CHECK(added_during_refresh->opaque_14 == 0U);
    CHECK(added_during_refresh->pixels == NULL);

    /* Required Release callback is checked before refresh state is mutated. */
    CHECK(spinwin_finish_image_resource_refresh(
              &registry, NULL, refresh_pixel_loader,
              ensure_surface, build_mask,
              1, 1, &callbacks, &stats) ==
          SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK);
    CHECK(registry.refresh_active == 1);
    CHECK(stale_surface->primary_surface == &stale_primary);
    CHECK(keep->primary_surface == &keep_primary);
    CHECK(callbacks.loader.calls == 0U);
    CHECK(callbacks.releases.count == 0U);

    CHECK(spinwin_finish_image_resource_refresh(
              &registry, record_release, refresh_pixel_loader,
              ensure_surface, build_mask,
              1, 1, &callbacks, &stats) == SPINWIN_IMAGE_RESOURCE_OK);

    CHECK(registry.refresh_active == 0);
    CHECK(stats.removed_resources == 2U);
    CHECK(stats.reloaded_resources == 2U);
    CHECK(stats.released_surface_records == 3U);
    CHECK(stats.ensured_surfaces == 2U);
    CHECK(stats.built_masks == 2U);
    CHECK(stats.callback_failures == 0U);
    CHECK(callbacks.loader.calls == 2U);
    CHECK(callbacks.releases.count == 3U);
    CHECK(callbacks.releases.released[0] == &stale_token);
    CHECK(callbacks.releases.released[1] == &keep_primary_token);
    CHECK(callbacks.releases.released[2] == &keep_secondary_token);
    CHECK(spinwin_find_image_resource_by_name(
              &registry, "stale-plain.bmp") == NULL);
    CHECK(spinwin_find_image_resource_by_name(
              &registry, "stale-surface.bmp") == NULL);
    CHECK(spinwin_find_image_resource_by_name(&registry, "keep.gfx") == keep);
    CHECK(spinwin_find_image_resource_by_name(
              &registry, "added-during-refresh.ilbm") ==
          added_during_refresh);
    CHECK(keep->pixels != NULL && keep->pixels[0] == 0xA5U);
    CHECK(added_during_refresh->pixels != NULL);
    CHECK(keep->transparency_mask != NULL);
    CHECK(added_during_refresh->transparency_mask != NULL);
    CHECK(keep->primary_surface == NULL);
    CHECK(keep->secondary_surface == NULL);
    CHECK(callbacks.surface_actions.calls == 2U);
    CHECK(callbacks.mask_actions.calls == 2U);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_refresh_preflight_and_callback_failure(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    LoaderState initial = {0U, 1, NULL};
    RefreshContext callbacks = {{0U, 0, NULL}, {0U, 1}, {0U, 1}, {{0}, 0U}};
    SpinWinImageResourceRefreshStats stats;
    int created = 0;

    CHECK(spinwin_register_image_resource(
              &registry, "refresh-fail.bmp", 1U, metadata_loader,
              &initial, &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(spinwin_begin_image_resource_refresh(&registry) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(spinwin_register_image_resource(
              &registry, "refresh-fail.bmp", 2U, NULL, NULL,
              &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);

    /* The missing loader is rejected before the refresh flag is cleared. */
    CHECK(spinwin_finish_image_resource_refresh(
              &registry, NULL, NULL, NULL, NULL,
              0, 0, NULL, &stats) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(registry.refresh_active == 1);
    CHECK(resource->opaque_14 == 0U);

    CHECK(spinwin_finish_image_resource_refresh(
              &registry, NULL, refresh_pixel_loader, NULL, NULL,
              0, 0, &callbacks, &stats) ==
          SPINWIN_IMAGE_RESOURCE_CALLBACK_FAILED);
    CHECK(registry.refresh_active == 0);
    CHECK(stats.removed_resources == 0U);
    CHECK(stats.reloaded_resources == 0U);
    CHECK(stats.callback_failures == 1U);
    CHECK(callbacks.loader.calls == 1U);

    /* Resource remains registered after a failed refresh reload. */
    CHECK(spinwin_find_image_resource_by_name(
              &registry, "refresh-fail.bmp") == resource);
    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

int main(void)
{
    CHECK(test_lookup_and_existing_registration() == 0);
    CHECK(test_new_registration_load_success() == 0);
    CHECK(test_load_failure_keeps_registered_entry() == 0);
    CHECK(test_invalid_arguments_and_missing_loader() == 0);
    CHECK(test_first_free_slot_and_full_registry() == 0);
    CHECK(test_refresh_mark_sweep_and_post_actions() == 0);
    CHECK(test_refresh_preflight_and_callback_failure() == 0);
    puts("SpinWin named image-resource registry tests: PASS");
    return 0;
}
