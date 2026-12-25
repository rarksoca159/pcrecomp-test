#ifndef SPINWIN_SURFACE_ACCESS_H
#define SPINWIN_SURFACE_ACCESS_H

#include "spinwin_resource_surfaces.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DDERR_WASSTILLDRAWING UINT32_C(0x8876021C)
#define SPINWIN_DDCKEY_SRCBLT UINT32_C(0x00000008)
#define SPINWIN_DDSURFACEDESC_SIZE UINT32_C(0x0000006C)

typedef struct SpinWinSurfaceRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} SpinWinSurfaceRect;

/* The fields used by this PE from a 0x6C-byte DDSURFACEDESC. */
typedef struct SpinWinSurfaceDesc {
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
    uint8_t opaque[0x6C - 0x28];
} SpinWinSurfaceDesc;

typedef struct SpinWinSurfaceColorKey {
    uint32_t low;
    uint32_t high;
} SpinWinSurfaceColorKey;

typedef uint32_t (*SpinWinSurfaceLockCallFn)(
    void *context,
    uint32_t surface,
    const SpinWinSurfaceRect *rect,
    SpinWinSurfaceDesc *desc,
    uint32_t flags,
    uint32_t event_handle);

typedef uint32_t (*SpinWinSurfaceGetDescCallFn)(
    void *context,
    uint32_t surface,
    SpinWinSurfaceDesc *desc);

typedef uint32_t (*SpinWinSurfaceUnlockCallFn)(
    void *context,
    uint32_t surface,
    uint32_t memory);

typedef uint32_t (*SpinWinSurfaceSetColorKeyCallFn)(
    void *context,
    uint32_t surface,
    uint32_t flags,
    const SpinWinSurfaceColorKey *key);

typedef struct SpinWinSurfaceAccessBackend {
    SpinWinSurfaceLockCallFn lock;
    SpinWinSurfaceGetDescCallFn get_surface_desc;
    SpinWinSurfaceUnlockCallFn unlock;
    SpinWinSurfaceSetColorKeyCallFn set_color_key;
    void *context;
} SpinWinSurfaceAccessBackend;

typedef struct SpinWinSurfaceLockOutcome {
    uint32_t hresult;
    size_t attempts;
    SpinWinSurfaceDesc desc;
} SpinWinSurfaceLockOutcome;

/* Reconstructs sub_0040DCB0: Lock a rectangle, retrying WASSTILLDRAWING. */
uint32_t spinwin_lock_surface_rect(
    const SpinWinSurfaceRecord *record,
    int32_t x,
    int32_t y,
    int32_t width,
    int32_t height,
    const SpinWinSurfaceAccessBackend *backend,
    SpinWinSurfaceLockOutcome *outcome);

/* Reconstructs sub_0040DD50: return lPitch divided by bytes per pixel. */
int32_t spinwin_get_surface_pitch_pixels(
    const SpinWinSurfaceRecord *record,
    int32_t bits_per_pixel,
    const SpinWinSurfaceAccessBackend *backend,
    uint32_t *hresult);

/* Reconstructs sub_0040DD30 and sub_0040DDA0. Both original helpers ignore HRESULT. */
void spinwin_unlock_surface(
    const SpinWinSurfaceRecord *record,
    const SpinWinSurfaceAccessBackend *backend);

void spinwin_set_source_color_key(
    const SpinWinSurfaceRecord *record,
    uint32_t packed_key,
    const SpinWinSurfaceAccessBackend *backend);

#ifdef __cplusplus
}
#endif

#endif
