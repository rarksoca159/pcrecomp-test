#include "spinwin_highscore_mode.h"

#include <assert.h>
#include <stdio.h>

static SpinWinHighscoreModeState make_state(void)
{
    SpinWinHighscoreModeState state;

    state.basic_mode_index_8eaf50 = 0;
    state.selected_mode_8ea718 = SPINWIN_HIGHSCORE_MODE_ORIGINAL_CLASSIC;
    state.mode_transition_guard_8ea714 = 1;
    state.pending_mode_selection_8eae84 = 0;
    state.action_result_41f5a0 = 0;
    state.high_score_insert_rank_41f5a8 = 4;
    state.selection_sound_sample_8ea5e4 = 0x12345678u;
    return state;
}

static void test_cycle_basic_modes_and_requests_two_sounds(void)
{
    SpinWinHighscoreModeState state = make_state();
    SpinWinHighscoreModeResult result = spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_CYCLE_BASIC_MODE, true);

    assert(result.status == SPINWIN_HIGHSCORE_MODE_APPLIED);
    assert(result.previous_mode == SPINWIN_HIGHSCORE_MODE_ORIGINAL_CLASSIC);
    assert(result.selected_mode == SPINWIN_HIGHSCORE_MODE_STAIRWAY);
    assert(result.basic_mode_index == 1);
    assert(state.basic_mode_index_8eaf50 == 1);
    assert(state.selected_mode_8ea718 == SPINWIN_HIGHSCORE_MODE_STAIRWAY);
    assert(state.action_result_41f5a0 == 0);
    assert(state.pending_mode_selection_8eae84 == 0);
    assert(state.mode_transition_guard_8ea714 == -1);
    assert(state.high_score_insert_rank_41f5a8 == -1);
    assert(result.transition_requested);
    assert(result.transition_description_address == 0x00424400u);
    assert(result.sound_request_count == 2U);
    assert(result.sound_channel == -1);
    assert(result.sound_sample == 0x12345678u);
}

static void test_cycle_wraps_two_to_zero(void)
{
    SpinWinHighscoreModeState state = make_state();

    state.basic_mode_index_8eaf50 = 2;
    state.selected_mode_8ea718 = SPINWIN_HIGHSCORE_MODE_MEMORY;
    assert(spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_CYCLE_BASIC_MODE, true).status ==
        SPINWIN_HIGHSCORE_MODE_APPLIED);
    assert(state.basic_mode_index_8eaf50 == 0);
    assert(state.selected_mode_8ea718 == SPINWIN_HIGHSCORE_MODE_ORIGINAL_CLASSIC);
}

static void test_signed_increment_behavior_is_preserved(void)
{
    SpinWinHighscoreModeState state = make_state();

    state.basic_mode_index_8eaf50 = -2;
    (void)spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_CYCLE_BASIC_MODE, true);
    assert(state.basic_mode_index_8eaf50 == -1);
    /* The guest's 0/1/else selection maps this unusual index to Memory. */
    assert(state.selected_mode_8ea718 == SPINWIN_HIGHSCORE_MODE_MEMORY);
}

static void test_confirm_is_ignored_when_action_result_is_zero(void)
{
    SpinWinHighscoreModeState state = make_state();
    const SpinWinHighscoreModeState before = state;
    SpinWinHighscoreModeResult result = spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_CONFIRM_BASIC_MODE, true);

    assert(result.status == SPINWIN_HIGHSCORE_MODE_NO_CHANGE);
    assert(!result.transition_requested);
    assert(result.sound_request_count == 0U);
    assert(state.basic_mode_index_8eaf50 == before.basic_mode_index_8eaf50);
    assert(state.selected_mode_8ea718 == before.selected_mode_8ea718);
    assert(state.pending_mode_selection_8eae84 == before.pending_mode_selection_8eae84);
    assert(state.high_score_insert_rank_41f5a8 == before.high_score_insert_rank_41f5a8);
}

static void test_confirm_commits_selected_basic_mode(void)
{
    SpinWinHighscoreModeState state = make_state();
    SpinWinHighscoreModeResult result;

    state.basic_mode_index_8eaf50 = 2;
    state.action_result_41f5a0 = 1;
    state.pending_mode_selection_8eae84 = 7;
    result = spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_CONFIRM_BASIC_MODE, true);

    assert(result.status == SPINWIN_HIGHSCORE_MODE_APPLIED);
    assert(state.selected_mode_8ea718 == SPINWIN_HIGHSCORE_MODE_MEMORY);
    assert(state.action_result_41f5a0 == 0);
    assert(state.pending_mode_selection_8eae84 == 0);
    assert(result.transition_description_address == 0x00424394u);
    assert(result.sound_request_count == 2U);
}

