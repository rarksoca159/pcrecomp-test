#ifndef SPINWIN_UI_MANAGER_H
#define SPINWIN_UI_MANAGER_H

#include "spinwin_interaction.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_UI_MANAGER_REGISTRY_COUNT 32U
#define SPINWIN_UI_MANAGER_REGISTRY_ADDRESS UINT32_C(0x008EC6D4)
#define SPINWIN_UI_MANAGER_REGISTRY_END_ADDRESS UINT32_C(0x008EC754)
#define SPINWIN_UI_MANAGER_DEFAULT_VTABLE UINT32_C(0x0041D434)
#define SPINWIN_UI_MANAGER_DEFAULT_CALLBACK UINT32_C(0x0040B840)
#define SPINWIN_UI_MANAGER_OBJECT_REGISTERED_OFFSET UINT32_C(0x04)
#define SPINWIN_UI_MANAGER_OBJECT_FRAME_STATE_OFFSET UINT32_C(0x08)
#define SPINWIN_UI_MANAGER_OBJECT_RECT_X_OFFSET UINT32_C(0x10)
#define SPINWIN_UI_MANAGER_OBJECT_RECT_Y_OFFSET UINT32_C(0x14)
#define SPINWIN_UI_MANAGER_OBJECT_RECT_WIDTH_OFFSET UINT32_C(0x18)
#define SPINWIN_UI_MANAGER_OBJECT_RECT_HEIGHT_OFFSET UINT32_C(0x1C)
#define SPINWIN_UI_MANAGER_CURSOR_LOCK_GLOBAL UINT32_C(0x008ECB80)
#define SPINWIN_UI_MANAGER_FOCUSED_OBJECT_GLOBAL UINT32_C(0x008EC30C)
#define SPINWIN_UI_MANAGER_PREVIOUS_CURSOR_X_GLOBAL UINT32_C(0x008EC75C)
#define SPINWIN_UI_MANAGER_PREVIOUS_CURSOR_Y_GLOBAL UINT32_C(0x008EC760)
#define SPINWIN_UI_MANAGER_INTERACTION_GATE_GLOBAL UINT32_C(0x008EC758)

typedef struct SpinWinUiObject {
    uint32_t guest_address;
    uint32_t vtable_address;
    uint32_t callback_entry_address;
    int32_t registered_field_04;
    int32_t frame_state_field_08;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} SpinWinUiObject;

typedef enum SpinWinUiRegisterAction {
    SPINWIN_UI_REGISTER_INVALID = 0,
    SPINWIN_UI_REGISTER_INSERTED,
    SPINWIN_UI_REGISTER_ALREADY_MARKED,
    SPINWIN_UI_REGISTER_FULL
} SpinWinUiRegisterAction;

typedef struct SpinWinUiRegisterResult {
    SpinWinUiRegisterAction action;
    int32_t registry_slot_after;
    uint8_t moved_toward_registry_end;
    int32_t clipped_x;
    int32_t clipped_y;
    int32_t width;
    int32_t height;
} SpinWinUiRegisterResult;

/*
 * sub_0040B480 initializes the 0x38-byte base portion: vtable pointer at
 * +0x00 becomes 0x0041D434 and DWORDs +0x04 through +0x34 are zeroed.
 * The vtable's first callback entry is 0x0040B840. This logical descriptor
 * keeps only fields already assigned a meaning by the recovered routines.
 */
void spinwin_ui_object_initialize(SpinWinUiObject *object,
                                  uint32_t guest_address);

/*
 * sub_0040B4C0 only restores the base vtable pointer at +0x00.
 */
void spinwin_ui_object_set_default_vtable(SpinWinUiObject *object);

/*
 * Reconstructs sub_0040B4D0 and its sub_0040B5C0 ordering helper.
 * Coordinates are clamped against the client dimensions; width/height are
 * retained. If +0x04 is zero, the first empty registry slot is used and
 * fields +0x04 and +0x08 are set to -1. The object is then bubbled toward
 * the registry's last occupied slot.
 */
