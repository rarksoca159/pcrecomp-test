#include "spinwin_image_resource_dispatch.h"

#include "spinwin_gfx_image.h"
#include "spinwin_image_loader.h"
#include "spinwin_image_resource_loaders.h"
#include "spinwin_bmp.h"
#include "spinwin_ilbm.h"

#include <string.h>

typedef struct SpinWinDispatchContext {
    const uint8_t *file_data;
    size_t file_size;
    SpinWinImageResourceFormat selected_format;
    SpinWinImageResourceDispatchResult result;
} SpinWinDispatchContext;

static int probe_bmp(void *context, const void *file_argument)
{
    const SpinWinDispatchContext *dispatch =
        (const SpinWinDispatchContext *)context;

    (void)file_argument;
    return spinwin_probe_bmp24(dispatch->file_data, dispatch->file_size);
}

static int probe_ilbm(void *context, const void *file_argument)
{
    const SpinWinDispatchContext *dispatch =
        (const SpinWinDispatchContext *)context;

    (void)file_argument;
    return spinwin_probe_ilbm(dispatch->file_data, dispatch->file_size);
}

static int probe_gfx(void *context, const void *file_argument)
{
    const SpinWinDispatchContext *dispatch =
        (const SpinWinDispatchContext *)context;

    (void)file_argument;
    return spinwin_probe_gfx(dispatch->file_data, dispatch->file_size);
}

static uint32_t load_bmp(void *context,
                         const void *file_argument,
                         uintptr_t load_argument)
{
    SpinWinDispatchContext *dispatch = (SpinWinDispatchContext *)context;
    SpinWinBitmap bitmap = {0};
    SpinWinImageResource *resource = (SpinWinImageResource *)load_argument;
    SpinWinBmpResult decode_result;
    SpinWinImageResourceResult transfer_result;

    (void)file_argument;
    dispatch->selected_format = SPINWIN_IMAGE_RESOURCE_FORMAT_BMP24;
    decode_result = spinwin_load_bmp24(
        dispatch->file_data, dispatch->file_size, &bitmap);
    if (decode_result != SPINWIN_BMP_OK) {
        dispatch->result = SPINWIN_IMAGE_RESOURCE_DISPATCH_DECODE_FAILED;
        spinwin_bitmap_destroy(&bitmap);
        return 0U;
    }

    transfer_result = spinwin_image_resource_take_bmp(resource, &bitmap);
    spinwin_bitmap_destroy(&bitmap);
    if (transfer_result != SPINWIN_IMAGE_RESOURCE_OK) {
        dispatch->result =
            SPINWIN_IMAGE_RESOURCE_DISPATCH_RESOURCE_REJECTED;
        return 0U;
    }

    dispatch->result = SPINWIN_IMAGE_RESOURCE_DISPATCH_OK;
    return 1U;
}

static uint32_t load_ilbm(void *context,
                          const void *file_argument,
                          uintptr_t load_argument)
{
    SpinWinDispatchContext *dispatch = (SpinWinDispatchContext *)context;
    SpinWinIlbmBitmap bitmap = {0};
    SpinWinImageResource *resource = (SpinWinImageResource *)load_argument;
    SpinWinIlbmResult decode_result;
    SpinWinImageResourceResult transfer_result;

    (void)file_argument;
    dispatch->selected_format = SPINWIN_IMAGE_RESOURCE_FORMAT_ILBM;
    decode_result = spinwin_load_ilbm(
        dispatch->file_data, dispatch->file_size, &bitmap);
    if (decode_result != SPINWIN_ILBM_OK) {
        dispatch->result = SPINWIN_IMAGE_RESOURCE_DISPATCH_DECODE_FAILED;
        spinwin_ilbm_destroy(&bitmap);
        return 0U;
    }

    transfer_result = spinwin_image_resource_take_ilbm(resource, &bitmap);
    spinwin_ilbm_destroy(&bitmap);
    if (transfer_result != SPINWIN_IMAGE_RESOURCE_OK) {
        dispatch->result =
            SPINWIN_IMAGE_RESOURCE_DISPATCH_RESOURCE_REJECTED;
        return 0U;
    }

    dispatch->result = SPINWIN_IMAGE_RESOURCE_DISPATCH_OK;
    return 1U;
}

