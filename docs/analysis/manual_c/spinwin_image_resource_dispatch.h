#ifndef SPINWIN_IMAGE_RESOURCE_DISPATCH_H
#define SPINWIN_IMAGE_RESOURCE_DISPATCH_H

#include "spinwin_image_resource.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinImageResourceFormat {
    SPINWIN_IMAGE_RESOURCE_FORMAT_UNKNOWN = 0,
    SPINWIN_IMAGE_RESOURCE_FORMAT_BMP24 = 1,
    SPINWIN_IMAGE_RESOURCE_FORMAT_ILBM = 2,
    SPINWIN_IMAGE_RESOURCE_FORMAT_GFX = 3
} SpinWinImageResourceFormat;

typedef enum SpinWinImageResourceDispatchResult {
    SPINWIN_IMAGE_RESOURCE_DISPATCH_OK = 0,
    SPINWIN_IMAGE_RESOURCE_DISPATCH_INVALID_ARGUMENT = 1,
    SPINWIN_IMAGE_RESOURCE_DISPATCH_NOT_SUPPORTED = 2,
    SPINWIN_IMAGE_RESOURCE_DISPATCH_DECODE_FAILED = 3,
    SPINWIN_IMAGE_RESOURCE_DISPATCH_RESOURCE_REJECTED = 4,
    SPINWIN_IMAGE_RESOURCE_DISPATCH_FILE_READ_FAILED = 5
} SpinWinImageResourceDispatchResult;

/*
 * Read/release pair for the registry-compatible callback below. read_file
 * must return an owned, writable, nonnull allocation through file_data when
 * it reports success. release_file is called for every nonnull allocation
 * returned by read_file, including decode failures and read-error cleanup.
 */
typedef int (*SpinWinImageResourceReadFileFn)(
    void *context,
    const char *path,
    uint8_t **file_data,
    size_t *file_size);

typedef void (*SpinWinImageResourceReleaseFileFn)(
    void *context,
    uint8_t *file_data);

typedef struct SpinWinImageResourceFileBackend {
    SpinWinImageResourceReadFileFn read_file;
    SpinWinImageResourceReleaseFileFn release_file;
    void *context;
} SpinWinImageResourceFileBackend;

/*
 * Reconstructs the useful data/decoder path of sub_0040C490.
 *
 * Probe order is BMP24, ILBM, then GFX. The first matching probe selects its
 * decoder; a decode failure does not try another format. The decoded buffers
 * are transferred into the common resource, preserving registry-owned fields
 * (+0x00 name, +0x14 refresh mark, and +0x18 conversion option).
 *
 * format_out may be NULL. Otherwise it is set to UNKNOWN initially and to the
 * selected format as soon as one of the probes accepts the data.
 */
SpinWinImageResourceDispatchResult spinwin_load_image_resource_data(
    SpinWinImageResource *resource,
    const uint8_t *file_data,
    size_t file_size,
    SpinWinImageResourceFormat *format_out);

/*
 * Read one resource through the supplied file backend and preserve the
 * detailed read/decode/transfer result.
 */
SpinWinImageResourceDispatchResult spinwin_load_image_resource_path(
    SpinWinImageResource *resource,
    const char *path,
    const SpinWinImageResourceFileBackend *backend,
    SpinWinImageResourceFormat *format_out);

/*
 * Boolean adapter for SpinWinImageResourceLoadFn. Uses the detailed path API
 * above and returns nonzero only when reading, decoding, and transfer succeed.
 */
/*
 * Direct callback adapter for SpinWinImageResourceLoadFn. context must point
 * to a SpinWinImageResourceFileBackend; path is the registered resource name.
 * Returns nonzero on successful read, decode, and transfer.
 */
int spinwin_image_resource_load_callback(
    SpinWinImageResource *resource,
    const char *path,
    void *context);

#ifdef __cplusplus
}
#endif

#endif
