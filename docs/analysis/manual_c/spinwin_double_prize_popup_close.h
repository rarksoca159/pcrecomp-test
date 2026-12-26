#ifndef SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_H
#define SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_H

#include "spinwin_double_prize_control.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_DOUBLE_PRIZE_INFO_CLOSE_PROGRESS_OFFSET UINT32_C(0x40)
#define SPINWIN_DOUBLE_PRIZE_NOTICE_CLOSE_PROGRESS_OFFSET UINT32_C(0x38)
#define SPINWIN_DOUBLE_PRIZE_TITLE_CLOSE_PROGRESS_OFFSET UINT32_C(0x38)
#define SPINWIN_DOUBLE_PRIZE_POPUP_PROGRESS_OFFSET SPINWIN_DOUBLE_PRIZE_NOTICE_CLOSE_PROGRESS_OFFSET
#define SPINWIN_DOUBLE_PRIZE_CLOSE_SOUND_SAMPLE_GLOBAL_ADDRESS UINT32_C(0x008EA5D4)
#define SPINWIN_DOUBLE_PRIZE_CLOSE_PROGRESS_VALUE (-0.01F)

typedef enum SpinWinDoublePrizePopupCloseAction {
    SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_INVALID = 0,
    SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION,
    SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN
} SpinWinDoublePrizePopupCloseAction;

typedef struct SpinWinDoublePrizePopupCloseInput {
    SpinWinDoublePrizePopupKind kind;
    uint8_t object_pointer_nonnull;
    uint8_t progress_pointer_nonnull;
    float current_progress;
} SpinWinDoublePrizePopupCloseInput;

typedef struct SpinWinDoublePrizePopupCloseResult {
    SpinWinDoublePrizePopupCloseAction action;
    uint32_t progress_field_offset;
    uint8_t plays_close_sound;
    uint32_t sound_sample_global_address;
    uint8_t writes_close_progress;
    float close_progress_value;
} SpinWinDoublePrizePopupCloseResult;

/*
 * Reconstructs sub_00403830.
 *
 * The callback passes (popup_object, popup_object + progress_field_offset).
 * The function returns without action if either pointer is null or the
 * current progress compares below zero (including unordered/NaN).
 *
 * Otherwise it calls sub_00401010, the FSOUND_PlaySound(-1, sample)
 * wrapper, with the handle at 0x008EA5D4 and writes -0.01f to the progress
 * field. It neither frees the popup nor releases or clears the sample handle.
 *
 * The glyph-0x46 info panel supplies +0x40. The glyph-0x51 notice panel and
 * glyph-0x47 title-row panel both supply +0x38.
 */
SpinWinDoublePrizePopupCloseResult spinwin_double_prize_popup_begin_close(
    const SpinWinDoublePrizePopupCloseInput *input);

#ifdef __cplusplus
}
#endif

#endif
