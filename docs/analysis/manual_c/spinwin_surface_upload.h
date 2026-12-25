#ifndef SPINWIN_SURFACE_UPLOAD_H
#define SPINWIN_SURFACE_UPLOAD_H

#include "spinwin_surface_access.h"
#include "spinwin_surface_convert.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_AUXILIARY_RECT_SIZE 0x28U

typedef struct SpinWinAuxiliaryRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    uint8_t reserved[0x14];
    uint32_t flags;
} SpinWinAuxiliaryRect;

/* Host-side view of the resource fields used by sub_0040C790; not a packed mirror of the guest 0x48-byte object. */
typedef struct SpinWinSurfaceUploadResource {
    uint32_t width;
    uint32_t height;
    unsigned source_bits_per_pixel;
    unsigned conversion_option; /* Original resource field at +0x18. */
    SpinWinSurfaceRecord *primary_surface; /* Original resource field +0x1C. */
    const uint8_t *source_pixels; /* Original resource field +0x20. */
    const uint8_t *palette_rgb; /* Original resource field +0x28. */
    SpinWinSurfaceRecord *secondary_surface; /* Original resource field +0x34. */
    int32_t auxiliary_rect_count; /* Original resource field +0x38. */
    const SpinWinAuxiliaryRect *auxiliary_rects; /* Original resource field +0x40. */
} SpinWinSurfaceUploadResource;

typedef uint8_t *(*SpinWinResolveSurfacePixelsFn)(void *context,
                                                   uint32_t guest_address);

typedef struct SpinWinSurfaceUploadBackend {
    SpinWinSurfaceAccessBackend access;
    unsigned destination_bits_per_pixel;
    SpinWinResolveSurfacePixelsFn resolve_surface_pixels;
    void *resolve_context;
} SpinWinSurfaceUploadBackend;

typedef enum SpinWinSurfaceUploadResult {
    SPINWIN_SURFACE_UPLOAD_OK = 0,
    SPINWIN_SURFACE_UPLOAD_INVALID_ARGUMENT = 1,
    SPINWIN_SURFACE_UPLOAD_PROCESSING_FAILED = 2
} SpinWinSurfaceUploadResult;

typedef struct SpinWinSurfaceUploadOutcome {
    int primary_locked;
    int primary_converted;
    int secondary_locked;
    int secondary_converted;
    size_t mirrored_rectangles;
    size_t skipped_flagged_rectangles;
} SpinWinSurfaceUploadOutcome;

/*
 * Reconstructs the upload coordinator sub_0040C790.
 *
 * The source pitch passed to sub_004102B0 is the resource width. The
 * destination depth is the game's current global display depth. The option
 * at resource +0x18 is forwarded unchanged to the conversion dispatcher.
 * Both destination surfaces are locked over the full resource dimensions.
 * The primary surface is converted then unlocked. The optional secondary
 * surface is converted, its unflagged +0x40 auxiliary rectangles are mirrored
 * horizontally, then it is unlocked.
 *
 * DirectDraw Lock returns a 32-bit guest address. resolve_surface_pixels is
 * the host bridge that converts that guest address into an addressable host
 * pixel pointer; this keeps the module testable on 64-bit hosts.
 *
 * Lock failures are handled like the original void routine: that surface is
 * skipped, and processing continues to the secondary surface. This function
 * reports additional diagnostics; it is not a drop-in ABI replacement for the
 * original guest routine. Invalid auxiliary rectangles are rejected instead
 * of permitting an out-of-bounds host memory access.
 */
SpinWinSurfaceUploadResult spinwin_upload_resource_surfaces(
    const SpinWinSurfaceUploadResource *resource,
    const SpinWinSurfaceUploadBackend *backend,
    SpinWinSurfaceUploadOutcome *outcome);

#ifdef __cplusplus
}
#endif

#endif
