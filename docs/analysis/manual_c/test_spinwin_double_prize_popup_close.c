#include "spinwin_double_prize_popup_close.h"

#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static SpinWinDoublePrizePopupCloseInput make_input(
    SpinWinDoublePrizePopupKind kind)
{
    SpinWinDoublePrizePopupCloseInput input;
    memset(&input, 0, sizeof(input));
    input.kind = kind;
    input.object_pointer_nonnull = 1U;
    input.progress_pointer_nonnull = 1U;
    input.current_progress = 0.25F;
    return input;
}

static void test_three_popup_types_use_their_observed_progress_offsets(void)
{
    SpinWinDoublePrizePopupCloseInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupCloseResult result;

    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN);
    assert(result.progress_field_offset ==
           SPINWIN_DOUBLE_PRIZE_INFO_CLOSE_PROGRESS_OFFSET);
    assert(result.progress_field_offset == UINT32_C(0x40));

    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_NOTICE_PANEL;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN);
    assert(result.progress_field_offset ==
           SPINWIN_DOUBLE_PRIZE_NOTICE_CLOSE_PROGRESS_OFFSET);
    assert(result.progress_field_offset == UINT32_C(0x38));

    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN);
    assert(result.progress_field_offset ==
           SPINWIN_DOUBLE_PRIZE_TITLE_CLOSE_PROGRESS_OFFSET);
    assert(result.progress_field_offset == UINT32_C(0x38));
}
static void test_null_object_or_progress_pointer_is_ignored(void)
{
    SpinWinDoublePrizePopupCloseInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupCloseResult result;

    input.object_pointer_nonnull = 0U;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION);
    assert(result.releases_audio_scratch_global == 0U);
    assert(result.writes_close_progress == 0U);

    input.object_pointer_nonnull = 1U;
    input.progress_pointer_nonnull = 0U;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION);
    assert(result.releases_audio_scratch_global == 0U);
    assert(result.writes_close_progress == 0U);
}

static void test_negative_progress_is_already_closing(void)
{
    SpinWinDoublePrizePopupCloseInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupCloseResult result;

    input.current_progress = -0.01F;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION);
    assert(result.releases_audio_scratch_global == 0U);
    assert(result.writes_close_progress == 0U);

    input.current_progress = -1.0F;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION);
}

static void test_zero_and_negative_zero_start_close(void)
{
    SpinWinDoublePrizePopupCloseInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupCloseResult result;

    input.current_progress = 0.0F;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN);

    input.current_progress = -0.0F;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN);
}

static void test_close_releases_audio_scratch_and_writes_minus_point_zero_one(void)
{
    SpinWinDoublePrizePopupCloseInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_TITLE_PANEL);
    SpinWinDoublePrizePopupCloseResult result;

    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_BEGIN);
    assert(result.releases_audio_scratch_global == 1U);
    assert(result.released_global_address ==
           SPINWIN_DOUBLE_PRIZE_CLOSE_AUDIO_GLOBAL_ADDRESS);
    assert(result.writes_close_progress == 1U);
    assert(result.close_progress_value ==
           SPINWIN_DOUBLE_PRIZE_CLOSE_PROGRESS_VALUE);

    /* The written negative sentinel makes a repeated call a no-op. */
    input.current_progress = result.close_progress_value;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION);
    assert(result.releases_audio_scratch_global == 0U);
}

static void test_nan_and_invalid_kind_are_ignored(void)
{
    SpinWinDoublePrizePopupCloseInput input = make_input(
        SPINWIN_DOUBLE_PRIZE_POPUP_INFO_PANEL);
    SpinWinDoublePrizePopupCloseResult result;
    const uint32_t nan_bits = UINT32_C(0x7FC00000);

    memcpy(&input.current_progress, &nan_bits, sizeof(nan_bits));
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_NO_ACTION);
    assert(result.releases_audio_scratch_global == 0U);

    input.kind = SPINWIN_DOUBLE_PRIZE_POPUP_NONE;
    result = spinwin_double_prize_popup_begin_close(&input);
    assert(result.action == SPINWIN_DOUBLE_PRIZE_POPUP_CLOSE_INVALID);
}

int main(void)
{
    test_three_popup_types_use_their_observed_progress_offsets();
    test_null_object_or_progress_pointer_is_ignored();
    test_negative_progress_is_already_closing();
    test_zero_and_negative_zero_start_close();
    test_close_releases_audio_scratch_and_writes_minus_point_zero_one();
    test_nan_and_invalid_kind_are_ignored();
    puts("Spin & Win Double Prize popup close tests: PASS");
    return 0;
}
