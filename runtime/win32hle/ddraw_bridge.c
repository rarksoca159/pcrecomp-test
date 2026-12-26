#include "ddraw_bridge.h"

#include <string.h>

#include "win32hle.h"

#define DD_OK UINT32_C(0)
#define DDERR_INVALIDPARAMS UINT32_C(0x80070057)
#define DDERR_OUTOFMEMORY UINT32_C(0x8007000E)
#define DDERR_GENERIC UINT32_C(0x80004005)
#define DDERR_UNSUPPORTED UINT32_C(0x80004001)

#define DDSURFACEDESC_PITCH_OFFSET UINT32_C(0x10)

static void release_created_surface(uint32_t release_va,
                                    uint32_t surface_interface)
{
    const uint32_t args[1] = { surface_interface };

    if (release_va != 0U && surface_interface != 0U) {
        (void)hle_call_guest(release_va, 1, args);
    }
}

uint32_t hle_ddraw_create_surface_invoke(
    void *context,
    uint32_t this_interface,
    uint32_t vtable_byte_offset,
    void *descriptor,
    uint32_t *surface_interface_out,
    uint32_t outer_unknown)
{
    uint32_t descriptor_size;
    uint32_t create_surface_va;
    uint32_t get_surface_desc_va;
    uint32_t release_surface_va;
    void *guest_descriptor = NULL;
    uint32_t *guest_surface_out = NULL;
    uint32_t result = DDERR_INVALIDPARAMS;
    uint32_t surface_interface = 0U;

    (void)context;

    if (surface_interface_out != NULL) {
        *surface_interface_out = 0U;
    }

    if (this_interface == 0U ||
        vtable_byte_offset != HLE_DDRAW_CREATESURFACE_VTABLE_OFFSET ||
        descriptor == NULL || surface_interface_out == NULL ||
        outer_unknown != 0U) {
        return DDERR_INVALIDPARAMS;
    }

    memcpy(&descriptor_size, descriptor, sizeof(descriptor_size));
    if (descriptor_size != HLE_DDRAW_SURFACEDESC_SIZE) {
        return DDERR_INVALIDPARAMS;
    }

    /*
     * Serialize the host-side guest-heap operations as well as the shim
     * calls. hle_call_guest is re-entrant under this per-thread machine lock.
     */
    mach_enter();

    create_surface_va = hle_resolve("IDirectDraw::CreateSurface");
    get_surface_desc_va = hle_resolve("IDirectDrawSurface::GetSurfaceDesc");
    release_surface_va = hle_resolve("IDirectDrawSurface::Release");
    if (create_surface_va == 0U ||
        get_surface_desc_va == 0U ||
        release_surface_va == 0U) {
        result = DDERR_UNSUPPORTED;
        goto cleanup;
    }

    guest_descriptor = hle_alloc(HLE_DDRAW_SURFACEDESC_SIZE);
    guest_surface_out = (uint32_t *)hle_alloc(sizeof(*guest_surface_out));
    if (guest_descriptor == NULL || guest_surface_out == NULL) {
        result = DDERR_OUTOFMEMORY;
        goto cleanup;
    }

    memcpy(guest_descriptor, descriptor, HLE_DDRAW_SURFACEDESC_SIZE);
    *guest_surface_out = 0U;

    {
        const uint32_t args[4] = {
            this_interface,
            hle_va(guest_descriptor),
            hle_va(guest_surface_out),
            0U
        };
        result = hle_call_guest(create_surface_va, 4, args);
    }
    if (result != DD_OK) {
        goto cleanup;
    }

    surface_interface = *guest_surface_out;
    if (surface_interface == 0U) {
        result = DDERR_GENERIC;
        goto cleanup;
    }

    /*
     * The HLE CreateSurface shim returns the COM token but does not fill
     * DDSURFACEDESC.lPitch. GetSurfaceDesc supplies the actual aligned pitch.
     */
    {
        const uint32_t args[2] = {
            surface_interface,
            hle_va(guest_descriptor)
        };
        result = hle_call_guest(get_surface_desc_va, 2, args);
    }
    if (result != DD_OK) {
        release_created_surface(release_surface_va, surface_interface);
        goto cleanup;
    }

    {
        uint32_t pitch;
        memcpy(&pitch,
               (const uint8_t *)guest_descriptor + DDSURFACEDESC_PITCH_OFFSET,
               sizeof(pitch));
        if (pitch == 0U) {
            release_created_surface(release_surface_va, surface_interface);
            result = DDERR_GENERIC;
            goto cleanup;
        }
        memcpy((uint8_t *)descriptor + DDSURFACEDESC_PITCH_OFFSET,
               &pitch, sizeof(pitch));
    }

    *surface_interface_out = surface_interface;
    result = DD_OK;

cleanup:
    if (guest_descriptor != NULL) {
        hle_free(guest_descriptor);
    }
    if (guest_surface_out != NULL) {
        hle_free(guest_surface_out);
    }
    mach_leave();
    return result;
}
