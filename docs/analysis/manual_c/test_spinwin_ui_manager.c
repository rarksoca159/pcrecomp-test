#include "spinwin_ui_manager.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define OBJECT_A UINT32_C(0x008EAD88)
#define OBJECT_B UINT32_C(0x008EAC58)
#define OBJECT_C UINT32_C(0x008EADD8)
#define OBJECT_D UINT32_C(0x008EA590)

static void test_base_object_initialization(void)
{
    SpinWinUiObject object;

    memset(&object, 0xA5, sizeof(object));
    spinwin_ui_object_initialize(&object, OBJECT_A);
    assert(object.guest_address == OBJECT_A);
    assert(object.vtable_address == SPINWIN_UI_MANAGER_DEFAULT_VTABLE);
    assert(object.callback_entry_address == SPINWIN_UI_MANAGER_DEFAULT_CALLBACK);
    assert(object.registered_field_04 == 0);
    assert(object.frame_state_field_08 == 0);
    assert(object.x == 0 && object.y == 0);
    assert(object.width == 0 && object.height == 0);
}

static void test_register_inserts_first_free_and_sets_markers(void)
{
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT] = {0U};
    SpinWinUiObject object;
    SpinWinUiRegisterResult result;

    registry[0] = OBJECT_A;
    registry[1] = OBJECT_B;
    spinwin_ui_object_initialize(&object, OBJECT_C);

    result = spinwin_ui_object_register(
        &object, registry, 800, 600, 100, 120, 50, 60);

    assert(result.action == SPINWIN_UI_REGISTER_INSERTED);
    assert(result.registry_slot_after == 2);
    assert(registry[2] == OBJECT_C);
    assert(object.registered_field_04 == -1);
    assert(object.frame_state_field_08 == -1);
    assert(object.x == 100 && object.y == 120);
    assert(object.width == 50 && object.height == 60);
}

static void test_register_clamps_negative_and_overflowing_positions(void)
{
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT] = {0U};
    SpinWinUiObject object;
    SpinWinUiRegisterResult result;

    spinwin_ui_object_initialize(&object, OBJECT_A);
    result = spinwin_ui_object_register(
        &object, registry, 800, 600, -10, -20, 100, 80);
    assert(result.clipped_x == 0);
    assert(result.clipped_y == 0);

    result = spinwin_ui_object_register(
        &object, registry, 800, 600, 780, 590, 100, 30);
    assert(result.clipped_x == 700);
    assert(result.clipped_y == 570);
    assert(result.width == 100 && result.height == 30);
}

static void test_register_moves_existing_object_to_registry_end(void)
{
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT] = {0U};
    SpinWinUiObject object;
    SpinWinUiRegisterResult result;

    registry[0] = OBJECT_A;
    registry[1] = OBJECT_B;
    registry[2] = OBJECT_C;
    spinwin_ui_object_initialize(&object, OBJECT_A);
    object.registered_field_04 = -1;

    result = spinwin_ui_object_register(
        &object, registry, 800, 600, 1, 2, 30, 40);

    assert(result.action == SPINWIN_UI_REGISTER_ALREADY_MARKED);
    assert(result.moved_toward_registry_end == 1U);
    assert(result.registry_slot_after == 2);
    assert(registry[0] == OBJECT_B);
    assert(registry[1] == OBJECT_C);
    assert(registry[2] == OBJECT_A);
}

static void test_full_registry_does_not_set_registration_markers(void)
{
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT];
    SpinWinUiObject object;
    SpinWinUiRegisterResult result;
    size_t i;

    for (i = 0U; i < SPINWIN_UI_MANAGER_REGISTRY_COUNT; ++i) {
        registry[i] = UINT32_C(0x10000000) + (uint32_t)(i * 4U);
    }
    spinwin_ui_object_initialize(&object, OBJECT_D);

    result = spinwin_ui_object_register(
        &object, registry, 800, 600, 10, 10, 20, 20);

    assert(result.action == SPINWIN_UI_REGISTER_FULL);
    assert(object.registered_field_04 == 0);
    assert(object.frame_state_field_08 == 0);
    assert(result.registry_slot_after == -1);
}

static void test_unregister_compacts_a_single_removed_pointer(void)
{
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT] = {0U};
    SpinWinUiObject object;
    uint32_t removed;

    registry[0] = OBJECT_A;
    registry[1] = OBJECT_B;
    registry[2] = OBJECT_C;
    registry[3] = OBJECT_D;
    spinwin_ui_object_initialize(&object, OBJECT_B);
    object.registered_field_04 = -1;

    removed = spinwin_ui_object_unregister(&object, registry);
    assert(removed == 1U);
    assert(registry[0] == OBJECT_A);
    assert(registry[1] == OBJECT_C);
    assert(registry[2] == OBJECT_D);
    assert(registry[3] == 0U);
    assert(object.registered_field_04 == 0);
}

static void test_unregister_clears_duplicate_pointers_with_original_one_pass(void)
{
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT] = {0U};
    SpinWinUiObject object;

    registry[0] = OBJECT_B;
    registry[1] = OBJECT_A;
    registry[2] = OBJECT_B;
    registry[3] = OBJECT_C;
    spinwin_ui_object_initialize(&object, OBJECT_B);

    assert(spinwin_ui_object_unregister(&object, registry) == 2U);
    assert(registry[0] == OBJECT_A);
    assert(registry[1] == 0U);
    assert(registry[2] == OBJECT_C);
    assert(registry[3] == 0U);
}

