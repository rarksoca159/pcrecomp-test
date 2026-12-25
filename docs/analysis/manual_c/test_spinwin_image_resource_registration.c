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
    uint32_t width_to_set;
} LoaderState;

static int fake_loader(SpinWinImageResource *resource,
                       const char *path,
                       void *context)
{
    LoaderState *state = (LoaderState *)context;

    ++state->calls;
    if (state->expected_path != NULL &&
        strcmp(path, state->expected_path) != 0) {
        return 0;
    }
    resource->width = state->width_to_set;
    resource->height = 32U;
    resource->bits_per_pixel = 24U;
    resource->bytes_per_pixel = 3U;
    return state->return_value;
}

static int test_lookup_and_existing_registration(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *first = NULL;
    SpinWinImageResource *found;
    int created = 0;
    LoaderState loader = {0U, 1, NULL, 640U};
    const char name[] = "images/title.bmp";

    CHECK(spinwin_find_image_resource_by_name(&registry, name) == NULL);
    CHECK(spinwin_find_image_resource_by_name(&registry, NULL) == NULL);
    CHECK(spinwin_find_image_resource_by_name(&registry, "") == NULL);

    CHECK(spinwin_register_image_resource(
              &registry, name, 7U, 1, NULL, NULL, &first, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(first != NULL && created == 1);
    CHECK(registry.slots[0] == first);
    CHECK(first->allocation_00 != NULL);
    CHECK(first->allocation_00 != (void *)name);
    CHECK(strcmp((const char *)first->allocation_00, name) == 0);
    CHECK(first->opaque_18 == 7U);
    CHECK(first->opaque_14 == 0U);
    CHECK(spinwin_find_image_resource_by_name(&registry, name) == first);

    /* Existing names update +0x18 but do not invoke the file loader. */
    first->opaque_14 = 0xAABBCCDDU;
    created = 1;
    found = NULL;
    CHECK(spinwin_register_image_resource(
              &registry, name, 99U, 0, NULL, NULL,
              &found, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(found == first && created == 0);
    CHECK(first->opaque_18 == 99U);
    CHECK(first->opaque_14 == 0xAABBCCDDU);
    CHECK(loader.calls == 0U);

    /* Deferred mode clears the observed +0x14 state field. */
    first->opaque_14 = 0x12345678U;
    CHECK(spinwin_register_image_resource(
              &registry, name, 101U, 1, NULL, NULL,
              &found, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(found == first && created == 0);
    CHECK(first->opaque_14 == 0U);
    CHECK(first->opaque_18 == 101U);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_new_registration_load_success(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    LoaderState loader = {0U, 1, "images/background.gfx", 800U};
    int created = 0;

    CHECK(spinwin_register_image_resource(
              &registry, "images/background.gfx", 0x55U, 0,
              fake_loader, &loader, &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(created == 1 && resource != NULL);
    CHECK(registry.slots[0] == resource);
    CHECK(loader.calls == 1U);
    CHECK(resource->width == 800U && resource->height == 32U);
    CHECK(resource->bits_per_pixel == 24U);
    CHECK(resource->opaque_18 == 0x55U);

    CHECK(spinwin_destroy_image_resource_registry(
              &registry, NULL, NULL, NULL) == SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_load_failure_keeps_registered_entry(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    SpinWinImageResource *found;
    LoaderState loader = {0U, 0, "images/missing.bmp", 0U};
    int created = 0;

    CHECK(spinwin_register_image_resource(
              &registry, "images/missing.bmp", 3U, 0,
              fake_loader, &loader, &resource, &created) ==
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
              &registry, "images/missing.bmp", 4U, 0,
              fake_loader, &loader, &found, &created) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(found == resource && created == 0);
    CHECK(loader.calls == 1U);
    CHECK(resource->opaque_18 == 4U);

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
              &registry, NULL, 0U, 1, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(resource == NULL && created == 0);
    CHECK(spinwin_register_image_resource(
              &registry, "", 0U, 1, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(spinwin_register_image_resource(
              &registry, "x", 0U, 0, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(registry.slots[0] == NULL);
    CHECK(spinwin_register_image_resource(
              NULL, "x", 0U, 1, NULL, NULL,
              &resource, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    CHECK(spinwin_register_image_resource(
              &registry, "x", 0U, 1, NULL, NULL,
              NULL, &created) ==
          SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT);
    return 0;
}

static int test_first_free_slot_and_full_registry(void)
{
    SpinWinImageResourceRegistry registry = {0};
    SpinWinImageResource *resource = NULL;
    char names[SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY][16];
    int created = 0;

    for (size_t i = 0U; i < SPINWIN_IMAGE_RESOURCE_REGISTRY_CAPACITY; ++i) {
        (void)snprintf(names[i], sizeof(names[i]), "item_%03u", (unsigned)i);
        CHECK(spinwin_register_image_resource(
                  &registry, names[i], (uint32_t)i, 1,
                  NULL, NULL, &resource, &created) ==
              SPINWIN_IMAGE_RESOURCE_OK);
        CHECK(created == 1);
        CHECK(registry.slots[i] == resource);
    }

    /* A later match wins over an earlier empty slot; lookup scans all 256. */
    {
        SpinWinImageResource *later = registry.slots[200];
        CHECK(spinwin_image_resource_destroy(registry.slots[73], NULL, NULL) ==
              SPINWIN_IMAGE_RESOURCE_OK);
        free(registry.slots[73]);
        registry.slots[73] = NULL;

        CHECK(spinwin_register_image_resource(
                  &registry, names[200], 999U, 1, NULL, NULL,
                  &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);
        CHECK(resource == later && created == 0);
        CHECK(registry.slots[73] == NULL);
    }

    /* A genuinely new name reuses the first hole. */
    CHECK(spinwin_register_image_resource(
              &registry, "replacement", 0U, 1, NULL, NULL,
              &resource, &created) == SPINWIN_IMAGE_RESOURCE_OK);
    CHECK(created == 1 && registry.slots[73] == resource);

    CHECK(spinwin_register_image_resource(
              &registry, "overflow", 0U, 1, NULL, NULL,
              &resource, &created) == SPINWIN_IMAGE_RESOURCE_REGISTRY_FULL);
    CHECK(resource == NULL && created == 0);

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
    puts("SpinWin named image-resource registration tests: PASS");
    return 0;
}
