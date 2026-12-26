#include "spinwin_double_prize_frame_render.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define GLYPH_COUNT 160U

static void put_u32_le(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value & 0xFFU);
    bytes[1] = (uint8_t)((value >> 8U) & 0xFFU);
    bytes[2] = (uint8_t)((value >> 16U) & 0xFFU);
    bytes[3] = (uint8_t)((value >> 24U) & 0xFFU);
}

static void set_width(uint8_t *records, size_t index, uint32_t width)
{
    put_u32_le(records + index * SPINWIN_GLYPH_RECORD_STRIDE +
               SPINWIN_GLYPH_ADVANCE_OFFSET, width);
}

static void init_input(SpinWinDoublePrizeFrameRenderInput *input,
                       uint8_t *font_records)
{
    size_t i;

    memset(input, 0, sizeof(*input));
    input->source_surface_record_address = UINT32_C(0x00ABCDEF);
    input->frame_width_8ecba8 = 640;
    input->frame_height_8ece84 = 480;
    input->frame_variant_8ea604 = 0;
    input->header_phase_8ead44 = 0.25F;
    input->ticker_counter_8ea7b4 = 0;
    input->ring_phase_8eaf58 = 0.0F;
    input->ring_phase_origin_8eace8 = 0.0F;
    for (i = 0; i < SPINWIN_DOUBLE_PRIZE_RING_GLYPH_COUNT; ++i) {
        input->ring_glyph_values[i] = (uint32_t)i;
    }
    input->font_glyph_records = font_records;
    input->font_glyph_count = GLYPH_COUNT;
}

static void test_default_render_plan_and_ring_geometry(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};
    size_t i;
    size_t ring_start;

    init_input(&input, font_records);
    plan = spinwin_double_prize_frame_render_plan(&input);

    assert(plan.blit_background_first == 1U);
    assert(plan.draw_progress_overlay_last == 1U);
    assert(plan.source_surface_record_address == UINT32_C(0x00ABCDEF));
    assert(plan.source_width == 640);
    assert(plan.source_height == 480);
    assert(plan.glyph_count == 32U); /* header + ticker + ring + badge + mode marker */
    assert(plan.glyphs[0].glyph_index == 0x11);
    assert(fabsf(plan.glyphs[0].x - 156.25F) < 0.0001F);
    assert(plan.glyphs[0].y == 134.0F);

    ring_start = 2U;
    for (i = 0; i < SPINWIN_DOUBLE_PRIZE_RING_GLYPH_COUNT; ++i) {
        assert(plan.glyphs[ring_start + i].glyph_index == (int32_t)i + 1);
        assert(fabsf(plan.glyphs[ring_start + i].size_adjust_x - 0.5F) < 0.0001F);
        assert(fabsf(plan.glyphs[ring_start + i].size_adjust_y - 0.5F) < 0.0001F);
    }
    assert(fabsf(plan.glyphs[ring_start].x - 228.0F) < 0.001F);
    assert(fabsf(plan.glyphs[ring_start].y - 449.0F) < 0.001F);
    assert(plan.glyphs[30].glyph_index == 0x2A);
    assert(plan.glyphs[31].glyph_index == 0x30);
    assert(plan.glyphs[31].x == 3.0F && plan.glyphs[31].y == 452.0F);
}

static void test_frame_variant_glyphs_and_reset(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.frame_variant_8ea604 = 1;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.glyph_count >= 34U);
    assert(plan.glyphs[0].glyph_index == 0x39);
    assert(plan.glyphs[1].glyph_index == 0x3A);
    assert(plan.glyphs[2].glyph_index == 0x3B);
    assert(plan.glyphs[3].glyph_index == 0x3C);
    assert(plan.glyphs[0].x == 52.0F && plan.glyphs[0].y == 78.0F);
    assert(plan.glyphs[1].x == 327.0F && plan.glyphs[1].y == 78.0F);

    input.frame_variant_8ea604 = 2;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.glyphs[0].glyph_index == 0x3D);
    assert(plan.glyphs[3].glyph_index == 0x40);

    input.frame_variant_8ea604 = 3;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.frame_variant_after_render == 0);
}

