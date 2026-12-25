#ifndef SPINWIN_SURFACE_CREATE_H
#define SPINWIN_SURFACE_CREATE_H

#include "spinwin_surface_upload.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef SpinWinSurfaceRecord *(*SpinWinCreateOffscreenSurfaceFn)(
    void *context, uint32_t width, uint32_t height);

typedef struct SpinWinSurfaceCreateBackend {
    SpinWinSurfaceUploadBackend upload;
    SpinWinCreateOffscreenSurfaceFn create_offscreen_surface;
    void *create_context;
} SpinWinSurfaceCreateBackend;

typedef enum SpinWinSurfaceEnsureResult {
    SPINWIN_SURFACE_ENSURE_OK = 0,
    SPINWIN_SURFACE_ENSURE_ALREADY_INITIALIZED = 1,
    SPINWIN_SURFACE_ENSURE_INVALID_ARGUMENT = 2,
    SPINWIN_SURFACE_ENSURE_UPLOAD_FAILED = 3
} SpinWinSurfaceEnsureResult;

typedef struct SpinWinSurfaceEnsureOutcome {
    int primary_created;
    int secondary_created;
    uint32_t source_color_key;
    SpinWinSurfaceUploadResult upload_result;
    SpinWinSurfaceUploadOutcome upload;
} SpinWinSurfaceEnsureOutcome;

/*
 * Reconstructs sub_0040C910.
 *
 * create_secondary_surface corresponds to the nonzero test of resource +0x30.
 * The routine returns immediately when resource +0x1C already contains a
 * surface record. Otherwise it calculates the magenta source key, creates
 * and keys the primary surface, optionally creates/keys the +0x34 secondary
 * surface when requested and missing, then calls sub_0040C790 to upload.
 *
 * The creation callback represents sub_0040DBB0 (allocation from the 64-slot
 * surface-record table plus IDirectDraw::CreateSurface). The embedded upload
 * backend supplies Lock/GetSurfaceDesc/Unlock and SetColorKey operations.
 *
 * For 16-bpp source resources, the original converts the RGB565 magenta key
 * through sub_004110D0. That helper calls sub_004102B0 for a single 1x1 pixel,
 * with one-pixel source/destination pitches and conversion option zero. The
 * readable reconstruction performs that same one-pixel dispatch.
 *
 * The return value and outcome are host-side diagnostics; the original guest
 * routine has a void ABI and ignores the HRESULT from SetColorKey.
 */
SpinWinSurfaceEnsureResult spinwin_ensure_resource_surfaces(
    SpinWinSurfaceUploadResource *resource,
    uint32_t create_secondary_surface,
    const SpinWinSurfaceCreateBackend *backend,
    SpinWinSurfaceEnsureOutcome *outcome);

#ifdef __cplusplus
}
#endif

#endif