static uint32_t load_gfx(void *context,
                         const void *file_argument,
                         uintptr_t load_argument)
{
    SpinWinDispatchContext *dispatch = (SpinWinDispatchContext *)context;
    SpinWinGfxLoadedImage image = {0};
    SpinWinImageResource *resource = (SpinWinImageResource *)load_argument;
    SpinWinGfxResult decode_result;
    SpinWinImageResourceResult transfer_result;

    (void)file_argument;
    dispatch->selected_format = SPINWIN_IMAGE_RESOURCE_FORMAT_GFX;
    decode_result = spinwin_load_gfx_image(
        dispatch->file_data, dispatch->file_size, &image);
    if (decode_result != SPINWIN_GFX_OK) {
        dispatch->result = SPINWIN_IMAGE_RESOURCE_DISPATCH_DECODE_FAILED;
        spinwin_gfx_loaded_image_destroy(&image);
        return 0U;
    }

    transfer_result = spinwin_image_resource_take_gfx(resource, &image);
    spinwin_gfx_loaded_image_destroy(&image);
    if (transfer_result != SPINWIN_IMAGE_RESOURCE_OK) {
        dispatch->result =
            SPINWIN_IMAGE_RESOURCE_DISPATCH_RESOURCE_REJECTED;
        return 0U;
    }

    dispatch->result = SPINWIN_IMAGE_RESOURCE_DISPATCH_OK;
    return 1U;
}

static void report_no_matching_format(void *context,
                                      const void *file_argument)
{
    SpinWinDispatchContext *dispatch = (SpinWinDispatchContext *)context;

    (void)file_argument;
    dispatch->result = SPINWIN_IMAGE_RESOURCE_DISPATCH_NOT_SUPPORTED;
}

static void no_op_cleanup(void *context)
{
    (void)context;
}

SpinWinImageResourceDispatchResult spinwin_load_image_resource_data(
    SpinWinImageResource *resource,
    const uint8_t *file_data,
    size_t file_size,
    SpinWinImageResourceFormat *format_out)
{
    SpinWinDispatchContext dispatch = {0};
    SpinWinImageLoaderBackend backend = {0};

    if (format_out != NULL) {
        *format_out = SPINWIN_IMAGE_RESOURCE_FORMAT_UNKNOWN;
    }
    if (resource == NULL || file_data == NULL) {
        return SPINWIN_IMAGE_RESOURCE_DISPATCH_INVALID_ARGUMENT;
    }

    dispatch.file_data = file_data;
    dispatch.file_size = file_size;
    dispatch.result = SPINWIN_IMAGE_RESOURCE_DISPATCH_NOT_SUPPORTED;

    backend.probe_bmp = probe_bmp;
    backend.load_bmp = load_bmp;
    backend.probe_ilbm = probe_ilbm;
    backend.load_ilbm = load_ilbm;
    backend.probe_gfx = probe_gfx;
    backend.load_gfx = load_gfx;
    backend.report_failure = report_no_matching_format;
    backend.fatal_cleanup = no_op_cleanup;
    backend.context = &dispatch;

    (void)spinwin_dispatch_image_loader(
        &dispatch, (uintptr_t)resource, &backend);

    if (format_out != NULL) {
        *format_out = dispatch.selected_format;
    }
    return dispatch.result;
}

SpinWinImageResourceDispatchResult spinwin_load_image_resource_path(
    SpinWinImageResource *resource,
    const char *path,
    const SpinWinImageResourceFileBackend *backend,
    SpinWinImageResourceFormat *format_out)
{
    uint8_t *file_data = NULL;
    size_t file_size = 0U;
    int read_succeeded;
    SpinWinImageResourceDispatchResult result;

    if (format_out != NULL) {
        *format_out = SPINWIN_IMAGE_RESOURCE_FORMAT_UNKNOWN;
    }
    if (resource == NULL || path == NULL || backend == NULL ||
        backend->read_file == NULL || backend->release_file == NULL) {
        return SPINWIN_IMAGE_RESOURCE_DISPATCH_INVALID_ARGUMENT;
    }

    read_succeeded = backend->read_file(backend->context, path, &file_data,
                                        &file_size);
    if (read_succeeded == 0 || file_data == NULL) {
        if (file_data != NULL) {
            backend->release_file(backend->context, file_data);
        }
        return SPINWIN_IMAGE_RESOURCE_DISPATCH_FILE_READ_FAILED;
    }

    result = spinwin_load_image_resource_data(
        resource, file_data, file_size, format_out);
    backend->release_file(backend->context, file_data);
    return result;
}

int spinwin_image_resource_load_callback(
    SpinWinImageResource *resource,
    const char *path,
    void *context)
{
    const SpinWinImageResourceFileBackend *backend =
        (const SpinWinImageResourceFileBackend *)context;

    return spinwin_load_image_resource_path(resource, path, backend, NULL) ==
           SPINWIN_IMAGE_RESOURCE_DISPATCH_OK;
}
