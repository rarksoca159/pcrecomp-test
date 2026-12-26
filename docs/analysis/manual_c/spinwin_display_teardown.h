#ifndef SPINWIN_DISPLAY_TEARDOWN_H
#define SPINWIN_DISPLAY_TEARDOWN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinDisplayTeardownOperation {
    SPINWIN_DISPLAY_RESTORE_MODE = 0,
    SPINWIN_DISPLAY_SET_CLIPPER = 1,
    SPINWIN_DISPLAY_RELEASE_SURFACE = 2,
    SPINWIN_DISPLAY_RELEASE_DIRECTDRAW = 3
} SpinWinDisplayTeardownOperation;

/*
 * Models the original COM call sites. For SET_CLIPPER, argument is the
 * clipper interface token; the guest passes zero to detach the clipper.
 * The callback intentionally has no HRESULT return because both guest
 * teardown routines ignore these call results.
 */
typedef void (*SpinWinDisplayTeardownCallFn)(
    void *context,
    SpinWinDisplayTeardownOperation operation,
    uint32_t guest_interface,
    uint32_t argument);

typedef struct SpinWinDisplayTeardownState {
    /* Guest DirectDraw object at 0x008ECBA0. */
    uint32_t directdraw_8ecba0;

    /* Display surfaces at 0x008ECE80 and 0x008ECF18. */
    uint32_t surface_8ece80;
    uint32_t surface_8ecf18;

    /* Guest clipper pointer at 0x008ECB90. */
    uint32_t clipper_8ecb90;
} SpinWinDisplayTeardownState;

typedef struct SpinWinDisplayTeardownBackend {
    SpinWinDisplayTeardownCallFn call;
    void *context;
} SpinWinDisplayTeardownBackend;

typedef enum SpinWinDisplayTeardownResult {
    SPINWIN_DISPLAY_TEARDOWN_OK = 0,
    SPINWIN_DISPLAY_TEARDOWN_INVALID_ARGUMENT = 1
} SpinWinDisplayTeardownResult;

/*
 * Reconstructs sub_0040D700.
 * RestoreDisplayMode is called first. If surface_8ecf18 is nonzero, that
 * surface is released and both display-surface globals are cleared. The
 * DirectDraw object is then released and cleared. If surface_8ecf18 is zero,
 * surface_8ece80 is left untouched, matching the guest's conditional block.
 */
SpinWinDisplayTeardownResult spinwin_teardown_display_mode(
    SpinWinDisplayTeardownState *state,
    const SpinWinDisplayTeardownBackend *backend,
    size_t *call_count);

/*
 * Reconstructs sub_0040DA70.
 * If DirectDraw exists, surface_8ece80 is released first. Then, when
 * surface_8ecf18 exists, SetClipper(NULL) is called, the clipper global is
 * cleared, and that surface is released. Finally DirectDraw is released.
 */
SpinWinDisplayTeardownResult spinwin_shutdown_directdraw(
    SpinWinDisplayTeardownState *state,
    const SpinWinDisplayTeardownBackend *backend,
    size_t *call_count);

#ifdef __cplusplus
}
#endif

#endif