static void test_dispatch_uses_snapshot_order_and_registered_field(void)
{
    SpinWinUiDispatchInput input;
    SpinWinUiDispatchResult result;

    memset(&input, 0, sizeof(input));
    input.client_width = 800;
    input.client_height = 600;
    input.initial_clip_bounds.left = 0;
    input.initial_clip_bounds.top = 0;
    input.initial_clip_bounds.right = 799;
    input.initial_clip_bounds.bottom = 599;
    input.cursor_x_8ecb88 = 230;
    input.cursor_y_8ecb8c = 240;
    input.focused_object_8ec30c = OBJECT_B;

    input.registry_snapshot[0] = OBJECT_A;
    input.registry_snapshot[1] = OBJECT_B;
    input.registry_snapshot[2] = OBJECT_C;

    spinwin_ui_object_initialize(&input.objects[0], OBJECT_A);
    spinwin_ui_object_initialize(&input.objects[1], OBJECT_B);
    spinwin_ui_object_initialize(&input.objects[2], OBJECT_C);

    input.objects[0].registered_field_04 = 0;
    input.objects[1].registered_field_04 = -1;
    input.objects[1].callback_entry_address = UINT32_C(0x00403DF0);
    input.objects[1].frame_state_field_08 = -1;
    input.objects[1].x = 30;
    input.objects[1].y = 40;
    input.objects[1].width = 50;
    input.objects[1].height = 60;
    input.objects[2].registered_field_04 = -1;
    input.objects[2].callback_entry_address = UINT32_C(0x00403FC0);
    input.objects[2].x = 100;
    input.objects[2].y = 120;
    input.objects[2].width = 70;
    input.objects[2].height = 80;

    result = spinwin_ui_manager_build_dispatch_plan(&input);

    assert(result.request_count == 2U);
    assert(result.requests[0].registry_slot == 1U);
    assert(result.requests[0].object_guest_address == OBJECT_B);
    assert(result.requests[0].callback_entry_address == UINT32_C(0x00403DF0));
    assert(result.requests[0].clip_bounds_before_callback.left == 30);
    assert(result.requests[0].clip_bounds_before_callback.top == 40);
    assert(result.requests[0].clip_bounds_before_callback.right == 79);
    assert(result.requests[0].clip_bounds_before_callback.bottom == 99);
    assert(result.requests[0].clears_cursor_lock_before_callback == 1U);
    assert(result.requests[0].sets_cursor_lock_after_callback == 1U);
    assert(result.requests[0].clears_object_field_08 == 1U);
    assert(result.requests[0].resets_clip_after_callback == 1U);

    assert(result.requests[1].registry_slot == 2U);
    assert(result.requests[1].object_guest_address == OBJECT_C);
    assert(result.requests[1].clip_bounds_before_callback.left == 100);
    assert(result.requests[1].clip_bounds_before_callback.top == 120);
    assert(result.requests[1].clip_bounds_before_callback.right == 169);
    assert(result.requests[1].clip_bounds_before_callback.bottom == 199);
    assert(result.requests[1].clears_cursor_lock_before_callback == 0U);

    assert(result.initial_cursor_lock_state == -1);
    assert(result.final_cursor_lock_state == -1);
    assert(result.final_clip_bounds.left == 0);
    assert(result.final_clip_bounds.top == 0);
    assert(result.final_clip_bounds.right == 799);
    assert(result.final_clip_bounds.bottom == 599);
    assert(result.writes_previous_cursor_x == 230);
    assert(result.writes_previous_cursor_y == 240);
    assert(result.clears_interaction_gate_8ec758 == 1U);
}

static void test_dispatch_without_focused_object_keeps_cursor_lock_clear(void)
{
    SpinWinUiDispatchInput input;
    SpinWinUiDispatchResult result;

    memset(&input, 0, sizeof(input));
    input.client_width = 320;
    input.client_height = 240;
    input.initial_clip_bounds.right = 319;
    input.initial_clip_bounds.bottom = 239;
    input.registry_snapshot[0] = OBJECT_A;
    spinwin_ui_object_initialize(&input.objects[0], OBJECT_A);
    input.objects[0].registered_field_04 = -1;

    result = spinwin_ui_manager_build_dispatch_plan(&input);
    assert(result.request_count == 1U);
    assert(result.initial_cursor_lock_state == 0);
    assert(result.final_cursor_lock_state == 0);
}

static void test_null_input_and_unregistered_objects_are_skipped(void)
{
    SpinWinUiDispatchResult result;
    SpinWinUiDispatchInput input;

    result = spinwin_ui_manager_build_dispatch_plan(NULL);
    assert(result.request_count == 0U);

    memset(&input, 0, sizeof(input));
    input.registry_snapshot[0] = OBJECT_A;
    spinwin_ui_object_initialize(&input.objects[0], OBJECT_A);
    input.objects[0].registered_field_04 = 0;

    result = spinwin_ui_manager_build_dispatch_plan(&input);
    assert(result.request_count == 0U);
}

int main(void)
{
    test_base_object_initialization();
    test_register_inserts_first_free_and_sets_markers();
    test_register_clamps_negative_and_overflowing_positions();
    test_register_moves_existing_object_to_registry_end();
    test_full_registry_does_not_set_registration_markers();
    test_unregister_compacts_a_single_removed_pointer();
    test_unregister_clears_duplicate_pointers_with_original_one_pass();
    test_dispatch_uses_snapshot_order_and_registered_field();
    test_dispatch_without_focused_object_keeps_cursor_lock_clear();
    test_null_input_and_unregistered_objects_are_skipped();
    puts("Spin & Win UI object manager tests: PASS");
    return 0;
}
