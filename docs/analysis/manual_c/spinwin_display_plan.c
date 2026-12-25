#include "spinwin_display_plan.h"

#include <stddef.h>

/* DirectDraw constants observed in the supplied SpinWin.exe. */
enum {
    SPINWIN_DDSCL_EXCLUSIVE_FULLSCREEN = 0x11,
    SPINWIN_DDSCL_NORMAL = 0x08,

    SPINWIN_DDSD_CAPS = 0x00000001,
    SPINWIN_DDSD_HEIGHT = 0x00000002,
    SPINWIN_DDSD_WIDTH = 0x00000004,
    SPINWIN_DDSD_BACKBUFFERCOUNT = 0x00000020,

    SPINWIN_DDSCAPS_OFFSCREENPLAIN = 0x00000040,
    SPINWIN_DDSCAPS_PRIMARYSURFACE = 0x00000200,
    SPINWIN_DDSCAPS_FLIP = 0x00000010,
    SPINWIN_DDSCAPS_COMPLEX = 0x00000008
};

int spinwin_choose_display_plan(uint32_t desktop_bits_per_pixel,
                                SpinWinDisplayPlan *plan)
{
    if (plan == NULL) {
        return 0;
    }

    *plan = (SpinWinDisplayPlan){0};

    if (desktop_bits_per_pixel < 15U) {
        plan->path = SPINWIN_DISPLAY_FULLSCREEN_LOW_COLOR;
        plan->cooperative_level_flags = SPINWIN_DDSCL_EXCLUSIVE_FULLSCREEN;
        plan->primary_surface_desc_flags =
            SPINWIN_DDSD_CAPS | SPINWIN_DDSD_BACKBUFFERCOUNT;
        plan->primary_surface_caps = SPINWIN_DDSCAPS_PRIMARYSURFACE |
                                     SPINWIN_DDSCAPS_FLIP |
                                     SPINWIN_DDSCAPS_COMPLEX;
        plan->backbuffer_count = 1U;
        plan->pixel_format_source = SPINWIN_PIXEL_FORMAT_PRIMARY_SURFACE;
        plan->forced_display_bits_per_pixel = 16U;
        return 1;
    }

    plan->path = SPINWIN_DISPLAY_WINDOWED;
    plan->cooperative_level_flags = SPINWIN_DDSCL_NORMAL;
    plan->primary_surface_desc_flags = SPINWIN_DDSD_CAPS;
    plan->primary_surface_caps = SPINWIN_DDSCAPS_PRIMARYSURFACE;

    plan->creates_offscreen_surface = 1;
    plan->offscreen_surface_desc_flags = SPINWIN_DDSD_CAPS |
                                         SPINWIN_DDSD_HEIGHT |
                                         SPINWIN_DDSD_WIDTH;
    plan->offscreen_surface_caps = SPINWIN_DDSCAPS_OFFSCREENPLAIN;

    plan->creates_window_clipper = 1;
    plan->pixel_format_source = SPINWIN_PIXEL_FORMAT_OFFSCREEN_SURFACE;
    return 1;
}

int spinwin_choose_display_toggle(uint32_t desktop_bits_per_pixel,
                                  uint32_t current_mode_flag,
                                  SpinWinDisplayToggleRequest *request)
{
    if (request == NULL || desktop_bits_per_pixel < 15U) {
        return 0;
    }

    if (current_mode_flag != 0U) {
        request->new_mode_flag = 0U;
        request->new_bits_per_pixel = 24U;
    } else {
        request->new_mode_flag = UINT32_MAX;
        request->new_bits_per_pixel = 16U;
    }

    return 1;
}