static void test_ticker_threshold_and_reset(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.ticker_counter_8ea7b4 = 75;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.glyphs[1].glyph_index == 54); /* trunc(75 / 50) + 53 */

    input.ticker_counter_8ea7b4 = 80;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.glyphs[1].glyph_index != 54);
    assert(plan.ticker_counter_after_render == 80);

    input.ticker_counter_8ea7b4 = 1001;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.ticker_counter_after_render == 0);
}

static void test_ring_phase_rotation_and_glyph_increment(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.ring_phase_8eaf58 = 0.25F;
    input.ring_phase_origin_8eace8 = 0.0F;
    input.ring_glyph_values[0] = 0x70U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.glyphs[2].glyph_index == 0x71);
    assert(fabsf(plan.glyphs[2].x - 424.0F) < 0.01F);
    assert(fabsf(plan.glyphs[2].y - 253.0F) < 0.01F);
}

static void test_control_hit_regions_are_half_open_and_actions_are_requests(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.input_object_is_current = 1U;
    input.left_click_is_active = 1U;
    input.input_object_x = 10;
    input.input_object_y = 20;
    input.cursor_x_8ecb88 = 570;
    input.cursor_y_8ecb8c = 355;
    plan = spinwin_double_prize_frame_render_plan(&input);

    assert(plan.controls[1].hovered == 1U);
    assert(plan.controls[1].clicked == 1U);
    assert(plan.controls[1].action == SPINWIN_DOUBLE_PRIZE_CONTROL_CALL_00403D60);
    assert(plan.popup_request.kind == SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    assert(plan.popup_request.creation_requested == 1U);
    assert(plan.popup_request.x == 166 && plan.popup_request.y == 153);
    assert(plan.glyphs[32].glyph_index == 0x2C);
    assert(plan.glyphs[32].x == 560.0F && plan.glyphs[32].y == 330.0F);
    assert(plan.controls[2].hovered == 0U);
    assert(plan.controls[0].hovered == 0U);

    input.info_popup_slot_occupied_8ead8c = 1U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.popup_request.kind == SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    assert(plan.popup_request.creation_requested == 0U);

    input.cursor_x_8ecb88 = 629; /* right edge is exclusive */
    input.cursor_y_8ecb8c = 355;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.controls[1].hovered == 0U);

    input.cursor_x_8ecb88 = 570;
    input.cursor_y_8ecb8c = 405;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.controls[3].clicked == 1U);
    assert(plan.controls[3].action ==
           SPINWIN_DOUBLE_PRIZE_CONTROL_SPECIAL_RESULT_PATH);
    assert(plan.fourth_control_result.action ==
           SPINWIN_DOUBLE_PRIZE_SPECIAL_DELETE_ONE_OBJECT);
}

static void test_second_menu_button_requests_title_popup(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.input_object_is_current = 1U;
    input.left_click_is_active = 1U;
    input.input_object_x = 10;
    input.input_object_y = 20;
    input.cursor_x_8ecb88 = 570;
    input.cursor_y_8ecb8c = 385;

    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.controls[2].clicked == 1U);
    assert(plan.controls[2].action == SPINWIN_DOUBLE_PRIZE_CONTROL_CALL_00403F30);
    assert(plan.popup_request.kind == SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL);
    assert(plan.popup_request.creation_requested == 1U);
    assert(plan.popup_request.object_storage_global_address == UINT32_C(0x008EAC58));
    assert(plan.popup_request.callback_entry_address == UINT32_C(0x00403DF0));
    assert(plan.popup_request.x == 166 && plan.popup_request.y == 149);
    assert(plan.popup_request.width == 309 && plan.popup_request.height == 182);

    input.notice_popup_slot_occupied_8eac5c = 1U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.popup_request.creation_requested == 0U);
}

static void test_toggle_control_hit_region_requires_toggle_flag(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.input_object_is_current = 1U;
    input.left_click_is_active = 1U;
    input.input_object_x = 10;
    input.input_object_y = 20;
    input.cursor_x_8ecb88 = 490;
    input.cursor_y_8ecb8c = 360;

    input.show_toggle_badge_8eb1c0 = 0U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.controls[0].hovered == 0U);
    assert(plan.controls[0].clicked == 0U);
    assert(plan.selection_flag_8eb1c4_written == 0U);

    input.show_toggle_badge_8eb1c0 = 1U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.controls[0].hovered == 1U);
    assert(plan.controls[0].clicked == 1U);
    assert(plan.controls[0].action == SPINWIN_DOUBLE_PRIZE_CONTROL_SET_SELECTION_FLAG);
    assert(plan.selection_flag_8eb1c4_written == 1U);
}

