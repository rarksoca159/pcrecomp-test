#include "spinwin_win32_file_backend.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static uint32_t get_last_error(SpinWinWin32FileBackend *backend)
{
    return backend->api.get_last_error(backend->api.context);
}

static int set_file_position(
    SpinWinWin32FileBackend *backend,
    uint32_t handle,
    int32_t distance_low,
    int32_t *distance_high,
    uint32_t method,
    uint32_t *position_low_out,
    int32_t *position_high_out)
{
    uint32_t low;
    uint32_t error;

    /* SetFilePointer may legitimately return 0xFFFFFFFF; clear stale error. */
    backend->api.set_last_error(backend->api.context,
                                SPINWIN_WIN32_ERROR_SUCCESS);
    low = backend->api.set_file_pointer(
        backend->api.context, handle, distance_low, distance_high, method);

    if (low == SPINWIN_WIN32_INVALID_SET_FILE_POINTER) {
        error = get_last_error(backend);
        if (error != SPINWIN_WIN32_ERROR_SUCCESS) {
            backend->last_outcome.last_error = error;
            return 0;
        }
    }

    if (position_low_out != NULL) {
        *position_low_out = low;
    }
    if (position_high_out != NULL && distance_high != NULL) {
        *position_high_out = *distance_high;
    }
    return 1;
}

static int close_file(SpinWinWin32FileBackend *backend, uint32_t handle)
{
    uint32_t success;

    backend->last_outcome.close_attempted = 1;
    success = backend->api.close_handle(backend->api.context, handle);
    backend->last_outcome.close_succeeded = success != 0U;

    if (success == 0U) {
        backend->last_outcome.last_error = get_last_error(backend);
        return 0;
    }
    return 1;
}

SpinWinWin32FileResult spinwin_win32_file_backend_init(
    SpinWinWin32FileBackend *backend,
    const SpinWinWin32FileApi *api,
    const SpinWinWin32FileOpenOptions *open_options)
{
    if (backend == NULL || api == NULL || open_options == NULL ||
        api->create_file_a == NULL || api->set_file_pointer == NULL ||
        api->read_file == NULL || api->close_handle == NULL ||
        api->get_last_error == NULL || api->set_last_error == NULL) {
        return SPINWIN_WIN32_FILE_INVALID_ARGUMENT;
    }

    memset(backend, 0, sizeof(*backend));
    backend->api = *api;
    backend->open_options = *open_options;
    backend->last_outcome.file_handle = SPINWIN_WIN32_INVALID_HANDLE;
    return SPINWIN_WIN32_FILE_OK;
}

SpinWinWin32FileOpenOptions spinwin_win32_file_open_options_for_read(void)
{
    SpinWinWin32FileOpenOptions options;

    options.desired_access = SPINWIN_WIN32_GENERIC_READ;
    options.share_mode = SPINWIN_WIN32_FILE_SHARE_READ |
                         SPINWIN_WIN32_FILE_SHARE_WRITE;
    options.creation_disposition = SPINWIN_WIN32_OPEN_EXISTING;
    options.flags_and_attributes = SPINWIN_WIN32_FILE_ATTRIBUTE_NORMAL;
    options.inherit_handle = 0U;
    options.template_file = 0U;
    return options;
}

