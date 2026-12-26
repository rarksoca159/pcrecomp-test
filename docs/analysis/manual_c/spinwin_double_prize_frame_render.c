#include "spinwin_double_prize_frame_render.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SPINWIN_TWO_PI 6.2831854820251465F
#define SPINWIN_RING_STEP 0.0357142873108387F
#define SPINWIN_RING_RADIUS 196.0F
#define SPINWIN_RING_CENTER_X 228.0F
#define SPINWIN_RING_CENTER_Y 253.0F

static void append_glyph(SpinWinDoublePrizeFrameRenderPlan *plan,
                         int32_t glyph_index,
                         float x,
                         float y,
                         float size_adjust_x,
                         float size_adjust_y)
{
    SpinWinDoublePrizeGlyphRequest *request;

    if (plan->glyph_count >= SPINWIN_DOUBLE_PRIZE_RENDER_MAX_GLYPHS) {
        return;
    }

    request = &plan->glyphs[plan->glyph_count++];
    request->glyph_index = glyph_index;
    request->x = x;
    request->y = y;
    request->size_adjust_x = size_adjust_x;
    request->size_adjust_y = size_adjust_y;
}

static void append_text(SpinWinDoublePrizeFrameRenderPlan *plan,
                        const char *format,
                        int32_t value,
                        SpinWinDoublePrizeTextKind kind,
                        float x,
                        float y,
                        int32_t character_base,
                        const SpinWinDoublePrizeFrameRenderInput *input)
{
    SpinWinDoublePrizeTextRequest *request;
    uint32_t width;
    int32_t signed_width;

    if (plan->text_count >= SPINWIN_DOUBLE_PRIZE_RENDER_MAX_TEXTS) {
        return;
    }

    request = &plan->texts[plan->text_count++];
    memset(request, 0, sizeof(*request));
    request->kind = kind;
    (void)snprintf(request->text, sizeof(request->text), format, value);
    request->y = y;
    request->character_base = character_base;
    request->letter_spacing = 0;

    width = spinwin_measure_bitmap_text_width(
        request->text,
        input->font_glyph_records,
        input->font_glyph_count,
        character_base,
        0);
    request->measured_width = width;
    plan->text_measurement_used = 1U;
    memcpy(&signed_width, &width, sizeof(signed_width));

    if (kind == SPINWIN_DOUBLE_PRIZE_TEXT_CENTERED) {
        request->x = x - (float)(signed_width / 2);
    } else {
        request->x = x - (float)signed_width;
    }
}

static int point_in_half_open_rect(int32_t x,
                                   int32_t y,
                                   int32_t left,
                                   int32_t top,
                                   int32_t width,
                                   int32_t height)
{
    const int64_t right = (int64_t)left + (int64_t)width;
    const int64_t bottom = (int64_t)top + (int64_t)height;

    return (int64_t)x >= (int64_t)left && (int64_t)x < right &&
           (int64_t)y >= (int64_t)top && (int64_t)y < bottom;
}

static void set_control(SpinWinDoublePrizeFrameRenderPlan *plan,
                        const SpinWinDoublePrizeFrameRenderInput *input,
                        size_t index,
                        int32_t offset_x,
                        int32_t offset_y,
                        int32_t width,
                        int32_t height,
                        SpinWinDoublePrizeControlAction action)
{
    SpinWinDoublePrizeControlResult *control = &plan->controls[index];

    control->left = input->input_object_x + offset_x;
    control->top = input->input_object_y + offset_y;
    control->width = width;
    control->height = height;
    control->hovered = (uint8_t)(input->input_object_is_current != 0U &&
        point_in_half_open_rect(input->cursor_x_8ecb88,
                                input->cursor_y_8ecb8c,
                                control->left, control->top, width, height));
    control->clicked = (uint8_t)(control->hovered != 0U &&
                                 input->left_click_is_active != 0U);
    control->action = control->clicked != 0U ? action :
                      SPINWIN_DOUBLE_PRIZE_CONTROL_NO_ACTION;
}

