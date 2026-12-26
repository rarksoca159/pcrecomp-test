#include "spinwin_display_teardown.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct TeardownEvent {
    SpinWinDisplayTeardownOperation operation;
    uint32_t guest_interface;
    uint32_t argument;
} TeardownEvent;

typedef struct TeardownTrace {
    TeardownEvent events[8];
    size_t count;
} TeardownTrace;

static void record_call(void *context,
                        SpinWinDisplayTeardownOperation operation,
                        uint32_t guest_interface,
                        uint32_t argument)
{
    TeardownTrace *trace = context;

    if (trace->count < sizeof(trace->events) / sizeof(trace->events[0])) {
        trace->events[trace->count].operation = operation;
        trace->events[trace->count].guest_interface = guest_interface;
        trace->events[trace->count].argument = argument;
    }
    ++trace->count;
}

static int event_is(const TeardownTrace *trace, size_t index,
                    SpinWinDisplayTeardownOperation operation,
                    uint32_t guest_interface, uint32_t argument)
{
    return index < trace->count &&
           trace->events[index].operation == operation &&
           trace->events[index].guest_interface == guest_interface &&
           trace->events[index].argument == argument;
}

static int test_mode_teardown_restores_mode_then_releases_front_and_ddraw(void)
{
    SpinWinDisplayTeardownState state = {
        UINT32_C(0xDDA0), UINT32_C(0xSURF2), UINT32_C(0xSURF1), UINT32_C(0xCLIP)
    };
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    size_t calls = 0U;

    /* Use numeric tokens rather than real COM pointers. */
    state.surface_8ece80 = UINT32_C(0x220);
    state.surface_8ecf18 = UINT32_C(0x110);
    state.clipper_8ecb90 = UINT32_C(0x330);

    CHECK(spinwin_teardown_display_mode(&state, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_OK);
    CHECK(calls == 3U && trace.count == 3U);
    CHECK(event_is(&trace, 0U, SPINWIN_DISPLAY_RESTORE_MODE, 0xDDA0U, 0U));
    CHECK(event_is(&trace, 1U, SPINWIN_DISPLAY_RELEASE_SURFACE, 0x110U, 0U));
    CHECK(event_is(&trace, 2U, SPINWIN_DISPLAY_RELEASE_DIRECTDRAW, 0xDDA0U, 0U));
    CHECK(state.directdraw_8ecba0 == 0U);
    CHECK(state.surface_8ece80 == 0U);
    CHECK(state.surface_8ecf18 == 0U);
    CHECK(state.clipper_8ecb90 == 0x330U);
    return 0;
}

static int test_mode_teardown_leaves_secondary_surface_when_front_is_null(void)
{
    SpinWinDisplayTeardownState state = {
        UINT32_C(0xDDA1), UINT32_C(0x221), 0U, UINT32_C(0x331)
    };
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    size_t calls = 0U;

    CHECK(spinwin_teardown_display_mode(&state, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_OK);
    CHECK(calls == 2U && trace.count == 2U);
    CHECK(event_is(&trace, 0U, SPINWIN_DISPLAY_RESTORE_MODE, 0xDDA1U, 0U));
    CHECK(event_is(&trace, 1U, SPINWIN_DISPLAY_RELEASE_DIRECTDRAW, 0xDDA1U, 0U));
    CHECK(state.surface_8ece80 == 0x221U);
    CHECK(state.surface_8ecf18 == 0U);
    CHECK(state.directdraw_8ecba0 == 0U);
    CHECK(state.clipper_8ecb90 == 0x331U);
    return 0;
}

static int test_mode_teardown_is_noop_without_directdraw(void)
{
    SpinWinDisplayTeardownState state = {
        0U, UINT32_C(0x222), UINT32_C(0x112), UINT32_C(0x332)
    };
    const SpinWinDisplayTeardownState original = state;
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    size_t calls = 99U;

    CHECK(spinwin_teardown_display_mode(&state, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_OK);
    CHECK(calls == 0U && trace.count == 0U);
    CHECK(memcmp(&state, &original, sizeof(state)) == 0);
    return 0;
}

static int test_shutdown_releases_secondary_then_detaches_front_clipper(void)
{
    SpinWinDisplayTeardownState state = {
        UINT32_C(0xDDA2), UINT32_C(0x222), UINT32_C(0x112), UINT32_C(0x332)
    };
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    size_t calls = 0U;

    CHECK(spinwin_shutdown_directdraw(&state, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_OK);
    CHECK(calls == 4U && trace.count == 4U);
    CHECK(event_is(&trace, 0U, SPINWIN_DISPLAY_RELEASE_SURFACE, 0x222U, 0U));
    CHECK(event_is(&trace, 1U, SPINWIN_DISPLAY_SET_CLIPPER, 0x112U, 0U));
    CHECK(event_is(&trace, 2U, SPINWIN_DISPLAY_RELEASE_SURFACE, 0x112U, 0U));
    CHECK(event_is(&trace, 3U, SPINWIN_DISPLAY_RELEASE_DIRECTDRAW, 0xDDA2U, 0U));
    CHECK(state.directdraw_8ecba0 == 0U);
    CHECK(state.surface_8ece80 == 0U);
    CHECK(state.surface_8ecf18 == 0U);
    CHECK(state.clipper_8ecb90 == 0U);
    return 0;
}

static int test_shutdown_releases_secondary_even_when_front_is_null(void)
{
    SpinWinDisplayTeardownState state = {
        UINT32_C(0xDDA3), UINT32_C(0x223), 0U, UINT32_C(0x333)
    };
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    size_t calls = 0U;

    CHECK(spinwin_shutdown_directdraw(&state, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_OK);
    CHECK(calls == 2U && trace.count == 2U);
    CHECK(event_is(&trace, 0U, SPINWIN_DISPLAY_RELEASE_SURFACE, 0x223U, 0U));
    CHECK(event_is(&trace, 1U, SPINWIN_DISPLAY_RELEASE_DIRECTDRAW, 0xDDA3U, 0U));
    CHECK(state.surface_8ece80 == 0U);
    CHECK(state.surface_8ecf18 == 0U);
    CHECK(state.clipper_8ecb90 == 0x333U);
    return 0;
}

static int test_shutdown_detaches_clipper_even_if_clipper_global_is_null(void)
{
    SpinWinDisplayTeardownState state = {
        UINT32_C(0xDDA4), 0U, UINT32_C(0x114), 0U
    };
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    size_t calls = 0U;

    CHECK(spinwin_shutdown_directdraw(&state, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_OK);
    CHECK(calls == 3U && trace.count == 3U);
    CHECK(event_is(&trace, 0U, SPINWIN_DISPLAY_SET_CLIPPER, 0x114U, 0U));
    CHECK(event_is(&trace, 1U, SPINWIN_DISPLAY_RELEASE_SURFACE, 0x114U, 0U));
    CHECK(event_is(&trace, 2U, SPINWIN_DISPLAY_RELEASE_DIRECTDRAW, 0xDDA4U, 0U));
    CHECK(state.clipper_8ecb90 == 0U);
    return 0;
}

static int test_shutdown_is_noop_without_directdraw(void)
{
    SpinWinDisplayTeardownState state = {
        0U, UINT32_C(0x224), UINT32_C(0x115), UINT32_C(0x334)
    };
    const SpinWinDisplayTeardownState original = state;
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    size_t calls = 99U;

    CHECK(spinwin_shutdown_directdraw(&state, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_OK);
    CHECK(calls == 0U && trace.count == 0U);
    CHECK(memcmp(&state, &original, sizeof(state)) == 0);
    return 0;
}

static int test_invalid_arguments_fail_without_mutating_state(void)
{
    SpinWinDisplayTeardownState state = {
        UINT32_C(0xDDA5), UINT32_C(0x225), UINT32_C(0x116), UINT32_C(0x335)
    };
    const SpinWinDisplayTeardownState original = state;
    TeardownTrace trace = {{{0}}, 0U};
    SpinWinDisplayTeardownBackend backend = {record_call, &trace};
    SpinWinDisplayTeardownBackend missing_callback = {NULL, NULL};
    size_t calls = 99U;

    CHECK(spinwin_teardown_display_mode(NULL, &backend, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_INVALID_ARGUMENT);
    CHECK(calls == 0U);
    CHECK(spinwin_shutdown_directdraw(&state, &missing_callback, &calls) ==
          SPINWIN_DISPLAY_TEARDOWN_INVALID_ARGUMENT);
    CHECK(calls == 0U);
    CHECK(memcmp(&state, &original, sizeof(state)) == 0);
    CHECK(trace.count == 0U);
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_mode_teardown_restores_mode_then_releases_front_and_ddraw();
    failures += test_mode_teardown_leaves_secondary_surface_when_front_is_null();
    failures += test_mode_teardown_is_noop_without_directdraw();
    failures += test_shutdown_releases_secondary_then_detaches_front_clipper();
    failures += test_shutdown_releases_secondary_even_when_front_is_null();
    failures += test_shutdown_detaches_clipper_even_if_clipper_global_is_null();
    failures += test_shutdown_is_noop_without_directdraw();
    failures += test_invalid_arguments_fail_without_mutating_state();

    if (failures != 0) {
        return 1;
    }

    puts("spinwin_display_teardown: 8 tests passed");
    return 0;
}
