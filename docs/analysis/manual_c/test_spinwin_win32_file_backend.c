#include "spinwin_win32_file_backend.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct FakeWin32 {
    const uint8_t *file_bytes;
    size_t file_size;
    size_t cursor;
    size_t read_chunk;
    size_t read_calls;
    size_t close_calls;
    size_t create_calls;
    size_t seek_calls;
    uint32_t last_error;
    uint32_t fail_read_on_call;
    uint32_t fail_close;
    uint32_t fail_open;
    uint32_t desired_access;
    uint32_t share_mode;
    uint32_t disposition;
    uint32_t flags;
    uint32_t template_file;
    uint32_t inherit;
    uint32_t security_length;
} FakeWin32;

static uint32_t fake_create_file_a(
    void *context, const char *name, uint32_t access, uint32_t share,
    const SpinWinWin32SecurityAttributes *security, uint32_t disposition,
    uint32_t flags, uint32_t template_file)
{
    FakeWin32 *fake = (FakeWin32 *)context;

    ++fake->create_calls;
    if (strcmp(name, "assets/splash.bmp") != 0) {
        fake->last_error = 2U;
        return SPINWIN_WIN32_INVALID_HANDLE;
    }
    fake->desired_access = access;
    fake->share_mode = share;
    fake->disposition = disposition;
    fake->flags = flags;
    fake->template_file = template_file;
    fake->inherit = security != NULL ? security->inherit_handle : 99U;
    fake->security_length = security != NULL ? security->length : 0U;

    if (fake->fail_open != 0U) {
        fake->last_error = 5U;
        return SPINWIN_WIN32_INVALID_HANDLE;
    }
    fake->cursor = 0U;
    return 0x55U;
}

static uint32_t fake_set_file_pointer(
    void *context, uint32_t handle, int32_t low, int32_t *high, uint32_t method)
{
    FakeWin32 *fake = (FakeWin32 *)context;
    uint64_t position;

    ++fake->seek_calls;
    if (handle != 0x55U || high == NULL || *high != 0) {
        fake->last_error = 87U;
        return SPINWIN_WIN32_INVALID_SET_FILE_POINTER;
    }

    if (method == SPINWIN_WIN32_FILE_END) {
        position = (uint64_t)fake->file_size + (uint64_t)(int64_t)low;
    } else if (method == SPINWIN_WIN32_FILE_BEGIN) {
        position = (uint64_t)(int64_t)low;
    } else {
        fake->last_error = 87U;
        return SPINWIN_WIN32_INVALID_SET_FILE_POINTER;
    }

    if (position > fake->file_size) {
        fake->last_error = 87U;
        return SPINWIN_WIN32_INVALID_SET_FILE_POINTER;
    }

    fake->cursor = (size_t)position;
    *high = 0;
    /* Win32 success need not clear a pre-existing last-error value. */
    return (uint32_t)fake->cursor;
}

static uint32_t fake_read_file(
    void *context, uint32_t handle, uint8_t *buffer,
    uint32_t requested, uint32_t *bytes_read, void *overlapped)
{
    FakeWin32 *fake = (FakeWin32 *)context;
    size_t available;
    size_t amount;

    (void)overlapped;
    ++fake->read_calls;
    if (handle != 0x55U || bytes_read == NULL ||
        fake->read_calls == fake->fail_read_on_call) {
        fake->last_error = 5U;
        return 0U;
    }

    available = fake->cursor < fake->file_size
                    ? fake->file_size - fake->cursor
                    : 0U;
    amount = requested;
    if (amount > available) amount = available;
    if (fake->read_chunk != 0U && amount > fake->read_chunk) {
        amount = fake->read_chunk;
    }

    memcpy(buffer, fake->file_bytes + fake->cursor, amount);
    fake->cursor += amount;
    *bytes_read = (uint32_t)amount;
    fake->last_error = 0U;
    return 1U;
}

static uint32_t fake_close_handle(void *context, uint32_t handle)
{
    FakeWin32 *fake = (FakeWin32 *)context;

    ++fake->close_calls;
    if (handle != 0x55U || fake->fail_close != 0U) {
        fake->last_error = 6U;
        return 0U;
    }
    return 1U;
}

static uint32_t fake_get_last_error(void *context)
{
    return ((FakeWin32 *)context)->last_error;
}

static void fake_set_last_error(void *context, uint32_t error_code)
{
    ((FakeWin32 *)context)->last_error = error_code;
}

static SpinWinWin32FileBackend make_backend(FakeWin32 *fake)
{
    SpinWinWin32FileBackend backend;
    SpinWinWin32FileApi api;
    SpinWinWin32FileOpenOptions options;

    memset(&api, 0, sizeof(api));
    api.create_file_a = fake_create_file_a;
    api.set_file_pointer = fake_set_file_pointer;
    api.read_file = fake_read_file;
    api.close_handle = fake_close_handle;
    api.get_last_error = fake_get_last_error;
    api.set_last_error = fake_set_last_error;
    api.context = fake;

    memset(&options, 0, sizeof(options));
    options.desired_access = 0x80000000U;
    options.share_mode = 3U;
    options.creation_disposition = 3U;
    options.flags_and_attributes = 0x80U;
    options.inherit_handle = 0U;
    options.template_file = 0U;

    (void)spinwin_win32_file_backend_init(&backend, &api, &options);
    return backend;
}

