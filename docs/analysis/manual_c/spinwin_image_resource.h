#ifndef SPINWIN_IMAGE_RESOURCE_H
#define SPINWIN_IMAGE_RESOURCE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Host-side view of the two fields used by sub_0040DC60.
 *
 * These are semantic fields, not a binary overlay of the original 32-bit
 * surface record. The executable calls IUnknown::Release through the
 * interface pointer at guest record offset +0x10, then clears guest +0x00
 * and +0x10.
 */
typedef struct SpinWinImageSurfaceRecord {
    void *opaque_00;
    void *surface_interface_10;
} SpinWinImageSurfaceRecord;

typedef void (*SpinWinReleaseSurfaceFn)(void *surface_interface,
                                        void *context);

typedef enum SpinWinImageResourceResult {
    SPINWIN_IMAGE_RESOURCE_OK = 0,
    SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT = 1,
    SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK = 2
} SpinWinImageResourceResult;

/*
 * Logical field map for the 0x48-byte guest image resource cleaned by
 * sub_0040C400. Pointer sizes follow the host ABI; this is not a packed guest
 * structure and must not be cast onto guest memory.
 *
 * The fields explicitly named with offsets are the ones whose behavior is
 * established in the inspected cleanup / image-loading paths. Other DWORDs
 * are retained as opaque values.
 */
typedef struct SpinWinImageResource {
    void *allocation_00;                    /* guest +0x00; freed */
    uint32_t width;                         /* guest +0x04 */
    uint32_t height;                        /* guest +0x08 */
    uint32_t bits_per_pixel;                /* guest +0x0C */
    uint32_t bytes_per_pixel;               /* guest +0x10 */
    uint32_t opaque_14;
    uint32_t opaque_18;
    SpinWinImageSurfaceRecord *primary_surface;   /* guest +0x1C */
    uint8_t *pixels;                        /* guest +0x20; freed */
    uint8_t *transparency_mask;             /* guest +0x24; freed */
    uint8_t *palette;                       /* guest +0x28; freed */
    uint32_t gfx_metadata_2c;
    uint32_t opaque_30;
    SpinWinImageSurfaceRecord *secondary_surface; /* guest +0x34 */
    uint32_t auxiliary_record_count;        /* guest +0x38 */
    uint32_t opaque_3c;
    void *auxiliary_records;                /* guest +0x40; freed */
    uint32_t opaque_44;
} SpinWinImageResource;

/*
 * Reconstructs sub_0040C400's member cleanup and 0x48-byte zeroing.
 *
 * The function requires a release callback when either surface record is
 * present. The callback receives the interface pointer from that record;
 * after it returns, the record's opaque_00 and surface_interface_10 fields
 * are cleared, matching sub_0040DC60. The record storage itself is not freed.
 *
 * On MISSING_RELEASE_CALLBACK, no resource fields are changed. This explicit
 * host-side guard prevents silently discarding a live COM interface.
 * The top-level resource allocation is not freed by this routine; the
 * registry cleanup caller does that separately after sub_0040C400 returns.
 */
SpinWinImageResourceResult spinwin_image_resource_destroy(
    SpinWinImageResource *resource,
    SpinWinReleaseSurfaceFn release_surface,
    void *context);

#ifdef __cplusplus
}
#endif

#endif
