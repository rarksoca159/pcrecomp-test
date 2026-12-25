#ifndef SPINWIN_DISPLAY_PLAN_H
#define SPINWIN_DISPLAY_PLAN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinDisplayPath {
    SPINWIN_DISPLAY_WINDOWED = 0,
    SPINWIN_DISPLAY_FULLSCREEN_LOW_COLOR = 1
} SpinWinDisplayPath;

typedef enum SpinWinPixelFormatSource {
    SPINWIN_PIXEL_FORMAT_OFFSCREEN_SURFACE = 0,
    SPINWIN_PIXEL_FORMAT_PRIMARY_SURFACE = 1
} SpinWinPixelFormatSource;

typedef struct SpinWinDisplayToggleRequest {
    uint32_t new_mode_flag;
    uint32_t new_bits_per_pixel;
} SpinWinDisplayToggleRequest;

typedef struct SpinWinDisplayPlan {
    SpinWinDisplayPath path;
    uint32_t cooperative_level_flags;

    uint32_t primary_surface_desc_flags;
    uint32_t primary_surface_caps;
    uint32_t backbuffer_count;

    int creates_offscreen_surface;
    uint32_t offscreen_surface_desc_flags;
    uint32_t offscreen_surface_caps;

    int creates_window_clipper;
    SpinWinPixelFormatSource pixel_format_source;
    uint32_t forced_display_bits_per_pixel;
} SpinWinDisplayPlan;

/*
 * Reconstructs the branch decision in sub_0040D750.
 * desktop_bits_per_pixel is GetDeviceCaps(GetDC(NULL), BITSPIXEL).
 * Returns 1 on success and 0 when plan is NULL.
 */
int spinwin_choose_display_plan(uint32_t desktop_bits_per_pixel,
                                SpinWinDisplayPlan *plan);

/*
 * Reconstructs the mode-toggle request selected by the game action path.
 * The toggle is suppressed when desktop BITSPIXEL is below 15.
 */
int spinwin_choose_display_toggle(uint32_t desktop_bits_per_pixel,
                                  uint32_t current_mode_flag,
                                  SpinWinDisplayToggleRequest *request);

#ifdef __cplusplus
}
#endif

#endif
