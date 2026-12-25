#ifndef SPINWIN_SURFACE_REGISTRY_H
#define SPINWIN_SURFACE_REGISTRY_H

#include "spinwin_surface_upload.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_SURFACE_UPLOAD_REGISTRY_CAPACITY 256U

typedef struct SpinWinSurfaceRegistryUploadOutcome {
    size_t attempted_resources;
    size_t failed_resources;
} SpinWinSurfaceRegistryUploadOutcome;

/*
 * Reconstructs sub_0040C8E0. The original scans the 256 DWORD registry slots
 * from 0x008EC77C to 0x008ECB7C in ascending order. It calls sub_0040C790
 * only when the resource pointer and its +0x1C primary surface-record pointer
 * are both nonzero. The optional +0x34 surface is handled by that upload call.
 *
 * The return value and outcome are host-side diagnostics: the return value is
 * the number of upload calls attempted, and failed_resources counts calls
 * whose standalone adapter returned a non-OK diagnostic result.
 */
size_t spinwin_upload_registered_resources(
    const SpinWinSurfaceUploadResource *const registry[
        SPINWIN_SURFACE_UPLOAD_REGISTRY_CAPACITY],
    const SpinWinSurfaceUploadBackend *backend,
    SpinWinSurfaceRegistryUploadOutcome *outcome);

#ifdef __cplusplus
}
#endif

#endif
