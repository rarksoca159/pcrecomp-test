#ifndef SPINWIN_DISPLAY_TRANSITION_H
#define SPINWIN_DISPLAY_TRANSITION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DISPLAY_TRANSITION_FUNCTION_ADDRESS UINT32_C(0x0040F520)
#define SPINWIN_DISPLAY_MODE_FLAG_GLOBAL_ADDRESS UINT32_C(0x008ED55C)
#define SPINWIN_DISPLAY_BITS_PER_PIXEL_GLOBAL_ADDRESS UINT32_C(0x008ECCB0)
#define SPINWIN_DISPLAY_SAVED_WINDOW_LEFT_ADDRESS UINT32_C(0x00424A0C)
#define SPINWIN_DISPLAY_SAVED_WINDOW_TOP_ADDRESS UINT32_C(0x00424A10)
#define SPINWIN_DISPLAY_FMOD_SELECTOR (-1000)
#define SPINWIN_DISPLAY_FMOD_PAUSE_VALUE (-1)
#define SPINWIN_DISPLAY_FMOD_RESUME_VALUE 0

typedef enum SpinWinDisplayTransitionTeardown {
    SPINWIN_DISPLAY_TRANSITION_TEARDOWN_NONE = 0,
    SPINWIN_DISPLAY_TRANSITION_TEARDOWN_FULLSCREEN,
    SPINWIN_DISPLAY_TRANSITION_TEARDOWN_WINDOWED
} SpinWinDisplayTransitionTeardown;

typedef enum SpinWinDisplayTransitionSetup {
    SPINWIN_DISPLAY_TRANSITION_SETUP_NONE = 0,
    SPINWIN_DISPLAY_TRANSITION_SETUP_FULLSCREEN,
    SPINWIN_DISPLAY_TRANSITION_SETUP_WINDOWED,
    SPINWIN_DISPLAY_TRANSITION_SETUP_LOW_COLOR_FULLSCREEN_FALLBACK
} SpinWinDisplayTransitionSetup;

typedef enum SpinWinDisplayCursorRequest {
    SPINWIN_DISPLAY_CURSOR_UNCHANGED = 0,
    SPINWIN_DISPLAY_CURSOR_HIDE,
    SPINWIN_DISPLAY_CURSOR_SHOW
} SpinWinDisplayCursorRequest;

typedef struct SpinWinDisplayTransitionInput {
    /* Snapshot of the old guest mode flag at 0x008ED55C. */
    uint32_t previous_mode_flag;

    /* The two cdecl arguments passed to sub_0040F520(target_bpp, mode_flag). */
    uint32_t target_bits_per_pixel;
    uint32_t target_mode_flag;

    /* GetDeviceCaps(GetDC(NULL), BITSPIXEL), queried by sub_0040D750. */
    uint32_t desktop_bits_per_pixel;

    /* The first two stack LONGs left by GetWindowRect; its BOOL result is ignored. */
    int32_t window_rect_left;
    int32_t window_rect_top;
} SpinWinDisplayTransitionInput;

typedef struct SpinWinDisplayTransitionPlan {
    uint8_t valid;

    /* _FSOUND_SetPaused@8 runs around the complete mode transition. */
    uint8_t pauses_fmod_before_transition;
    int32_t fmod_selector;
    int32_t fmod_pause_value;
    uint8_t resumes_fmod_after_transition;
    int32_t fmod_resume_value;

    /* Operation flags and snapshots; call ordering is documented below. */
    uint8_t releases_named_object_surface_references_before_teardown;
    SpinWinDisplayTransitionTeardown teardown;
    uint8_t requests_get_window_rect;
    uint8_t writes_saved_window_origin;
    int32_t saved_window_left;
    int32_t saved_window_top;

    uint8_t writes_display_mode_flag;
    uint32_t display_mode_flag_global_address;
    uint32_t new_display_mode_flag;
    uint8_t writes_display_bits_per_pixel;
    uint32_t display_bits_per_pixel_global_address;
    uint32_t new_display_bits_per_pixel;
    uint8_t setup_rewrites_bits_per_pixel_from_offscreen_surface;

    SpinWinDisplayTransitionSetup setup;
    uint32_t effective_display_mode_flag;
    uint8_t setup_overrides_requested_mode_flag;
    uint8_t setup_overrides_requested_bits_per_pixel;
    uint32_t effective_display_bits_per_pixel;
    uint8_t effective_display_bits_per_pixel_known;
    SpinWinDisplayCursorRequest cursor_request;
    uint8_t calls_show_cursor;
    int32_t show_cursor_argument;

    uint8_t performs_post_setup_named_object_cleanup;
    uint8_t resets_keyboard_and_transient_input_state;
} SpinWinDisplayTransitionPlan;

/*
 * Reconstructs the call sequence in sub_0040F520. This function always tears
 * down and recreates a display path, even if the requested mode flag equals
 * the previous flag.
 *
 * A nonzero target mode flag calls sub_0040D3A0 for fullscreen. A zero flag
 * calls sub_0040D750, which has its own desktop BITSPIXEL branch: values below
 * 15 overwrite the mode flag with -1, force 16 bpp, and call sub_0040D3A0.
 * At 15 or above it remains windowed and reloads bpp from the off-screen
 * surface's DDPIXELFORMAT. ShowCursor is compared against the final raw mode
 * flag after this nested setup; entering fullscreen passes FALSE (0), while
 * returning to windowed passes TRUE (-1).
 *
 * The PE pauses FMOD selector -1000 with value -1, calls sub_0040CB80, tears
 * down the old path (sub_0040D700 or GetWindowRect + sub_0040DA70), writes
 * 0x008ECCB0 and 0x008ED55C, creates the requested path, conditionally calls
 * ShowCursor, then calls sub_0040CB50 and sub_0040EED0 before resuming FMOD
 * with value 0.
 *
 * This is an analysis-only plan. It does not call Windows, DirectDraw or FMOD,
 * and does not mutate guest memory.
 */
SpinWinDisplayTransitionPlan spinwin_plan_display_transition(
    const SpinWinDisplayTransitionInput *input);

#ifdef __cplusplus
}
#endif

#endif
