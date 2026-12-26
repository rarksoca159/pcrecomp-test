#include "spinwin_double_prize_popup_lifecycle.h"

#include <string.h>

static void unregister_object(
    const SpinWinDoublePrizePopupLifecycleInput *input,
    SpinWinDoublePrizePopupLifecycleResult *result)
{
    size_t i;

    memcpy(result->object_registry_after,
           input->object_registry,
           sizeof(result->object_registry_after));

    for (i = 0U; i < SPINWIN_UI_OBJECT_REGISTRY_COUNT; ++i) {
        if (result->object_registry_after[i] == input->object_guest_address) {
            result->object_registry_after[i] = 0U;
            result->removed_matching_registry_entries = 1U;
        }
    }

    /*
     * sub_0040B570 makes one forward pass. If the previous slot is empty
     * and the current slot is occupied, it moves that one entry left. It
     * does not restart the pass after a move; malformed snapshots containing
     * multiple separated holes can therefore retain a gap.
     */
    for (i = 1U; i < SPINWIN_UI_OBJECT_REGISTRY_COUNT; ++i) {
        if (result->object_registry_after[i - 1U] == 0U &&
            result->object_registry_after[i] != 0U) {
            result->object_registry_after[i - 1U] =
                result->object_registry_after[i];
            result->object_registry_after[i] = 0U;
        }
    }

    result->registry_output_valid = 1U;
    result->unregisters_object = 1U;
    result->writes_object_registered_field_zero = 1U;
    result->object_registered_field_offset =
        SPINWIN_UI_OBJECT_REGISTERED_FIELD_OFFSET;
}

SpinWinDoublePrizePopupLifecycleResult
spinwin_double_prize_popup_lifecycle_step(
    const SpinWinDoublePrizePopupLifecycleInput *input)
{
    SpinWinDoublePrizePopupLifecycleResult result;
    float progress_delta;

    memset(&result, 0, sizeof(result));
    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_INVALID;

    if (input == NULL ||
        (input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL &&
         input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL &&
         input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL)) {
        return result;
    }

    result.progress_field_offset =
        input->kind == SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL
            ? SPINWIN_DOUBLE_PRIZE_INFO_CLOSE_PROGRESS_OFFSET
            : SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_OFFSET;

    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_NO_ACTION;
    if (input->object_pointer_nonnull == 0U ||
        input->progress_pointer_nonnull == 0U ||
        input->object_guest_address == 0U) {
        return result;
    }

    progress_delta =
        (float)input->frame_delta_917780 *
        SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_STEP;

    result.writes_progress = 1U;
    if (!(input->current_progress >= 0.0F)) {
        result.new_progress = input->current_progress - progress_delta;
        if (!(result.new_progress >=
              SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_MIN)) {
            result.new_progress =
                SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_MIN;
            result.action = SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_UNREGISTERED;
            unregister_object(input, &result);
        } else {
            result.action =
                SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_CLOSING_ADVANCE;
        }
        return result;
    }

    result.new_progress = input->current_progress + progress_delta;
    if (result.new_progress > SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_MAX) {
        result.new_progress = SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_MAX;
    }
    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_LIFECYCLE_OPENING_ADVANCE;
    return result;
}
