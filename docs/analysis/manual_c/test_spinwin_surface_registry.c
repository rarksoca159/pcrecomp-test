#include "spinwin_surface_registry.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static const SpinWinSurfaceUploadResource *g_calls[4];
static size_t g_call_count;

/* Replace the downstream upload in this unit test to inspect dispatch only. */
SpinWinSurfaceUploadResult spinwin_upload_resource_surfaces(
    const SpinWinSurfaceUploadResource *resource,
    const SpinWinSurfaceUploadBackend *backend,
    SpinWinSurfaceUploadOutcome *outcome)
{
    (void)backend;
    (void)outcome;
    if (g_call_count < sizeof(g_calls) / sizeof(g_calls[0])) {
        g_calls[g_call_count] = resource;
    }
    ++g_call_count;
    return g_call_count == 2U ? SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED
                              : SPINWIN_SURFACE_UPLOAD_OK;
}

int main(void)
{
    SpinWinSurfaceUploadResource resources[4] = {{0}};
    SpinWinSurfaceRecord records[3] = {{0}};
    const SpinWinSurfaceUploadResource *registry[
        SPINWIN_SURFACE_UPLOAD_REGISTRY_CAPACITY] = {0};
    SpinWinSurfaceUploadBackend backend = {0};
    SpinWinSurfaceRegistryUploadOutcome outcome;

    resources[0].primary_surface = &records[0];
    resources[1].primary_surface = &records[1];
    resources[2].secondary_surface = &records[2];
    resources[3].primary_surface = &records[2];

    registry[2] = &resources[0];
    registry[18] = &resources[2]; /* Secondary only: original skips it. */
    registry[17] = &resources[1];
    registry[255] = &resources[3];

    CHECK(spinwin_upload_registered_resources(registry, &backend, &outcome) == 3U);
    CHECK(outcome.attempted_resources == 3U);
    CHECK(outcome.failed_resources == 1U);
    CHECK(g_call_count == 3U);
    CHECK(g_calls[0] == &resources[0]);
    CHECK(g_calls[1] == &resources[1]);
    CHECK(g_calls[2] == &resources[3]);

    CHECK(spinwin_upload_registered_resources(NULL, &backend, &outcome) == 0U);
    CHECK(outcome.attempted_resources == 0U);
    CHECK(outcome.failed_resources == 0U);

    puts("SpinWin surface-registry upload tests: PASS");
    return 0;
}
