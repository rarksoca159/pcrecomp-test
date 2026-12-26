#include "spinwin_ui_manager.h"

#include <stddef.h>
#include <string.h>

static int32_t registry_find(
    const uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT],
    uint32_t object_guest_address)
{
    size_t i;

    if (registry == NULL || object_guest_address == 0U) {
        return -1;
    }

    for (i = 0U; i < SPINWIN_UI_MANAGER_REGISTRY_COUNT; ++i) {
        if (registry[i] == object_guest_address) {
            return (int32_t)i;
        }
    }

    return -1;
}

static void clip_object_position(
    int32_t client_width,
    int32_t client_height,
    int32_t *x,
    int32_t *y,
    int32_t width,
    int32_t height)
{
    int64_t right;
    int64_t bottom;

    if (*x < 0) {
        *x = 0;
    }
    if (*y < 0) {
        *y = 0;
    }

    right = (int64_t)*x + (int64_t)width;
    if (right >= (int64_t)client_width) {
        *x = (int32_t)((int64_t)client_width - (int64_t)width);
    }

    bottom = (int64_t)*y + (int64_t)height;
    if (bottom >= (int64_t)client_height) {
        *y = (int32_t)((int64_t)client_height - (int64_t)height);
    }
}

void spinwin_ui_object_initialize(SpinWinUiObject *object,
                                  uint32_t guest_address)
{
    if (object == NULL) {
        return;
    }

    memset(object, 0, sizeof(*object));
    object->guest_address = guest_address;
    object->vtable_address = SPINWIN_UI_MANAGER_DEFAULT_VTABLE;
    object->callback_entry_address = SPINWIN_UI_MANAGER_DEFAULT_CALLBACK;
}

void spinwin_ui_object_set_default_vtable(SpinWinUiObject *object)
{
    if (object == NULL) {
        return;
    }

    object->vtable_address = SPINWIN_UI_MANAGER_DEFAULT_VTABLE;
    object->callback_entry_address = SPINWIN_UI_MANAGER_DEFAULT_CALLBACK;
}

int32_t spinwin_ui_registry_move_object_to_end(
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT],
    uint32_t object_guest_address)
{
    size_t i;

    if (registry == NULL || object_guest_address == 0U) {
        return -1;
    }

    for (i = 1U; i < SPINWIN_UI_MANAGER_REGISTRY_COUNT; ++i) {
        if (registry[i - 1U] == object_guest_address &&
            registry[i] != 0U) {
            registry[i - 1U] = registry[i];
            registry[i] = object_guest_address;
        }
    }

    return registry_find(registry, object_guest_address);
}

SpinWinUiRegisterResult spinwin_ui_object_register(
    SpinWinUiObject *object,
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT],
    int32_t client_width,
    int32_t client_height,
    int32_t x,
    int32_t y,
    int32_t width,
    int32_t height)
{
    SpinWinUiRegisterResult result;
    size_t i;
    int32_t previous_slot;

    memset(&result, 0, sizeof(result));
    result.action = SPINWIN_UI_REGISTER_INVALID;
    result.registry_slot_after = -1;

    if (object == NULL || registry == NULL || object->guest_address == 0U) {
        return result;
    }

    clip_object_position(client_width, client_height, &x, &y, width, height);
    object->x = x;
    object->y = y;
    object->width = width;
    object->height = height;

    result.clipped_x = x;
    result.clipped_y = y;
    result.width = width;
    result.height = height;

    if (object->registered_field_04 == 0) {
        for (i = 0U; i < SPINWIN_UI_MANAGER_REGISTRY_COUNT; ++i) {
            if (registry[i] == 0U) {
                registry[i] = object->guest_address;
                object->registered_field_04 = -1;
                object->frame_state_field_08 = -1;
                result.action = SPINWIN_UI_REGISTER_INSERTED;
                break;
            }
        }

        if (i == SPINWIN_UI_MANAGER_REGISTRY_COUNT) {
            result.action = SPINWIN_UI_REGISTER_FULL;
        }
    } else {
        result.action = SPINWIN_UI_REGISTER_ALREADY_MARKED;
    }

    previous_slot = registry_find(registry, object->guest_address);
    (void)spinwin_ui_registry_move_object_to_end(
        registry, object->guest_address);
    result.registry_slot_after =
        registry_find(registry, object->guest_address);
    result.moved_toward_registry_end =
        (uint8_t)(previous_slot >= 0 &&
                  result.registry_slot_after > previous_slot);
    return result;
}

