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
 * surface record. The executable calls Release through the interface pointer
 * at guest record offset +0x10, then clears guest +0x00 and +0x10.
 */
typedef struct SpinWinImageSurfaceRecord {
    void *opaque_00;
    void *surface_interface_10;
} SpinWinImageSurfaceRecord;

typedef void (*SpinWinImageReleaseSurfaceFn)(void *surface_interface,
                                             void *context);

typedef enum SpinWinImageResourceResult {
    SPINWIN_IMAGE_RESOURCE_OK = 0,
    SPINWIN_IMAGE_RESOURCE_INVALID_ARGUMENT = 1,
    SPINWIN_IMAGE_RESOURCE_MISSING_RELEASE_CALLBACK = 2,
    SPINWIN_IMAGE_RESOURCE_OUT_OF_MEMORY = 3,
    SPINWIN_IMAGE_RESOURCE_INVALID_SOURCE = 4,
    SPINWIN_IMAGE_RESOURCE_DESTINATION_NOT_EMPTY = 5,
    SPINWIN_IMAGE_RESOURCE_REGISTRY_FULL = 6,
    SPINWIN_IMAGE_RESOURCE_LOAD_FAILED = 7,
    SPINWIN_IMAGE_RESOURCE_CALLBACK_FAILED = 8
} SpinWinImageResourceResult;

/*
 * Logical field map for the 0x48-byte guest image resource cleaned by
 * sub_0040C400. Pointer sizes follow the host ABI; this is not a packed guest
 * structure and must not be cast onto guest memory.
 *
 * Fields explicitly named with offsets are established by the inspected
 * cleanup / image-loading paths. Other DWORDs remain opaque.
 */
typedef struct SpinWinImageResource {
    void *allocation_00;                    /* guest +0x00; name allocation */
    uint32_t width;                         /* guest +0x04 */
    uint32_t height;                        /* guest +0x08 */
    uint32_t bits_per_pixel;                /* guest +0x0C */
    uint32_t bytes_per_pixel;               /* guest +0x10 */
    uint32_t opaque_14;                      /* guest +0x14; refresh mark: UINT32_MAX stale, 0 touched */
    uint32_t conversion_option;               /* guest +0x18; forwarded to the pixel-conversion dispatcher */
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
    void *allocation_44;               /* guest +0x44; freed, meaning unknown */
} SpinWinImageResource;

/*
 * Reconstructs sub_0040C400's member cleanup and 0x48-byte zeroing.
 *
 * A release callback is required when either surface record exists. It
 * receives the interface pointer from that record; after it returns, the
 * record's opaque_00 and surface_interface_10 fields are cleared. The record
 * storage itself is not freed. The outer resource allocation is freed by
 * the registry caller, as in sub_0040CB20.
 */
SpinWinImageResourceResult spinwin_image_resource_destroy(
    SpinWinImageResource *resource,
    SpinWinImageReleaseSurfaceFn release_surface,
    void *context);

#ifdef __cplusplus
}
#endif

#endif
