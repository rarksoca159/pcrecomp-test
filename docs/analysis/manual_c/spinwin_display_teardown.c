#include "spinwin_display_teardown.h"

static void invoke(
    const SpinWinDisplayTeardownBackend *backend,
    SpinWinDisplayTeardownOperation operation,
    uint32_t guest_interface,
    uint32_t argument,
    size_t *call_count)
{
    backend->call(backend->context, operation, guest_interface, argument);
    ++*call_count;
}

static int valid_arguments(
    SpinWinDisplayTeardownState *state,
    const SpinWinDisplayTeardownBackend *backend,
    size_t *call_count)
{
    if (call_count != NULL) {
        *call_count = 0U;
    }
    return state != NULL && backend != NULL && backend->call != NULL;
}

SpinWinDisplayTeardownResult spinwin_teardown_display_mode(
    SpinWinDisplayTeardownState *state,
    const SpinWinDisplayTeardownBackend *backend,
    size_t *call_count)
{
    size_t local_count = 0U;

    if (!valid_arguments(state, backend, call_count)) {
        return SPINWIN_DISPLAY_TEARDOWN_INVALID_ARGUMENT;
    }

    if (state->directdraw_8ecba0 == 0U) {
        return SPINWIN_DISPLAY_TEARDOWN_OK;
    }

    invoke(backend, SPINWIN_DISPLAY_RESTORE_MODE,
           state->directdraw_8ecba0, 0U, &local_count);

    if (state->surface_8ecf18 != 0U) {
        invoke(backend, SPINWIN_DISPLAY_RELEASE_SURFACE,
               state->surface_8ecf18, 0U, &local_count);
        state->surface_8ecf18 = 0U;
        state->surface_8ece80 = 0U;
    }

    invoke(backend, SPINWIN_DISPLAY_RELEASE_DIRECTDRAW,
           state->directdraw_8ecba0, 0U, &local_count);
    state->directdraw_8ecba0 = 0U;

    if (call_count != NULL) {
        *call_count = local_count;
    }
    return SPINWIN_DISPLAY_TEARDOWN_OK;
}

SpinWinDisplayTeardownResult spinwin_shutdown_directdraw(
    SpinWinDisplayTeardownState *state,
    const SpinWinDisplayTeardownBackend *backend,
    size_t *call_count)
{
    size_t local_count = 0U;

    if (!valid_arguments(state, backend, call_count)) {
        return SPINWIN_DISPLAY_TEARDOWN_INVALID_ARGUMENT;
    }

    if (state->directdraw_8ecba0 == 0U) {
        return SPINWIN_DISPLAY_TEARDOWN_OK;
    }

    if (state->surface_8ece80 != 0U) {
        invoke(backend, SPINWIN_DISPLAY_RELEASE_SURFACE,
               state->surface_8ece80, 0U, &local_count);
        state->surface_8ece80 = 0U;
    }

    if (state->surface_8ecf18 != 0U) {
        invoke(backend, SPINWIN_DISPLAY_SET_CLIPPER,
               state->surface_8ecf18, 0U, &local_count);
        state->clipper_8ecb90 = 0U;

        invoke(backend, SPINWIN_DISPLAY_RELEASE_SURFACE,
               state->surface_8ecf18, 0U, &local_count);
        state->surface_8ecf18 = 0U;
    }

    invoke(backend, SPINWIN_DISPLAY_RELEASE_DIRECTDRAW,
           state->directdraw_8ecba0, 0U, &local_count);
    state->directdraw_8ecba0 = 0U;

    if (call_count != NULL) {
        *call_count = local_count;
    }
    return SPINWIN_DISPLAY_TEARDOWN_OK;
}
