#include "spinwin_double_prize_popup_close.h"

#include <string.h>

SpinWinDoublePrizePopupCloseResult spinwin_double_prize_popup_begin_close(
    const SpinWinDoublePrizePopupCloseInput *input)
{
    SpinWinDoublePrizePopupCloseResult result;

    memset(&result, 0, sizeof(result));
    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_INVALID;

    if (input == NULL ||
        (input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL &&
         input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL &&
         input->kind != SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL)) {
        return result;
    }

    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION;
    if (input->kind == SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL) {
        result.progress_field_offset =
            SPINWIN_DOUBLE_PRIZE_INFO_CLOSE_PROGRESS_OFFSET;
    } else if (input->kind == SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL) {
        result.progress_field_offset =
            SPINWIN_DOUBLE_PRIZE_NOTICE_CLOSE_PROGRESS_OFFSET;
    } else {
        result.progress_field_offset =
            SPINWIN_DOUBLE_PRIZE_TITLE_CLOSE_PROGRESS_OFFSET;
    }

    if (input->object_pointer_nonnull == 0U ||
        input->progress_pointer_nonnull == 0U ||
        !(input->current_progress >= 0.0F)) {
        return result;
    }

    result.action = SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN;
    result.releases_audio_scratch_global = 1U;
    result.released_global_address =
        SPINWIN_DOUBLE_PRIZE_CLOSE_AUDIO_GLOBAL_ADDRESS;
    result.writes_close_progress = 1U;
    result.close_progress_value =
        SPINWIN_DOUBLE_PRIZE_CLOSE_PROGRESS_VALUE;
    return result;
}