uint32_t spinwin_ui_object_unregister(
    SpinWinUiObject *object,
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT])
{
    size_t i;
    uint32_t removed = 0U;

    if (object == NULL || registry == NULL || object->guest_address == 0U) {
        return 0U;
    }

    for (i = 0U; i < SPINWIN_UI_MANAGER_REGISTRY_COUNT; ++i) {
        if (registry[i] == object->guest_address) {
            registry[i] = 0U;
            ++removed;
        }
    }

    for (i = 1U; i < SPINWIN_UI_MANAGER_REGISTRY_COUNT; ++i) {
        if (registry[i - 1U] == 0U && registry[i] != 0U) {
            registry[i - 1U] = registry[i];
            registry[i] = 0U;
        }
    }

    object->registered_field_04 = 0;
    return removed;
}

SpinWinUiDispatchResult spinwin_ui_manager_build_dispatch_plan(
    const SpinWinUiDispatchInput *input)
{
    SpinWinUiDispatchResult result;
    SpinWinClipBounds current_clip;
    size_t i;

    memset(&result, 0, sizeof(result));
    if (input == NULL) {
        return result;
    }

    current_clip = input->initial_clip_bounds;
    result.initial_cursor_lock_state =
        input->focused_object_8ec30c != 0U ? -1 : 0;
    result.final_cursor_lock_state = result.initial_cursor_lock_state;

    for (i = 0U; i < SPINWIN_UI_MANAGER_REGISTRY_COUNT; ++i) {
        const uint32_t guest_address = input->registry_snapshot[i];
        const SpinWinUiObject *object = &input->objects[i];
        SpinWinUiDispatchRequest *request;
        int64_t right;
        int64_t bottom;

        if (guest_address == 0U ||
            object->guest_address != guest_address ||
            object->registered_field_04 == 0) {
            continue;
        }

        request = &result.requests[result.request_count];
        request->requested = 1U;
        request->registry_slot = (uint8_t)i;
        request->object_guest_address = guest_address;
        request->callback_entry_address = object->callback_entry_address;

        right = (int64_t)object->x + (int64_t)object->width - 1;
        bottom = (int64_t)object->y + (int64_t)object->height - 1;

        spinwin_update_clip_bounds(
            &current_clip,
            input->client_width,
            input->client_height,
            object->x,
            object->y,
            right < INT32_MIN ? INT32_MIN :
                (right > INT32_MAX ? INT32_MAX : (int32_t)right),
            bottom < INT32_MIN ? INT32_MIN :
                (bottom > INT32_MAX ? INT32_MAX : (int32_t)bottom));
        request->clip_bounds_before_callback = current_clip;

        request->clears_object_field_08 = 1U;
        if (guest_address == input->focused_object_8ec30c) {
            request->clears_cursor_lock_before_callback = 1U;
            request->sets_cursor_lock_after_callback = 1U;
            result.final_cursor_lock_state = -1;
        }

        request->resets_clip_after_callback = 1U;
        current_clip.left = 0;
        current_clip.top = 0;
        current_clip.right = input->client_width - 1;
        current_clip.bottom = input->client_height - 1;

        ++result.request_count;
    }

    result.final_clip_bounds = current_clip;
    result.writes_previous_cursor_x = input->cursor_x_8ecb88;
    result.writes_previous_cursor_y = input->cursor_y_8ecb8c;
    result.clears_interaction_gate_8ec758 = 1U;
    return result;
}