int spinwin_win32_file_read_all(
    void *context,
    const char *path,
    uint8_t **file_data,
    size_t *file_size)
{
    SpinWinWin32FileBackend *backend =
        (SpinWinWin32FileBackend *)context;
    SpinWinWin32SecurityAttributes security_attributes;
    uint8_t *buffer = NULL;
    uint32_t handle;
    uint32_t size_low = 0U;
    int32_t size_high = 0;
    uint64_t expected_size;
    size_t total_read = 0U;
    int success = 0;
    int close_success;

    if (file_data != NULL) {
        *file_data = NULL;
    }
    if (file_size != NULL) {
        *file_size = 0U;
    }
    if (backend == NULL || path == NULL || file_data == NULL ||
        file_size == NULL) {
        return 0;
    }

    memset(&backend->last_outcome, 0, sizeof(backend->last_outcome));
    backend->last_outcome.file_handle = SPINWIN_WIN32_INVALID_HANDLE;

    security_attributes.length = 12U;
    security_attributes.security_descriptor = NULL;
    security_attributes.inherit_handle =
        backend->open_options.inherit_handle != 0U;

    handle = backend->api.create_file_a(
        backend->api.context,
        path,
        backend->open_options.desired_access,
        backend->open_options.share_mode,
        &security_attributes,
        backend->open_options.creation_disposition,
        backend->open_options.flags_and_attributes,
        backend->open_options.template_file);

    if (handle == SPINWIN_WIN32_INVALID_HANDLE) {
        backend->last_outcome.result = SPINWIN_WIN32_FILE_OPEN_FAILED;
        backend->last_outcome.last_error = get_last_error(backend);
        return 0;
    }

    backend->last_outcome.file_handle = handle;

    if (!set_file_position(backend, handle, 0, &size_high,
                           SPINWIN_WIN32_FILE_END,
                           &size_low, &size_high)) {
        backend->last_outcome.result = SPINWIN_WIN32_FILE_SIZE_QUERY_FAILED;
        goto cleanup;
    }

    expected_size = ((uint64_t)(uint32_t)size_high << 32U) |
                    (uint64_t)size_low;
    backend->last_outcome.expected_file_size = expected_size;

    if (expected_size > (uint64_t)SIZE_MAX) {
        backend->last_outcome.result = SPINWIN_WIN32_FILE_TOO_LARGE;
        goto cleanup;
    }

    buffer = (uint8_t *)malloc(expected_size == 0U
                                   ? 1U
                                   : (size_t)expected_size);
    if (buffer == NULL) {
        backend->last_outcome.result = SPINWIN_WIN32_FILE_OUT_OF_MEMORY;
        goto cleanup;
    }

    size_high = 0;
    if (!set_file_position(backend, handle, 0, &size_high,
                           SPINWIN_WIN32_FILE_BEGIN, NULL, NULL)) {
        backend->last_outcome.result = SPINWIN_WIN32_FILE_SEEK_FAILED;
        goto cleanup;
    }

    while ((uint64_t)total_read < expected_size) {
        const uint64_t remaining = expected_size - (uint64_t)total_read;
        const uint32_t request = remaining > SPINWIN_WIN32_READ_CHUNK_MAX
                                     ? SPINWIN_WIN32_READ_CHUNK_MAX
                                     : (uint32_t)remaining;
        uint32_t bytes_read = 0U;
        uint32_t read_ok = backend->api.read_file(
            backend->api.context, handle, buffer + total_read, request,
            &bytes_read, NULL);

        ++backend->last_outcome.read_calls;
        if (read_ok == 0U) {
            backend->last_outcome.last_error = get_last_error(backend);
            backend->last_outcome.result = SPINWIN_WIN32_FILE_READ_FAILED;
            goto cleanup;
        }

        if (bytes_read > request) {
            backend->last_outcome.result = SPINWIN_WIN32_FILE_READ_FAILED;
            goto cleanup;
        }
        if (bytes_read == 0U) {
            /* A successful zero-byte read is EOF (e.g. file shortened). */
            break;
        }

        total_read += (size_t)bytes_read;
    }

    backend->last_outcome.bytes_read = total_read;
    *file_data = buffer;
    *file_size = total_read;
    buffer = NULL;
    success = 1;
    backend->last_outcome.result = SPINWIN_WIN32_FILE_OK;

cleanup:
    close_success = close_file(backend, handle);
    if (!close_success && success) {
        /* The caller still receives the allocation for its release callback. */
        backend->last_outcome.result = SPINWIN_WIN32_FILE_CLOSE_FAILED;
        success = 0;
    }
    free(buffer);
    return success;
}

void spinwin_win32_file_release_all(void *context, uint8_t *file_data)
{
    (void)context;
    free(file_data);
}

SpinWinImageResourceDispatchResult spinwin_win32_file_backend_bind(
    SpinWinWin32FileBackend *backend,
    SpinWinImageResourceFileBackend *file_backend)
{
    if (backend == NULL || file_backend == NULL ||
        backend->api.create_file_a == NULL ||
        backend->api.set_file_pointer == NULL ||
        backend->api.read_file == NULL ||
        backend->api.close_handle == NULL ||
        backend->api.get_last_error == NULL ||
        backend->api.set_last_error == NULL) {
        return SPINWIN_IMAGE_RESOURCE_DISPATCH_INVALID_ARGUMENT;
    }

    file_backend->read_file = spinwin_win32_file_read_all;
    file_backend->release_file = spinwin_win32_file_release_all;
    file_backend->context = backend;
    return SPINWIN_IMAGE_RESOURCE_DISPATCH_OK;
}
