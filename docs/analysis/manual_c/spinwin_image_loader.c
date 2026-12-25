#include "spinwin_image_loader.h"

#include <stddef.h>

uint32_t spinwin_dispatch_image_loader(
    const void *file_argument,
    uintptr_t load_argument,
    const SpinWinImageLoaderBackend *backend)
{
    if (backend == NULL || backend->probe_bmp == NULL ||
        backend->load_bmp == NULL || backend->probe_ilbm == NULL ||
        backend->load_ilbm == NULL || backend->probe_gfx == NULL ||
        backend->load_gfx == NULL || backend->report_failure == NULL ||
        backend->fatal_cleanup == NULL) {
        return 0U;
    }

    if (backend->probe_bmp(backend->context, file_argument) != 0) {
        return backend->load_bmp(
            backend->context, file_argument, load_argument);
    }

    if (backend->probe_ilbm(backend->context, file_argument) != 0) {
        return backend->load_ilbm(
            backend->context, file_argument, load_argument);
    }

    if (backend->probe_gfx(backend->context, file_argument) != 0) {
        return backend->load_gfx(
            backend->context, file_argument, load_argument);
    }

    backend->report_failure(backend->context, file_argument);
    backend->fatal_cleanup(backend->context);
    return 0U;
}
