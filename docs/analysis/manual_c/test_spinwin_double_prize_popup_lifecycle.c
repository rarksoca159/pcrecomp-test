#include "spinwin_double_prize_popup_lifecycle.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define OBJECT_A UINT32_C(0x008EAD88)
#define OBJECT_B UINT32_C(0x008EAC58)
#define OBJECT_C UINT32_C(0x008EADD8)
#define OBJECT_D UINT32_C(0x008EA590)
#define OBJECT_E UINT32_C(0x008EAC40)

static SpinWinDoublePrizePopupLifecycleInput make_input(
    SpinWinDoublePrizePopupKind kind)
{
    SpinWinDoublePrizePopupLifecycleInput input;
    memset(&input, 0, sizeof(input));
    input.kind = kind;
    input.object_pointer_nonnull = 1U;
    input.progress_pointer_nonnull = 1U;
    input.object_guest_address = OBJECT_C;
    input.current_progress = 0.0F;
    input.frame_delta_917780 = 1U;
    return input;
}

static SpinWinDoublePrizePopupLifecycleResult step(
    const SpinWinDoublePrizePopupLifecycleInput *input)
{
    return spinwin_double_prize_popup_lifecycle_step(input);
}

static void test_three_popup_types_use_their_observed_progress_offsets(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    result = step(&input);
    assert(result.progress_field_offset == UINT32_C(0x40));

    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL;
    result = step(&input);
    assert(result.progress_field_offset == UINT32_C(0x38));

    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL;
    result = step(&input);
    assert(result.progress_field_offset == UINT32_C(0x38));
}
static void test_opening_progress_increases_by_delta_times_point_zero_two(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.current_progress = 0.25F;
    input.frame_delta_917780 = 4U;
    result = step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_OPENING_ADVANCE);
    assert(result.writes_progress == 1U);
    assert(result.new_progress > 0.3299F &&
           result.new_progress < 0.3301F);
    assert(result.unregisters_object == 0U);
}

static void test_opening_progress_clamps_above_one(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.current_progress = 0.99F;
    input.frame_delta_917780 = 2U;
    result = step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_OPENING_ADVANCE);
    assert(result.new_progress == 1.0F);
    assert(result.unregisters_object == 0U);
}

static void test_close_sentinel_decreases_until_threshold(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.current_progress = -0.01F;
    input.frame_delta_917780 = 1U;
    result = step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_CLOSING_ADVANCE);
    assert(result.new_progress < -0.0299F &&
           result.new_progress > -0.0301F);
    assert(result.unregisters_object == 0U);
}

static void test_exactly_minus_one_does_not_unregister_until_next_step(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.current_progress = -0.98F;
    input.frame_delta_917780 = 1U;
    result = step(&input);
    assert(result.new_progress == -1.0F);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_CLOSING_ADVANCE);
    assert(result.unregisters_object == 0U);

    input.current_progress = result.new_progress;
    result = step(&input);
    assert(result.new_progress == -1.0F);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_UNREGISTERED);
    assert(result.unregisters_object == 1U);
}

static void test_registry_removal_compacts_holes_in_stable_order(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.current_progress = -0.99F;
    input.object_registry[0] = OBJECT_A;
    input.object_registry[1] = OBJECT_B;
    input.object_registry[2] = OBJECT_C;
    input.object_registry[3] = OBJECT_D;
    input.object_registry[4] = OBJECT_E;

    result = step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_UNREGISTERED);
    assert(result.removed_matching_registry_entries == 1U);
    assert(result.registry_output_valid == 1U);
    assert(result.object_registry_after[0] == OBJECT_A);
    assert(result.object_registry_after[1] == OBJECT_B);
    assert(result.object_registry_after[2] == OBJECT_D);
    assert(result.object_registry_after[3] == OBJECT_E);
    assert(result.object_registry_after[4] == 0U);
    assert(result.writes_object_registered_field_zero == 1U);
    assert(result.object_registered_field_offset == 0x04U);
}

static void test_registry_removal_at_first_slot_compacts_every_remaining_entry(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.current_progress = -0.99F;
    input.object_registry[0] = OBJECT_C;
    input.object_registry[1] = OBJECT_A;
    input.object_registry[2] = OBJECT_B;
    input.object_registry[3] = OBJECT_D;

    result = step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_UNREGISTERED);
    assert(result.object_registry_after[0] == OBJECT_A);
    assert(result.object_registry_after[1] == OBJECT_B);
    assert(result.object_registry_after[2] == OBJECT_D);
    assert(result.object_registry_after[3] == 0U);
}

static void test_all_duplicate_registry_references_are_cleared(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.current_progress = -0.99F;
    input.object_registry[0] = OBJECT_C;
    input.object_registry[1] = OBJECT_A;
    input.object_registry[2] = OBJECT_C;
    input.object_registry[3] = OBJECT_B;

    result = step(&input);
    assert(result.removed_matching_registry_entries == 1U);
    assert(result.object_registry_after[0] == OBJECT_A);
    assert(result.object_registry_after[1] == 0U);
    assert(result.object_registry_after[2] == OBJECT_B);
    assert(result.object_registry_after[3] == 0U);
}

static void test_nan_progress_follows_unordered_close_and_unregister_path(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;
    const uint32_t nan_bits = UINT32_C(0x7FC00000);

    memcpy(&input.current_progress, &nan_bits, sizeof(nan_bits));
    input.object_registry[0] = OBJECT_A;
    input.object_registry[1] = OBJECT_C;
    input.object_registry[2] = OBJECT_B;

    result = step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_UNREGISTERED);
    assert(result.new_progress == -1.0F);
    assert(result.object_registry_after[0] == OBJECT_A);
    assert(result.object_registry_after[1] == OBJECT_B);
    assert(result.object_registry_after[2] == 0U);
}

static void test_missing_pointer_or_invalid_kind_does_not_mutate_registry(void)
{
    SpinWinDoublePrizePopupLifecycleInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupLifecycleResult result;

    input.object_registry[0] = OBJECT_C;
    input.object_pointer_nonnull = 0U;
    result = step(&input);
    assert(result.action ==
           SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_NO_ACTION);
    assert(result.registry_output_valid == 0U);
    assert(result.writes_progress == 0U);

    input.object_pointer_nonnull = 1U;
    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_NONE;
    result = step(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_INVALID);
}

int main(void)
{
    test_three_popup_types_use_their_observed_progress_offsets();
    test_opening_progress_increases_by_delta_times_point_zero_two();
    test_opening_progress_clamps_above_one();
    test_close_sentinel_decreases_until_threshold();
    test_exactly_minus_one_does_not_unregister_until_next_step();
    test_registry_removal_compacts_holes_in_stable_order();
    test_registry_removal_at_first_slot_compacts_every_remaining_entry();
    test_all_duplicate_registry_references_are_cleared();
    test_nan_progress_follows_unordered_close_and_unregister_path();
    test_missing_pointer_or_invalid_kind_does_not_mutate_registry();
    puts("Spin & Win Double Prize popup lifecycle tests: PASS");
    return 0;
}
