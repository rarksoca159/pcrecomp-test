#ifndef SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_H
#define SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_H

#include "spinwin_double_prize_popup_close.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_UI_OBJECT_REGISTRY_COUNT 32U
#define SPINWIN_UI_OBJECT_REGISTRY_GLOBAL_ADDRESS UINT32_C(0x008EC6D4)
#define SPINWIN_UI_OBJECT_REGISTERED_FIELD_OFFSET UINT32_C(0x04)
#define SPINWIN_DOUBLE_PRIZE_FRAME_DELTA_GLOBAL_ADDRESS UINT32_C(0x00917780)
#define SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_STEP 0.02F
#define SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_MIN (-1.0F)
#define SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_MAX 1.0F

typedef enum SpinWinDoublePrizePopupLifecycleAction {
    SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_INVALID = 0,
    SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_NO_ACTION,
    SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_OPENING_ADVANCE,
    SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_CLOSING_ADVANCE,
    SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_UNREGISTERED
} SpinWinDoublePrizePopupLifecycleAction;

typedef struct SpinWinDoublePrizePopupLifecycleInput {
    SpinWinDoublePrizePopupKind kind;
    uint8_t object_pointer_nonnull;
    uint8_t progress_pointer_nonnull;
    uint32_t object_guest_address;
    float current_progress;

    /* Snapshot of global 0x00917780, produced by sub_00413830. */
    uint32_t frame_delta_917780;

    /* Snapshot of the 32 pointers beginning at 0x008EC6D4. */
    uint32_t object_registry[SPINWIN_UI_OBJECT_REGISTRY_COUNT];
} SpinWinDoublePrizePopupLifecycleInput;

typedef struct SpinWinDoublePrizePopupLifecycleResult {
    SpinWinDoublePrizePopupLifecycleAction action;
    uint32_t progress_field_offset;
    uint8_t writes_progress;
    float new_progress;

    uint8_t unregisters_object;
    uint8_t writes_object_registered_field_zero;
    uint32_t object_registered_field_offset;
    uint8_t registry_output_valid;
    uint32_t object_registry_after[SPINWIN_UI_OBJECT_REGISTRY_COUNT];
    uint8_t removed_matching_registry_entries;
} SpinWinDoublePrizePopupLifecycleResult;

/*
 * Reconstructs the transition/update portion of sub_00403480 as reached by
 * info, notice and title callbacks sub_004038D0 / sub_00403DF0 / sub_00403FC0.
 *
 * The glyph-0x46 info panel passes object +0x40; the glyph-0x51 notice and
 * glyph-0x47 title-row panels pass object +0x38. A negative
 * (or unordered/NaN) progress subtracts frame_delta_917780 * 0.02f. When the
 * result is strictly below -1.0f, it is clamped to -1.0f and sub_0040B570
 * unregisters the object. Exactly -1.0f does not unregister until a later
 * update moves it below the threshold.
 *
 * A nonnegative progress adds the same delta and clamps only values greater
 * than 1.0f to 1.0f. The frame delta is passed in as prepared by
 * sub_00413830; this function does not read the guest timer global.
 *
 * sub_0040B570 clears all matching pointers in the 32-entry object registry,
 * fills holes by shifting later non-null entries left in stable order, and
 * writes zero to object +0x04. It does not free the object's storage.
 *
 * This is an analysis helper: all guest pointers, progress and registry
 * values are caller-supplied snapshots. No guest memory is read or mutated.
 */
SpinWinDoublePrizePopupLifecycleResult
spinwin_double_prize_popup_lifecycle_step(
    const SpinWinDoublePrizePopupLifecycleInput *input);

#ifdef __cplusplus
}
#endif

#endif