static int test_success_with_partial_reads_and_binding(void)
{
    const uint8_t bytes[] = {1U, 2U, 3U, 4U, 5U, 6U, 7U};
    FakeWin32 fake = {0};
    SpinWinWin32FileBackend backend;
    SpinWinImageResourceFileBackend image_backend;
    uint8_t *file_data = NULL;
    size_t file_size = 0U;

    fake.file_bytes = bytes;
    fake.file_size = sizeof(bytes);
    fake.read_chunk = 2U;
    fake.last_error = 5U; /* Stale last-error must not poison a successful seek. */
    backend = make_backend(&fake);

    CHECK(spinwin_win32_file_backend_bind(&backend, &image_backend) ==
          SPINWIN_IMAGE_RESOURCE_DISPATCH_OK);
    CHECK(image_backend.read_file(image_backend.context, "assets/splash.bmp",
                                  &file_data, &file_size) == 1);
    CHECK(file_size == sizeof(bytes));
    CHECK(memcmp(file_data, bytes, sizeof(bytes)) == 0);
    CHECK(fake.read_calls == 4U);
    CHECK(fake.create_calls == 1U && fake.seek_calls == 2U);
    CHECK(fake.close_calls == 1U);
    CHECK(fake.desired_access == 0x80000000U);
    CHECK(fake.share_mode == 3U && fake.disposition == 3U);
    CHECK(fake.flags == 0x80U && fake.template_file == 0U);
    CHECK(fake.security_length == 12U && fake.inherit == 0U);
    image_backend.release_file(image_backend.context, file_data);
    return 0;
}

static int test_open_failure(void)
{
    FakeWin32 fake = {0};
    SpinWin32FileBackend backend;
    uint8_t *file_data = NULL;
    size_t file_size = 0U;

    fake.fail_open = 1U;
    backend = make_backend(&fake);
    CHECK(spinwin_win32_file_read_all(&backend, "assets/splash.bmp",
                                      &file_data, &file_size) == 0);
    CHECK(file_data == NULL && file_size == 0U);
    CHECK(fake.create_calls == 1U && fake.close_calls == 0U);
    CHECK(backend.last_outcome.result == SPINWIN_WIN32_FILE_OPEN_FAILED);
    CHECK(backend.last_outcome.last_error == 5U);
    return 0;
}

static int test_read_failure_closes_handle(void)
{
    const uint8_t bytes[] = {1U, 2U, 3U, 4U};
    FakeWin32 fake = {0};
    SpinWin32FileBackend backend;
    uint8_t *file_data = NULL;
    size_t file_size = 0U;

    fake.file_bytes = bytes;
    fake.file_size = sizeof(bytes);
    fake.read_chunk = 2U;
    fake.fail_read_on_call = 2U;
    backend = make_backend(&fake);

    CHECK(spinwin_win32_file_read_all(&backend, "assets/splash.bmp",
                                      &file_data, &file_size) == 0);
    CHECK(fake.close_calls == 1U);
    CHECK(backend.last_outcome.result == SPINWIN_WIN32_FILE_READ_FAILED);
    CHECK(backend.last_outcome.last_error == 5U);
    return 0;
}

static int test_short_file_eof_and_close_failure(void)
{
    const uint8_t bytes[] = {9U, 8U, 7U};
    FakeWin32 fake = {0};
    SpinWin32FileBackend backend;
    uint8_t *file_data = NULL;
    size_t file_size = 0U;

    fake.file_bytes = bytes;
    fake.file_size = sizeof(bytes);
    fake.read_chunk = 1U;
    backend = make_backend(&fake);
    CHECK(spinwin_win32_file_read_all(&backend, "assets/splash.bmp",
                                      &file_data, &file_size) == 1);
    CHECK(file_size == sizeof(bytes));
    free(file_data);

    memset(&fake, 0, sizeof(fake));
    fake.file_bytes = bytes;
    fake.file_size = sizeof(bytes);
    fake.fail_close = 1U;
    backend = make_backend(&fake);
    CHECK(spinwin_win32_file_read_all(&backend, "assets/splash.bmp",
                                      &file_data, &file_size) == 0);
    CHECK(file_data != NULL);
    CHECK(backend.last_outcome.result == SPINWIN_WIN32_FILE_CLOSE_FAILED);
    free(file_data);
    return 0;
}

int main(void)
{
    CHECK(test_success_with_partial_reads_and_binding() == 0);
    CHECK(test_open_failure() == 0);
    CHECK(test_read_failure_closes_handle() == 0);
    CHECK(test_short_file_eof_and_close_failure() == 0);
    puts("SpinWin Win32 file-backend tests: PASS");
    return 0;
}
