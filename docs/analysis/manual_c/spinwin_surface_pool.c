#include "spinwin_surface_pool.h"

#include <string.h>

_Static_assert(sizeof(SpinWinCreateSurfaceDesc) ==
                   SPINWIN_DDSURFACEDESC_CREATE_SIZE,
               "CreateSurface descriptor must remain 0x6C bytes");
_Static_assert(offsetof(SpinWinCreateSurfaceDesc, pitch) == 0x10U,
               "DDSURFACEDESC.lPitch must remain at +0x10");
_Static_assert(offsetof(SpinWinCreateSurfaceDesc, surface_memory) == 0x24U,
               "DDSURFACEDESC.lpSurface must remain at +0x24");
_Static_assert(offsetof(SpinWinCreateSurfaceDesc, caps) == 0x68U,
               "DDSURFACEDESC.ddsCaps.dwCaps must remain at +0x68");
_Static_assert(sizeof(SpinWinSurfaceRecord) == 0x14U,
               "Surface-pool records must remain 0x14 bytes");

SpinWinSurfaceRecord *spinwin_create_offscreen_surface(
    const SpinWinSurfacePoolBackend *backend,
    uint32_t width,
    uint32_t height,
    SpinWinSurfacePoolCreateOutcome *outcome)
{
    SpinWinSurfacePoolCreateOutcome local;
    SpinWinSurfaceRecord *record = NULL;

    memset(&local, 0, sizeof(local));
    local.status = SPINWIN_SURFACE_POOL_CREATE_INVALID_ARGUMENT;
    if (outcome != NULL) {
        *outcome = local;
    }

    if (backend == NULL || backend->records == NULL ||
        backend->create_surface == NULL) {
        return NULL;
    }

    for (size_t i = 0U; i < SPINWIN_SURFACE_POOL_CAPACITY; ++i) {
        if (backend->records[i].occupied_tag == 0U) {
            record = &backend->records[i];
            local.slot_index = i;
            break;
        }
    }

    if (record == NULL) {
        local.status = SPINWIN_SURFACE_POOL_CREATE_FULL;
        if (outcome != NULL) {
            *outcome = local;
        }
        return NULL;
    }

    memset(&local.desc, 0, sizeof(local.desc));
    local.desc.size = SPINWIN_DDSURFACEDESC_CREATE_SIZE;
    local.desc.flags = SPINWIN_DDSD_CREATE_FLAGS;
    local.desc.height = height;
    local.desc.width = width;
    local.desc.caps = SPINWIN_DDSCAPS_OFFSCREENPLAIN;

    local.hresult = backend->create_surface(
        backend->context, &local.desc, &record->guest_surface_interface);
    if (local.hresult != 0U) {
        local.status = SPINWIN_SURFACE_POOL_CREATE_FAILED;
        if (outcome != NULL) {
            *outcome = local;
        }
        return NULL;
    }

    record->reserved[0] = width;
    record->reserved[1] = height;
    record->reserved[2] = (uint32_t)local.desc.pitch + width;
    record->occupied_tag = UINT32_MAX;
    local.status = SPINWIN_SURFACE_POOL_CREATE_OK;

    if (outcome != NULL) {
        *outcome = local;
    }
    return record;
}

SpinWinSurfaceRecord *spinwin_surface_pool_create_callback(
    void *context,
    uint32_t width,
    uint32_t height)
{
    return spinwin_create_offscreen_surface(
        (const SpinWinSurfacePoolBackend *)context,
        width,
        height,
        NULL);
}
