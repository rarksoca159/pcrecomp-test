#include "spinwin_sprite_draw.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static SpinWinSpriteFrameRecord frame_record(void)
{
    SpinWinSpriteFrameRecord f = {
        11, 17, 43, 61, 7, 13, 32, 44, 0x12345678u, 0x87654321u
    };
    return f;
}
static void test_valid_frame_uses_primary_surface(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 100.0f, 200.0f, 0.0f, 0.0f, 0, 0);
    assert(p.draw_requested && p.frame_index_valid);
    assert(p.primary_surface_available);
    assert(p.destination_x == 107 && p.destination_y == 213);
}
static void test_frame_rectangle_words_forward_unchanged(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0);
    assert(p.draw_requested);
    assert(p.rect_word_00 == 11 && p.rect_word_04 == 17);
    assert(p.rect_word_08 == 43 && p.rect_word_0c == 61);
}
static void test_invalid_frame_indices_are_rejected(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, -1, 0, 0, 0, 0, 0, 0);
    assert(!p.draw_requested && !p.frame_index_valid);
    p = spinwin_sprite_draw_primary_surface_plan(&r, 1, 0, 0, 0, 0, 0, 0);
    assert(!p.draw_requested && !p.frame_index_valid);
}
static void test_missing_resource_or_surface_does_not_draw(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, false, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        NULL, 0, 0, 0, 0, 0, 0, 0);
    assert(!p.draw_requested);
    p = spinwin_sprite_draw_primary_surface_plan(&r, 0, 0, 0, 0, 0, 0, 0);
    assert(p.frame_index_valid && !p.primary_surface_available && !p.draw_requested);
}
static void test_null_frame_table_is_safe_on_host_side(void)
{
    SpinWinSpriteResourceView r = {1, NULL, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 0, 0, 0, 0, 0, 0);
    assert(p.frame_index_valid && p.primary_surface_available && !p.draw_requested);
}
static void test_coordinates_truncate_toward_zero(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 10.9f, -10.9f, 0, 0, 2, -3);
    assert(p.destination_x == 15);
    assert(p.destination_y == 6);
}
static void test_hover_animation_call_coordinates_with_zero_scale(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteFrameRecord frames[68] = {{0}};
    SpinWinSpriteResourceView r = {68, frames, true, false};
    frames[67] = f;
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 67, 200.0f * 0.5f - 196.0f, 295.0f, 0.0f, 0.0f, 0, 0);
    assert(p.draw_requested);
    assert(p.destination_x == -89);
    assert(p.destination_y == 308);
}
static void test_scale_factors_adjust_anchor_with_plus_half_then_truncate(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 100.0f, 200.0f, 0.5f, 0.25f, 0, 0);
    assert(p.draw_requested);
    assert(p.destination_x == 91 && p.destination_y == 202);
}
static void test_global_drawing_origin_is_subtracted(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 100.0f, 200.0f, 0.0f, 0.0f, 20, 30);
    assert(p.destination_x == 87 && p.destination_y == 183);
}
static void test_zero_dimensions_keep_original_offset_math(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    f.width = 0;
    f.height = 0;
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 10.0f, 10.0f, 1.0f, 1.0f, 0, 0);
    assert(p.draw_requested);
}
static void test_invalid_float_inputs_are_handled_safely(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, NAN, 0, 0, 0, 0, 0);
    assert(!p.draw_requested);
    p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 1.0e30f, 0, 0, 0, 0, 0);
    assert(!p.draw_requested);
}
static void test_frame_stride_and_guest_offsets(void)
{
    assert(sizeof(SpinWinSpriteFrameRecord) == 0x28u);
    assert(SPINWIN_SPRITE_COUNT_OFFSET == 0x38u);
    assert(SPINWIN_SPRITE_FRAME_TABLE_OFFSET == 0x40u);
    assert(SPINWIN_SPRITE_PRIMARY_SURFACE_OFFSET == 0x1cu);
    assert(SPINWIN_SPRITE_SECONDARY_SURFACE_OFFSET == 0x34u);
}
static void test_guest_integer_offset_arithmetic_wraps_at_32_bits(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    f.anchor_x = INT32_MAX;
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_primary_surface_plan(
        &r, 0, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0);
    assert(p.draw_requested && p.destination_x == INT32_MIN);
}

