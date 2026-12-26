#ifndef SPINWIN_INFO_PANEL_H
#define SPINWIN_INFO_PANEL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_INFO_PANEL_CALLBACK_ADDRESS UINT32_C(0x004038D0)
#define SPINWIN_INFO_PANEL_CLOSE_START_ADDRESS UINT32_C(0x00403830)
#define SPINWIN_INFO_PANEL_OBJECT_ADDRESS UINT32_C(0x008EAD88)
#define SPINWIN_INFO_PANEL_PROGRESS_OFFSET UINT32_C(0x40)
#define SPINWIN_INFO_PANEL_WIDTH 309
#define SPINWIN_INFO_PANEL_HEIGHT 174
#define SPINWIN_INFO_PANEL_SLIDER_MIN_X 126
#define SPINWIN_INFO_PANEL_SLIDER_WIDTH 155
#define SPINWIN_INFO_PANEL_SLIDER_MAX_VALUE 255
#define SPINWIN_INFO_PANEL_SFX_VALUE_GLOBAL_ADDRESS UINT32_C(0x0041F070)
#define SPINWIN_INFO_PANEL_INTRO_SOUND_GLOBAL_ADDRESS UINT32_C(0x008EA5DC)
#define SPINWIN_INFO_PANEL_CLOSE_SOUND_GLOBAL_ADDRESS UINT32_C(0x008EA5D4)
#define SPINWIN_INFO_PANEL_SLIDER_SOUND_GLOBAL_ADDRESS UINT32_C(0x008EA5E4)
#define SPINWIN_INFO_PANEL_ACCEPT_SOUND_GLOBAL_ADDRESS UINT32_C(0x008EA5B0)
#define SPINWIN_INFO_PANEL_MUSIC_HANDLE_A_GLOBAL_ADDRESS UINT32_C(0x008EAC54)
#define SPINWIN_INFO_PANEL_MUSIC_HANDLE_B_GLOBAL_ADDRESS UINT32_C(0x008EACD4)
#define SPINWIN_INFO_PANEL_BITSPIXEL_CAP_INDEX 12

typedef enum SpinWinInfoPanelControl {
    SPINWIN_INFO_PANEL_CONTROL_CLOSE = 0,
    SPINWIN_INFO_PANEL_CONTROL_SLIDER_A,
    SPINWIN_INFO_PANEL_CONTROL_SLIDER_B,
    SPINWIN_INFO_PANEL_CONTROL_DISPLAY_MODE,
    SPINWIN_INFO_PANEL_CONTROL_ACCEPT,
    SPINWIN_INFO_PANEL_CONTROL_COUNT
} SpinWinInfoPanelControl;

typedef struct SpinWinInfoPanelRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} SpinWinInfoPanelRect;

typedef struct SpinWinInfoPanelInput {
    int32_t object_x;
    int32_t object_y;
    int32_t object_width;
    int32_t object_height;
    int32_t cursor_x;
    int32_t cursor_y;

    uint32_t object_is_current_8ec48c;
    uint32_t input_dispatch_gate_8ec758;
    uint32_t input_state_8ec410;
    uint32_t mouse_state_8ec768;
    /* Boolean result of sub_0040EE60(0x1B), including its global key gates. */
    uint8_t escape_pressed;
    uint32_t object_flag_08;

    int32_t desktop_bits_per_pixel;
    uint32_t display_mode_state_8ed55c;
    int32_t slider_a_state_3c;
    int32_t slider_b_state_38;
    float slider_a_fraction_41f5b4;
    float slider_b_fraction_41f5b8;
} SpinWinInfoPanelInput;

typedef struct SpinWinInfoPanelResult {
    uint8_t valid;
    uint8_t hovered[SPINWIN_INFO_PANEL_CONTROL_COUNT];

    int32_t base_glyph;
    int32_t base_glyph_x;
    int32_t base_glyph_y;
    int32_t close_glyph;
    int32_t close_glyph_x;
    int32_t close_glyph_y;
    uint8_t draw_display_mode_glyph_48;
    int32_t display_mode_glyph_x;
    int32_t display_mode_glyph_y;
    uint8_t draw_accept_glyph_4e;
    int32_t accept_glyph_x;
    int32_t accept_glyph_y;
    uint8_t draw_slider_marker_a;
    uint8_t draw_slider_marker_b;
    int32_t slider_marker_a_x;
    int32_t slider_marker_a_y;
    int32_t slider_marker_b_x;
    int32_t slider_marker_b_y;

    int32_t next_slider_a_state_3c;
    int32_t next_slider_b_state_38;
    uint8_t writes_slider_a_fraction_41f5b4;
    float next_slider_a_fraction_41f5b4;
    uint8_t writes_slider_b_fraction_41f5b8;
    float next_slider_b_fraction_41f5b8;
    uint8_t writes_sfx_master_volume_global_41f070;
    uint8_t plays_slider_a_sound_8ea5e4;
    uint8_t calls_fmod_sfx_master_volume;
    uint8_t calls_fmod_volume_for_both_music_handles;
    int32_t sfx_master_volume_0_to_255;
    int32_t music_volume_0_to_255;

    uint8_t requests_display_mode_toggle_40f520;
    int32_t display_mode_argument_1;
    int32_t display_mode_argument_2;

    uint8_t plays_accept_sound_8ea5b0;
    uint8_t requests_fade_close_403830;
    uint8_t plays_intro_sound_8ea5dc;
    uint8_t writes_progress_40_zero;
} SpinWinInfoPanelResult;

/*
 * The five object-relative hit regions used by sub_004038D0.
 * Coordinates are relative to the object's +0x10/+0x14 origin. The
 * hit-test uses half-open rectangles: left/top included, right/bottom
 * excluded. Hit tests are disabled unless this object equals 0x008EC48C.
 */
SpinWinInfoPanelRect spinwin_info_panel_control_rect(
    SpinWinInfoPanelControl control);

int32_t spinwin_info_panel_hit_test(
    int32_t object_x,
    int32_t object_y,
    int32_t cursor_x,
    int32_t cursor_y,
    SpinWinInfoPanelControl control,
    uint32_t object_is_current);

/*
 * Reconstructs the draw and input/state requests of sub_004038D0 without
 * issuing graphics/audio calls, changing guest globals, or switching
 * display modes. Glyph coordinates use the object's +0x10/+0x14 origin
 * minus one pixel, then the exact constant offsets passed to sub_00413120.
 * Slider A requests FSOUND_SetSFXMasterVolume; slider B
 * requests FSOUND_SetVolume for both stored music handles. Values are
 * 0..255. Playback requests use FSOUND_PlaySound(-1, sample), not frees.
 */
SpinWinInfoPanelResult spinwin_info_panel_callback_step(
    const SpinWinInfoPanelInput *input);

#ifdef __cplusplus
}
#endif

#endif
