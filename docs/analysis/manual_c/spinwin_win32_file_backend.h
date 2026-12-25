#ifndef SPINWIN_WIN32_FILE_BACKEND_H
#define SPINWIN_WIN32_FILE_BACKEND_H

#include "spinwin_image_resource_dispatch.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_WIN32_INVALID_HANDLE UINT32_C(0xFFFFFFFF)
#define SPINWIN_WIN32_INVALID_SET_FILE_POINTER UINT32_C(0xFFFFFFFF)
#define SPINWIN_WIN32_ERROR_SUCCESS 0U
#define SPINWIN_WIN32_FILE_BEGIN 0U
#define SPINWIN_WIN32_FILE_END 2U
#define SPINWIN_WIN32_READ_CHUNK_MAX UINT32_C(0x00100000)

/* Exact binary-read mode string used by the original image pipeline. */
#define SPINWIN_WIN32_IMAGE_READ_MODE "rb"

/* CreateFileA constants recovered from the original read-mode path. */
#define SPINWIN_WIN32_GENERIC_READ UINT32_C(0x80000000)
#define SPINWIN_WIN32_FILE_SHARE_READ UINT32_C(0x00000001)
#define SPINWIN_WIN32_FILE_SHARE_WRITE UINT32_C(0x00000002)
#define SPINWIN_WIN32_OPEN_EXISTING UINT32_C(3)
#define SPINWIN_WIN32_FILE_ATTRIBUTE_NORMAL UINT32_C(0x00000080)

/*
 * Host-side semantic view of SECURITY_ATTRIBUTES used by the PE. The guest
 * sets nLength to 12, a null security descriptor, and a mode-derived inherit
 * flag. This structure is passed synchronously to the CreateFileA adapter;
 * it is not a guest-memory overlay.
 */
typedef struct SpinWinWin32SecurityAttributes {
    uint32_t length;
    const void *security_descriptor;
    uint32_t inherit_handle;
} SpinWinWin32SecurityAttributes;

/*
 * Function-pointer surface for the imports used by the original file path:
 * CreateFileA (0x41D050), SetFilePointer (0x41D094), ReadFile (0x41D09C),
 * CloseHandle (0x41D0A4), and GetLastError (0x41D0A8).
 *
 * The adapters receive the caller's context so tests can substitute a fake
 * Win32 environment without Windows headers or a live filesystem.
 */
typedef struct SpinWinWin32FileApi {
    uint32_t (*create_file_a)(
        void *context,
        const char *file_name,
        uint32_t desired_access,
        uint32_t share_mode,
        const SpinWinWin32SecurityAttributes *security_attributes,
        uint32_t creation_disposition,
        uint32_t flags_and_attributes,
        uint32_t template_file);

    uint32_t (*set_file_pointer)(
        void *context,
        uint32_t file_handle,
        int32_t distance_low,
        int32_t *distance_high,
        uint32_t move_method);

    uint32_t (*read_file)(
        void *context,
        uint32_t file_handle,
        uint8_t *buffer,
        uint32_t bytes_to_read,
        uint32_t *bytes_read,
        void *overlapped);

    uint32_t (*close_handle)(void *context, uint32_t handle);
    uint32_t (*get_last_error)(void *context);
    /* Host-side helper; SetLastError is not one of the PE imports listed above. */
    void (*set_last_error)(void *context, uint32_t error_code);
    void *context;
} SpinWinWin32FileApi;

/*
 * Values passed to CreateFileA are explicit because the PE's mode parser has
 * not yet been fully reduced to one default option set for every C mode.
 * Use values recovered from the caller's mode path; this adapter does not
 * silently invent GENERIC_* access, share, or disposition flags.
 */
typedef struct SpinWinWin32FileOpenOptions {
    uint32_t desired_access;
    uint32_t share_mode;
    uint32_t creation_disposition;
    uint32_t flags_and_attributes;
    uint32_t inherit_handle;
    uint32_t template_file;
} SpinWinWin32FileOpenOptions;

typedef enum SpinWinWin32FileResult {
    SPINWIN_WIN32_FILE_OK = 0,
    SPINWIN_WIN32_FILE_INVALID_ARGUMENT = 1,
    SPINWIN_WIN32_FILE_OPEN_FAILED = 2,
    SPINWIN_WIN32_FILE_SIZE_QUERY_FAILED = 3,
    SPINWIN_WIN32_FILE_SEEK_FAILED = 4,
    SPINWIN_WIN32_FILE_TOO_LARGE = 5,
    SPINWIN_WIN32_FILE_OUT_OF_MEMORY = 6,
    SPINWIN_WIN32_FILE_READ_FAILED = 7,
    SPINWIN_WIN32_FILE_CLOSE_FAILED = 8
} SpinWinWin32FileResult;

typedef struct SpinWinWin32FileOutcome {
    SpinWinWin32FileResult result;
    uint32_t last_error;
    uint32_t file_handle;
    uint64_t expected_file_size;
    size_t bytes_read;
    size_t read_calls;
    int close_attempted;
    int close_succeeded;
} SpinWinWin32FileOutcome;

typedef struct SpinWinWin32FileBackend {
    SpinWinWin32FileApi api;
    SpinWinWin32FileOpenOptions open_options;
    SpinWinWin32FileOutcome last_outcome;
} SpinWinWin32FileBackend;

/*
 * Returns the CreateFileA options used by the game's ordinary read-mode
 * image stream: GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
 * OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, and inheritable SECURITY_ATTRIBUTES
 * (length 12, null security descriptor). Other C modes remain explicit.
 */
SpinWinWin32FileOpenOptions spinwin_win32_file_open_options_for_read(void);

/*
 * Initializes the backend. All API callbacks, including the host-side
 * set_last_error helper, are required.
 */
SpinWinWin32FileResult spinwin_win32_file_backend_init(
    SpinWinWin32FileBackend *backend,
    const SpinWinWin32FileApi *api,
    const SpinWinWin32FileOpenOptions *open_options);

/*
 * Reads a complete file using the confirmed Win32 API surface and allocates
 * an owned byte buffer for the existing whole-file image decoders.
 *
 * This is a host adapter, not a byte-for-byte reconstruction of the PE's
 * FILE buffering: the executable opens a buffered stream and reads typed
 * elements incrementally. The adapter queries the file length, rewinds, and
 * reads in bounded blocks so the already-recovered memory decoders can be
 * reused. On a nonzero return, *file_data is owned by the caller.
 */
int spinwin_win32_file_read_all(
    void *context,
    const char *path,
    uint8_t **file_data,
    size_t *file_size);

/* Release callback for SpinWinImageResourceFileBackend. */
void spinwin_win32_file_release_all(void *context, uint8_t *file_data);

/* Fills the callback pair expected by spinwin_image_resource_load_callback. */
SpinWinImageResourceDispatchResult spinwin_win32_file_backend_bind(
    SpinWinWin32FileBackend *backend,
    SpinWinImageResourceFileBackend *file_backend);

#ifdef __cplusplus
}
#endif

#endif
