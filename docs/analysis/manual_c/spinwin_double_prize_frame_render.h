#ifndef SPINWIN_DOUBLE_PRIZE_FRAME_RENDER_H
#define SPINWIN_DOUBLE_PRIZE_FRAME_RENDER_H

#include "spinwin_text_metrics.h"
#include "spinwin_double_prize_control.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DOUBLE_PRIZE_RING_GLYPH_COUNT 28U
#define SPINWIN_DOUBLE_PRIZE_RENDER_MAX_GLYPHS 40U
#define SPINWIN_DOUBLE_PRIZE_RENDER_MAX_TEXTS 2U
#define SPINWIN_DOUBLE_PRIZE_RENDER_MAX_CONTROLS 4U
#define SPINWIN_DOUBLE_PRIZE_RENDER_TEXT_CAPACITY 32U

typedef struct SpinWinDoublePrizeGlyphRequest {
    int32_t glyph_index;
    float x;
    float y;
    float size_adjust_x;
    float size_adjust_y;
} SpinWinDoublePrizeGlyphRequest;

typedef enum SpinWinDoublePrizeTextKind {
    SPINWIN_DOUBLE_PRIZE_TEXT_CENTERED = 0,
    SPINWIN_DOUBLE_PRIZE_TEXT_RIGHT_ALIGNED
} SpinWinDoublePrizeTextKind;

typedef struct SpinWinDoublePrizeTextRequest {
    SpinWinDoublePrizeTextKind kind;
    char text[SPINWIN_DOUBLE_PRIZE_RENDER_TEXT_CAPACITY];
    float x;
    float y;
    int32_t character_base;
    int32_t letter_spacing;
    uint32_t measured_width;
} SpinWinDoublePrizeTextRequest;

typedef enum SpinWinDoublePrizeControlAction {
    SPINWIN_DOUBLE_PRIZE_CONTROL_NO_ACTION = 0,
    SPINWIN_DOUBLE_PRIZE_CONTROL_SET_SELECTION_FLAG,
    SPINWIN_DOUBLE_PRIZE_CONTROL_CALL_00403D60,
    SPINWIN_DOUBLE_PRIZE_CONTROL_CALL_00403F30,
    SPINWIN_DOUBLE_PRIZE_CONTROL_SPECIAL_RESULT_PATH
} SpinWinDoublePrizeControlAction;

typedef struct SpinWinDoublePrizeControlResult {
    int32_t left;
    int32_t top;
    int32_t width;
    int32_t height;
    uint8_t hovered;
    uint8_t clicked;
    SpinWinDoublePrizeControlAction action;
} SpinWinDoublePrizeControlResult;

typedef struct SpinWinDoublePrizeFrameRenderInput {
    /* The source surface-record address read from [0x008EA710 + 0x1C]. */
    uint32_t source_surface_record_address;
    int32_t frame_width_8ecba8;
    int32_t frame_height_8ece84;

    int32_t frame_variant_8ea604;
    float header_phase_8ead44;
    int32_t ticker_counter_8ea7b4;

    float ring_phase_8eaf58;
    float ring_phase_origin_8eace8;
    uint32_t ring_glyph_values[SPINWIN_DOUBLE_PRIZE_RING_GLYPH_COUNT];

    uint32_t show_toggle_badge_8eb1c0;
    uint32_t toggle_animation_counter_8ed618;
    int32_t toggle_state_8eacf8;

    uint32_t animation_gate_8eace0;
    int32_t animation_frame_8eaf54;

    /* The 0x0040B6B0 hit helper requires the current input object identity. */
    uint8_t input_object_is_current;
    uint8_t left_click_is_active;
    int32_t input_object_x;
    int32_t input_object_y;
    int32_t cursor_x_8ecb88;
    int32_t cursor_y_8ecb8c;

    uint32_t pending_credit_message_8eac3c;
    int32_t pending_credits_8ead08;
    int32_t wheel_mode_8ea718;
    int32_t status_value_41f5a4;
    int32_t spins_remaining_8ead34;
    uint32_t multiplier_owned_8ea7c0;
    int32_t credit_balance_8eac4c;
    int32_t leaderboard_scores[SPINWIN_DOUBLE_PRIZE_LEADERBOARD_SIZE];
    uint32_t alternate_path_flag_8eae7c;
    uint32_t input_reset_active_8ed564;
    uint32_t input_reset_callback_present_8ecef4;
    uint32_t prices_message_busy_8ea7b0;
    uint8_t info_popup_slot_occupied_8ead8c;
    uint8_t notice_popup_slot_occupied_8eac5c;

    const uint8_t *font_glyph_records;
    size_t font_glyph_count;
} SpinWinDoublePrizeFrameRenderInput;

typedef struct SpinWinDoublePrizeFrameRenderPlan {
    uint32_t source_surface_record_address;
    int32_t source_width;
    int32_t source_height;
    uint8_t blit_background_first;
    uint8_t draw_progress_overlay_last;

    SpinWinDoublePrizeGlyphRequest glyphs[SPINWIN_DOUBLE_PRIZE_RENDER_MAX_GLYPHS];
    size_t glyph_count;
    SpinWinDoublePrizeTextRequest texts[SPINWIN_DOUBLE_PRIZE_RENDER_MAX_TEXTS];
    size_t text_count;
    SpinWinDoublePrizeControlResult controls[SPINWIN_DOUBLE_PRIZE_RENDER_MAX_CONTROLS];
    SpinWinDoublePrizeSpecialResult fourth_control_result;
    SpinWinDoublePrizePopupRequest popup_request;

    int32_t frame_variant_after_render;
    int32_t ticker_counter_after_render;
    int32_t toggle_state_after_render;
    uint8_t release_toggle_resource_00425A14;
    uint8_t selection_flag_8eb1c4_written;
    uint8_t text_measurement_used;
} SpinWinDoublePrizeFrameRenderPlan;

/*
 * Reconstructs the deterministic draw requests in event 2 of sub_004045C0.
 * DirectDraw and font rendering are intentionally represented as requests.
 * The menu click paths are identified by action IDs, not executed here.
 *
 * Coordinates for the controls are relative to the object at +0x10/+0x14;
 * cursor rectangles use the original half-open right/bottom edges.
 */
SpinWinDoublePrizeFrameRenderPlan spinwin_double_prize_frame_render_plan(
    const SpinWinDoublePrizeFrameRenderInput *input);

#ifdef __cplusplus
}
#endif

#endif