static void test_marathon_selection_changes_mode_and_plays_sound(void)
{
    SpinWinHighscoreModeState state = make_state();
    SpinWinHighscoreModeResult result = spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_SELECT_MARATHON, true);

    assert(result.status == SPINWIN_HIGHSCORE_MODE_APPLIED);
    assert(state.action_result_41f5a0 == 1);
    assert(state.selected_mode_8ea718 == SPINWIN_HIGHSCORE_MODE_MARATHON);
    assert(result.transition_description_address == 0x00424518u);
    assert(result.sound_request_count == 1U);
    assert(state.high_score_insert_rank_41f5a8 == -1);
}

static void test_same_direct_mode_respects_nonzero_guard(void)
{
    SpinWinHighscoreModeState state = make_state();
    SpinWinHighscoreModeResult result;

    state.selected_mode_8ea718 = SPINWIN_HIGHSCORE_MODE_MARATHON;
    state.high_score_insert_rank_41f5a8 = 6;
    result = spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_SELECT_MARATHON, true);

    assert(result.status == SPINWIN_HIGHSCORE_MODE_NO_CHANGE);
    assert(state.action_result_41f5a0 == 1);
    assert(state.high_score_insert_rank_41f5a8 == 6);
    assert(!result.transition_requested);
    assert(result.sound_request_count == 0U);
}

static void test_same_direct_mode_restarts_when_guard_is_zero(void)
{
    SpinWinHighscoreModeState state = make_state();
    SpinWinHighscoreModeResult result;

    state.selected_mode_8ea718 = SPINWIN_HIGHSCORE_MODE_FORTUNE;
    state.mode_transition_guard_8ea714 = 0;
    result = spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_SELECT_FORTUNE, true);

    assert(result.status == SPINWIN_HIGHSCORE_MODE_APPLIED);
    assert(state.action_result_41f5a0 == 2);
    assert(result.transition_description_address == 0x004244B0u);
    assert(result.sound_request_count == 1U);
    assert(state.high_score_insert_rank_41f5a8 == -1);
}

static void test_unactivated_and_invalid_calls_do_not_mutate_state(void)
{
    SpinWinHighscoreModeState state = make_state();
    const SpinWinHighscoreModeState before = state;
    SpinWinHighscoreModeResult result;

    result = spinwin_highscore_mode_apply_action(
        &state, SPINWIN_HIGHSCORE_ACTION_SELECT_FORTUNE, false);
    assert(result.status == SPINWIN_HIGHSCORE_MODE_NO_CHANGE);
    assert(state.selected_mode_8ea718 == before.selected_mode_8ea718);
    assert(state.action_result_41f5a0 == before.action_result_41f5a0);

    result = spinwin_highscore_mode_apply_action(
        &state, (SpinWinHighscoreModeAction)99, true);
    assert(result.status == SPINWIN_HIGHSCORE_MODE_INVALID_ACTION);
    assert(state.selected_mode_8ea718 == before.selected_mode_8ea718);

    result = spinwin_highscore_mode_apply_action(
        NULL, SPINWIN_HIGHSCORE_ACTION_CYCLE_BASIC_MODE, true);
    assert(result.status == SPINWIN_HIGHSCORE_MODE_INVALID_ARGUMENT);
}

static void test_description_lookup_reports_guest_addresses(void)
{
    uint32_t guest_address = 0U;
    const char *description = spinwin_highscore_mode_description(
        SPINWIN_HIGHSCORE_MODE_FORTUNE, &guest_address);

    assert(description != NULL);
    assert(guest_address == 0x004244B0u);
    assert(description[0] == '\'');
    assert(spinwin_highscore_mode_description(5U, &guest_address) == NULL);
    assert(guest_address == 0U);
}

int main(void)
{
    test_cycle_basic_modes_and_requests_two_sounds();
    test_cycle_wraps_two_to_zero();
    test_signed_increment_behavior_is_preserved();
    test_confirm_is_ignored_when_action_result_is_zero();
    test_confirm_commits_selected_basic_mode();
    test_marathon_selection_changes_mode_and_plays_sound();
    test_same_direct_mode_respects_nonzero_guard();
    test_same_direct_mode_restarts_when_guard_is_zero();
    test_unactivated_and_invalid_calls_do_not_mutate_state();
    test_description_lookup_reports_guest_addresses();
    puts("spinwin_highscore_mode: 10 tests passed");
    return 0;
}
