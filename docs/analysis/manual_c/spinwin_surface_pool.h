#ifndef SPINWIN_SURFACE_POOL_H
#define SPINWIN_SURFACE_POOL_H

#include "spinwin_surface_access.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_SURFACE_POOL_CAPACITY 64U
#define SPINWIN_DDSURFACEDESC_CREATE_SIZE 0x6CU
#define SPINWIN_DDSD_CREATE_FLAGS UINT32_C(0x0000000F)
#define SPINWIN_DDSCAPS_OFFSCREENPLAIN UINT32_C(0x00000040)

typedef struct SpinWinCreateSurfaceDesc {
    uint32_t size;
    uint32_t flags;
    uint32_t height;
    uint32_t width;
    int32_t pitch;
    uint32_t back_buffer_count;
    uint32_t mip_map_count;
    uint32_t alpha_bit_depth;
    uint32_t reserved;
    uint32_t surface_memory;
    uint8_t opaque[0x40];
    uint32_t caps;
} SpinWinCreateSurfaceDesc;

typedef uint32_t (*SpinWinCreateSurfaceCallFn)(
    void *context,
    SpinWinCreateSurfaceDesc *desc,
    uint32_t *surface_interface_out);

typedef enum SpinWinSurfacePoolCreateStatus {
    SPINWIN_SURFACE_POOL_CREATE_OK = 0,
    SPINWIN_SURFACE_POOL_CREATE_INVALID_ARGUMENT = 1,
    SPINWIN_SURFACE_POOL_CREATE_FULL = 2,
    SPINWIN_SURFACE_POOL_CREATE_FAILED = 3
} SpinWinSurfacePoolCreateStatus;

typedef struct SpinWinSurfacePoolCreateOutcome {
    SpinWinSurfacePoolCreateStatus status;
    size_t slot_index;
    uint32_t hresult;
    SpinWinCreateSurfaceDesc desc;
} SpinWinSurfacePoolCreateOutcome;

typedef struct SpinWinSurfacePoolBackend {
    /* Must point to a contiguous array of 64 SpinWinSurfaceRecord values. */
    SpinWinSurfaceRecord *records;
    SpinWinCreateSurfaceCallFn create_surface;
    void *context;
} SpinWinSurfacePoolBackend;

/*
 * Reconstructs sub_0040DBB0. It finds the first record whose +0x00 marker is
 * zero, builds the original 0x6C-byte descriptor (flags 0x0F, off-screen
 * plain caps 0x40, supplied width/height), and invokes the CreateSurface
 * adapter. The adapter writes the returned COM interface into record +0x10.
 *
 * On success the wrapper stores width at record +0x04, height at +0x08,
 * lPitch + width (32-bit wrap) at +0x0C, and 0xFFFFFFFF at +0x00.
 * CreateSurface failures and a full 64-record pool return NULL; no retry is
 * performed. The outcome is additional host-side diagnostics.
 */
SpinWinSurfaceRecord *spinwin_create_offscreen_surface(
    const SpinWinSurfacePoolBackend *backend,
    uint32_t width,
    uint32_t height,
    SpinWinSurfacePoolCreateOutcome *outcome);

/* Adapter with the exact callback shape used by spinwin_ensure_resource_surfaces. */
SpinWinSurfaceRecord *spinwin_surface_pool_create_callback(
    void *context,
    uint32_t width,
    uint32_t height);

#ifdef __cplusplus
}
#endif

#endif