SpinWinUiRegisterResult spinwin_ui_object_register(
    SpinWinUiObject *object,
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT],
    int32_t client_width,
    int32_t client_height,
    int32_t x,
    int32_t y,
    int32_t width,
    int32_t height);

/*
 * Reconstructs sub_0040B5C0: move each matching object pointer right while
 * the immediately following registry slot is occupied. Returns its first
 * slot after ordering, or -1 when the pointer is absent.
 */
int32_t spinwin_ui_registry_move_object_to_end(
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT],
    uint32_t object_guest_address);

/*
 * Reconstructs sub_0040B570: clear every matching registry pointer, perform
 * the original single forward hole-fill pass, and set object +0x04 to zero.
 * This is unregister only; it does not free object storage.
 */
uint32_t spinwin_ui_object_unregister(
    SpinWinUiObject *object,
    uint32_t registry[SPINWIN_UI_MANAGER_REGISTRY_COUNT]);

typedef struct SpinWinUiDispatchInput {
    /* Snapshot of the global 32-pointer table at 0x008EC6D4. */
    uint32_t registry_snapshot[SPINWIN_UI_MANAGER_REGISTRY_COUNT];

    /*
     * Per-slot descriptor snapshots corresponding to registry_snapshot.
     * A descriptor's guest_address must match its registry slot.
     */
    SpinWinUiObject objects[SPINWIN_UI_MANAGER_REGISTRY_COUNT];
    uint32_t focused_object_8ec30c;
    int32_t client_width;
    int32_t client_height;
    SpinWinClipBounds initial_clip_bounds;
    int32_t cursor_x_8ecb88;
    int32_t cursor_y_8ecb8c;
} SpinWinUiDispatchInput;

typedef struct SpinWinUiDispatchRequest {
    uint8_t requested;
    uint8_t registry_slot;
    uint32_t object_guest_address;
    uint32_t callback_entry_address;
    SpinWinClipBounds clip_bounds_before_callback;
    uint8_t clears_object_field_08;
    uint8_t clears_cursor_lock_before_callback;
    uint8_t sets_cursor_lock_after_callback;
    uint8_t resets_clip_after_callback;
} SpinWinUiDispatchRequest;

typedef struct SpinWinUiDispatchResult {
    SpinWinUiDispatchRequest requests[SPINWIN_UI_MANAGER_REGISTRY_COUNT];
    uint8_t request_count;
    int32_t initial_cursor_lock_state;
    int32_t final_cursor_lock_state;
    SpinWinClipBounds final_clip_bounds;
    int32_t writes_previous_cursor_x;
    int32_t writes_previous_cursor_y;
    uint8_t clears_interaction_gate_8ec758;
} SpinWinUiDispatchResult;

/*
 * Reconstructs the object callback pass in sub_0040B880.
 *
 * The input must represent the 32-pointer local snapshot already taken by
 * the guest routine. Null and +0x04==0 entries are skipped. Callback order
 * follows ascending registry slot order. Each callback gets its object's
 * rectangle clipped through sub_0040D310; the full client clip is restored
 * by sub_0040D370 after the callback. Field +0x08 is cleared after callback.
 *
 * The focused object at 0x008EC30C is bracketed by the observed writes to
 * 0x008ECB80: clear before callback and set to -1 after it. The manager also
 * initializes that global to -1 when a focused object exists, otherwise 0.
 * After the pass it snapshots cursor coordinates to 0x008EC75C/0x008EC760
 * and clears 0x008EC758.
 *
 * This returns call/write plans; it does not invoke guest callbacks or write
 * guest memory.
 */
SpinWinUiDispatchResult spinwin_ui_manager_build_dispatch_plan(
    const SpinWinUiDispatchInput *input);

#ifdef __cplusplus
}
#endif

#endif