SpinWinDoublePrizeFrameRenderPlan spinwin_double_prize_frame_render_plan(
    const SpinWinDoublePrizeFrameRenderInput *input)
{
    SpinWinDoublePrizeFrameRenderPlan plan;
    static const int32_t mode_one_glyphs[4] = {0x39, 0x3A, 0x3B, 0x3C};
    static const int32_t mode_two_glyphs[4] = {0x3D, 0x3E, 0x3F, 0x40};
    static const float frame_x[4] = {52.0F, 327.0F, 52.0F, 52.0F};
    static const float frame_y[4] = {78.0F, 78.0F, 78.0F, 346.0F};
    int32_t i;
    int32_t ticker;
    float angle;

    memset(&plan, 0, sizeof(plan));
    if (input == NULL) {
        return plan;
    }

    plan.source_surface_record_address = input->source_surface_record_address;
    plan.source_width = input->frame_width_8ecba8;
    plan.source_height = input->frame_height_8ece84;
    plan.blit_background_first = 1U;
    plan.draw_progress_overlay_last = 1U;

    plan.frame_variant_after_render = input->frame_variant_8ea604;
    if (input->frame_variant_8ea604 == 1) {
        for (i = 0; i < 4; ++i) {
            append_glyph(&plan, mode_one_glyphs[i], frame_x[i], frame_y[i],
                         0.0F, 0.0F);
        }
    } else if (input->frame_variant_8ea604 == 2) {
        for (i = 0; i < 4; ++i) {
            append_glyph(&plan, mode_two_glyphs[i], frame_x[i], frame_y[i],
                         0.0F, 0.0F);
        }
    } else if (input->frame_variant_8ea604 > 2) {
        plan.frame_variant_after_render = 0;
    }

    append_glyph(&plan, 0x11, input->header_phase_8ead44 + 156.0F,
                 134.0F, 0.0F, 0.0F);

    ticker = input->ticker_counter_8ea7b4;
    if (ticker < 80) {
        append_glyph(&plan, ticker / 50 + 0x35, 216.0F, 5.0F, 0.0F, 0.0F);
    }
    if (ticker > 1000) {
        ticker = 0;
    }
    plan.ticker_counter_after_render = ticker;

    angle = (input->ring_phase_8eaf58 - input->ring_phase_origin_8eace8) *
            SPINWIN_TWO_PI;
    for (i = 0; i < (int32_t)SPINWIN_DOUBLE_PRIZE_RING_GLYPH_COUNT; ++i) {
        const float x = (float)(sin((double)angle) *
                                (double)SPINWIN_RING_RADIUS +
                                (double)SPINWIN_RING_CENTER_X);
        const float y = (float)(cos((double)angle) *
                                (double)SPINWIN_RING_RADIUS +
                                (double)SPINWIN_RING_CENTER_Y);
        const uint32_t glyph_bits = input->ring_glyph_values[i] + UINT32_C(1);

        append_glyph(&plan, (int32_t)glyph_bits, x, y, 0.5F, 0.5F);
        angle += SPINWIN_RING_STEP;
    }

    plan.toggle_state_after_render = input->toggle_state_8eacf8;
    if (input->show_toggle_badge_8eb1c0 == 0U) {
        append_glyph(&plan, 0x2A, 467.0F, 325.0F, 0.0F, 0.0F);
    } else if ((input->toggle_animation_counter_8ed618 & UINT32_C(0x7F)) >
               UINT32_C(0x40)) {
        append_glyph(&plan, 0x2B, 467.0F, 325.0F, 0.0F, 0.0F);
        if (input->toggle_state_8eacf8 == 0) {
            plan.toggle_state_after_render = -1;
            plan.release_toggle_resource_00425A14 = 1U;
        }
    } else if (input->show_toggle_badge_8eb1c0 != 0U) {
        plan.toggle_state_after_render = 0;
    }

    set_control(&plan, input, 0U, 467, 325, 86, 86,
                SPINWIN_DOUBLE_PRIZE_CONTROL_SET_SELECTION_FLAG);
    if (input->show_toggle_badge_8eb1c0 == 0U) {
        plan.controls[0].hovered = 0U;
        plan.controls[0].clicked = 0U;
        plan.controls[0].action = SPINWIN_DOUBLE_PRIZE_CONTROL_NO_ACTION;
    }

    /* The mode marker is drawn after the toggle branch and before menu hits. */
    append_glyph(&plan, input->wheel_mode_8ea718 + 0x30,
                 3.0F, 452.0F, 0.0F, 0.0F);

    set_control(&plan, input, 1U, 560, 330, 59, 20,
                SPINWIN_DOUBLE_PRIZE_CONTROL_CALL_00403D60);
    set_control(&plan, input, 2U, 560, 357, 59, 20,
                SPINWIN_DOUBLE_PRIZE_CONTROL_CALL_00403F30);
    set_control(&plan, input, 3U, 560, 385, 59, 20,
                SPINWIN_DOUBLE_PRIZE_CONTROL_SPECIAL_RESULT_PATH);

    if (plan.controls[1].hovered != 0U) {
        append_glyph(&plan, 0x2C, 560.0F, 330.0F, 0.0F, 0.0F);
    }
    if (plan.controls[2].hovered != 0U) {
        append_glyph(&plan, 0x2D, 560.0F, 357.0F, 0.0F, 0.0F);
    }
    if (plan.controls[3].hovered != 0U) {
        append_glyph(&plan, 0x2E, 560.0F, 385.0F, 0.0F, 0.0F);
    }
    if (plan.controls[1].clicked != 0U) {
        plan.popup_request = spinwin_double_prize_popup_open_request(
            SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL,
            input->info_popup_slot_occupied_8ead8c);
    } else if (plan.controls[2].clicked != 0U) {
        plan.popup_request = spinwin_double_prize_popup_open_request(
            SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL,
            input->notice_popup_slot_occupied_8eac5c);
    }

    if (plan.controls[3].clicked != 0U) {
        SpinWinDoublePrizeSpecialInput special_input;
        memset(&special_input, 0, sizeof(special_input));
        special_input.wheel_mode = input->wheel_mode_8ea718;
        special_input.result_value = input->spins_remaining_8ead34;
        memcpy(special_input.leaderboard_scores, input->leaderboard_scores,
               sizeof(special_input.leaderboard_scores));
        special_input.status_41f5a4 = input->status_value_41f5a4;
        special_input.alternate_path_flag_8eae7c =
            input->alternate_path_flag_8eae7c;
        special_input.input_reset_active_8ed564 =
            input->input_reset_active_8ed564;
        special_input.input_reset_callback_present_8ecef4 =
            input->input_reset_callback_present_8ecef4;
        special_input.prices_message_busy_8ea7b0 =
            input->prices_message_busy_8ea7b0;
        plan.fourth_control_result =
            spinwin_double_prize_resolve_special_control(&special_input);
    }
    if (plan.controls[0].clicked != 0U) {
        plan.selection_flag_8eb1c4_written = 1U;
    }

    if (input->pending_credit_message_8eac3c != 0U) {
        const uint32_t frame_bits = (uint32_t)input->animation_frame_8eaf54;
        const int hide_pending_text =
            input->animation_gate_8eace0 != 0U &&
            input->animation_frame_8eaf54 < 384 &&
            (frame_bits & UINT32_C(0x7F)) > UINT32_C(0x40);

        if (hide_pending_text == 0) {
            append_text(&plan, "%d", input->pending_credits_8ead08,
                        SPINWIN_DOUBLE_PRIZE_TEXT_CENTERED, 230.0F, 363.0F,
                        12, input);
        }
    } else if (input->wheel_mode_8ea718 < 4) {
        append_text(&plan,
                    input->status_value_41f5a4 == 1 ? "%d;" : "%d:",
                    input->status_value_41f5a4,
                    SPINWIN_DOUBLE_PRIZE_TEXT_CENTERED, 228.0F, 363.0F,
                    12, input);
    } else {
        append_text(&plan,
                    input->spins_remaining_8ead34 == 1 ? "%d=" : "%d<",
                    input->spins_remaining_8ead34,
                    SPINWIN_DOUBLE_PRIZE_TEXT_CENTERED, 228.0F, 363.0F,
                    12, input);
    }

    if (input->multiplier_owned_8ea7c0 != 0U) {
        append_glyph(&plan, 0x2F, 214.0F, 390.0F, 0.0F, 0.0F);
    }

    append_text(&plan, "%d", input->credit_balance_8eac4c,
                SPINWIN_DOUBLE_PRIZE_TEXT_RIGHT_ALIGNED, 618.0F, 286.0F,
                2, input);

    return plan;
}
