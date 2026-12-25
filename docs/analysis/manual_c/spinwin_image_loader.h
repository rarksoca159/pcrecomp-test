#ifndef SPINWIN_IMAGE_LOADER_H
#define SPINWIN_IMAGE_LOADER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*SpinWinImageProbeFn)(void *context, const void *file_argument);
typedef uint32_t (*SpinWinImageLoadFn)(void *context,
                                       const void *file_argument,
                                       uintptr_t load_argument);
typedef void (*SpinWinImageFailureFn)(void *context,
                                      const void *file_argument);
typedef void (*SpinWinImageCleanupFn)(void *context);

typedef struct SpinWinImageLoaderBackend {
    SpinWinImageProbeFn probe_bmp;
    SpinWinImageLoadFn load_bmp;
    SpinWinImageProbeFn probe_ilbm;
    SpinWinImageLoadFn load_ilbm;
    SpinWinImageProbeFn probe_gfx;
    SpinWinImageLoadFn load_gfx;
    SpinWinImageFailureFn report_failure;
    SpinWinImageCleanupFn fatal_cleanup;
    void *context;
} SpinWinImageLoaderBackend;

/*
 * Reconstructs sub_0040C490.
 *
 * Probe/load order is BMP, ILBM, then GFX. The first nonzero probe selects
 * that loader and its return value is returned immediately (a failed load
 * does not fall through to another format). If every probe rejects the input,
 * report_failure is called, then fatal_cleanup, and zero is returned.
 *
 * The two original 32-bit arguments are kept distinct: file_argument is
 * supplied to every probe and loader, while load_argument is forwarded only
 * to the selected loader. Their higher-level semantic type is deliberately
 * not guessed here.
 */
uint32_t spinwin_dispatch_image_loader(
    const void *file_argument,
    uintptr_t load_argument,
    const SpinWinImageLoaderBackend *backend);

#ifdef __cplusplus
}
#endif

#endif