static void test_secondary_surface_formula_and_frame_rectangle(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, true};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_plan(
        &r, 0, 100.0f, 200.0f, 0.5f, 0.25f, true, 0, 0, 0);
    assert(p.draw_requested && p.frame_index_valid);
    assert(p.selected_surface == SPINWIN_SPRITE_SURFACE_SECONDARY);
    assert(p.destination_x == 66 && p.destination_y == 202);
    assert(p.rect_word_00 == 11 && p.rect_word_04 == 17);
    assert(p.rect_word_08 == 43 && p.rect_word_0c == 61);
    assert(!p.uses_extended_blit_helper);
}
static void test_secondary_surface_uses_complemented_horizontal_scale(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, false, true};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_plan(
        &r, 0, 100.0f, 200.0f, 0.0f, 0.0f, true, 0, 10, 20);
    assert(p.draw_requested);
    assert(p.selected_surface == SPINWIN_SPRITE_SURFACE_SECONDARY);
    assert(p.destination_x == 41 && p.destination_y == 193);
}
static void test_secondary_surface_flag_falls_back_to_primary_when_absent(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, false};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_plan(
        &r, 0, 100.0f, 200.0f, 0.0f, 0.0f, true, 0, 0, 0);
    assert(p.draw_requested);
    assert(p.selected_surface == SPINWIN_SPRITE_SURFACE_PRIMARY);
    assert(p.destination_x == 107 && p.destination_y == 213);
}
static void test_secondary_request_can_draw_without_primary_surface(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, false, true};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_plan(
        &r, 0, 100.0f, 200.0f, 0.0f, 0.0f, true, 0, 0, 0);
    assert(p.draw_requested && !p.primary_surface_available);
    assert(p.selected_surface == SPINWIN_SPRITE_SURFACE_SECONDARY);
}
static void test_nonzero_blit_flags_select_extended_clipping_helper(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, true};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_plan(
        &r, 0, 100.0f, 200.0f, 0.0f, 0.0f, true, 0x5u, 0, 0);
    assert(p.draw_requested);
    assert(p.blit_flags == 0x5u && p.uses_extended_blit_helper);
}
static void test_nonzero_blit_flags_are_preserved_on_primary_route(void)
{
    SpinWinSpriteFrameRecord f = frame_record();
    SpinWinSpriteResourceView r = {1, &f, true, true};
    SpinWinSpriteDrawPlan p = spinwin_sprite_draw_plan(
        &r, 0, 100.0f, 200.0f, 0.0f, 0.0f, false, 0x2u, 0, 0);
    assert(p.draw_requested);
    assert(p.selected_surface == SPINWIN_SPRITE_SURFACE_PRIMARY);
    assert(p.blit_flags == 0x2u && p.uses_extended_blit_helper);
}

int main(void)
{
    test_valid_frame_uses_primary_surface();
    test_frame_rectangle_words_forward_unchanged();
    test_invalid_frame_indices_are_rejected();
    test_missing_resource_or_surface_does_not_draw();
    test_null_frame_table_is_safe_on_host_side();
    test_coordinates_truncate_toward_zero();
    test_hover_animation_call_coordinates_with_zero_scale();
    test_scale_factors_adjust_anchor_with_plus_half_then_truncate();
    test_global_drawing_origin_is_subtracted();
    test_zero_dimensions_keep_original_offset_math();
    test_invalid_float_inputs_are_handled_safely();
    test_frame_stride_and_guest_offsets();
    test_guest_integer_offset_arithmetic_wraps_at_32_bits();
    test_secondary_surface_formula_and_frame_rectangle();
    test_secondary_surface_uses_complemented_horizontal_scale();
    test_secondary_surface_flag_falls_back_to_primary_when_absent();
    test_secondary_request_can_draw_without_primary_surface();
    test_nonzero_blit_flags_select_extended_clipping_helper();
    test_nonzero_blit_flags_are_preserved_on_primary_route();
    puts("spinwin_sprite_draw: 19 tests passed");
    return 0;
}