static void test_text_branch_selection_and_font_metric_placement(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    /* Base 12: '3' resolves to glyph 63; base 2: '4' resolves to glyph 22. */
    set_width(font_records, (size_t)'3' + 12U - 0x20U, 8U);
    set_width(font_records, (size_t)'4' + 12U - 0x20U, 9U);
    set_width(font_records, (size_t)'4' + 2U - 0x20U, 6U);

    init_input(&input, font_records);
    input.wheel_mode_8ea718 = 1;
    input.status_value_41f5a4 = 3;
    input.credit_balance_8eac4c = 4;
    plan = spinwin_double_prize_frame_render_plan(&input);

    assert(plan.text_count == 2U);
    assert(strcmp(plan.texts[0].text, "3:") == 0);
    assert(plan.texts[0].kind == SPINWIN_DOUBLE_PRIZE_TEXT_CENTERED);
    assert(plan.texts[0].measured_width == 8U);
    assert(plan.texts[0].x == 224.0F);
    assert(strcmp(plan.texts[1].text, "4") == 0);
    assert(plan.texts[1].kind == SPINWIN_DOUBLE_PRIZE_TEXT_RIGHT_ALIGNED);
    assert(plan.texts[1].measured_width == 6U);
    assert(plan.texts[1].x == 612.0F);

    input.pending_credit_message_8eac3c = 1U;
    input.pending_credits_8ead08 = 4;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(strcmp(plan.texts[0].text, "4") == 0);
    assert(plan.texts[0].x == 226.0F);
}

static void test_pending_credit_text_blink_gate(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.pending_credit_message_8eac3c = 1U;
    input.pending_credits_8ead08 = 125;
    input.animation_gate_8eace0 = 1U;
    input.animation_frame_8eaf54 = 65;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.text_count == 1U); /* pending number hidden, balance retained */
    assert(strcmp(plan.texts[0].text, "0") == 0);

    input.animation_frame_8eaf54 = 64;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.text_count == 2U);
    assert(strcmp(plan.texts[0].text, "125") == 0);

    input.animation_frame_8eaf54 = 65;
    input.animation_gate_8eace0 = 0U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.text_count == 2U);

    input.animation_gate_8eace0 = 1U;
    input.animation_frame_8eaf54 = 384;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.text_count == 2U);
}

static void test_multiplier_badge_and_toggle_phase(void)
{
    SpinWinDoublePrizeFrameRenderInput input;
    SpinWinDoublePrizeFrameRenderPlan plan;
    uint8_t font_records[GLYPH_COUNT * SPINWIN_GLYPH_RECORD_STRIDE] = {0U};

    init_input(&input, font_records);
    input.show_toggle_badge_8eb1c0 = 1U;
    input.toggle_animation_counter_8ed618 = 65U;
    input.toggle_state_8eacf8 = 0;
    input.multiplier_owned_8ea7c0 = 1U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.release_toggle_resource_00425A14 == 1U);
    assert(plan.toggle_state_after_render == -1);
    assert(plan.glyphs[30].glyph_index == 0x2B);
    assert(plan.glyphs[32].glyph_index == 0x2F);

    input.toggle_state_8eacf8 = 5;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.toggle_state_after_render == 5); /* nonzero state is untouched */
    assert(plan.release_toggle_resource_00425A14 == 0U);

    input.toggle_animation_counter_8ed618 = 64U;
    plan = spinwin_double_prize_frame_render_plan(&input);
    assert(plan.toggle_state_after_render == 0);
    assert(plan.release_toggle_resource_00425A14 == 0U);
}

int main(void)
{
    test_default_render_plan_and_ring_geometry();
    test_frame_variant_glyphs_and_reset();
    test_ticker_threshold_and_reset();
    test_ring_phase_rotation_and_glyph_increment();
    test_control_hit_regions_are_half_open_and_actions_are_requests();
    test_toggle_control_hit_region_requires_toggle_flag();
    test_second_menu_button_requests_title_popup();
    test_text_branch_selection_and_font_metric_placement();
    test_pending_credit_text_blink_gate();
    test_multiplier_badge_and_toggle_phase();
    puts("SpinWin 2x Prize frame-render tests: PASS");
    return 0;
}
