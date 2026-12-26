#ifndef WIN32HLE_DDRAW_BRIDGE_H
#define WIN32HLE_DDRAW_BRIDGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HLE_DDRAW_CREATESURFACE_VTABLE_OFFSET UINT32_C(0x18)
#define HLE_DDRAW_SURFACEDESC_SIZE UINT32_C(0x6C)

/*
 * Host-side invocation callback for the manual-C DirectDraw CreateSurface
 * adapter. descriptor is a host pointer to a 0x6C-byte DDSURFACEDESC; the
 * bridge copies it into guest memory before invoking any HLE shim.
 *
 * On success, the created guest surface token and the actual lPitch are
 * copied back to the host output word and descriptor. The bridge releases
 * the new surface if its GetSurfaceDesc pitch query fails.
 */
uint32_t hle_ddraw_create_surface_invoke(
    void *context,
    uint32_t this_interface,
    uint32_t vtable_byte_offset,
    void *descriptor,
    uint32_t *surface_interface_out,
    uint32_t outer_unknown);

#ifdef __cplusplus
}
#endif

#endif
