#include "spinwin_screen_state_machine.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_named_screen_resolution(void)
{
    int32_t board = 99;
    assert(spinwin_screen_resolve_name("Loading", &board) == SPINWIN_SCREEN_LOADING);
    assert(spinwin_screen_resolve_name("tRiAl", &board) == SPINWIN_SCREEN_TRIAL);
    assert(spinwin_screen_resolve_name("Spin", &board) == SPINWIN_SCREEN_SPIN);
    assert(spinwin_screen_resolve_name("Title", &board) == SPINWIN_SCREEN_TITLE);
    assert(spinwin_screen_resolve_name("Prices", &board) == SPINWIN_SCREEN_PRICES);
    assert(board == 99);
}

static void test_game_name_parsing_and_fallback(void)
{
    int32_t board = 0;
    assert(spinwin_screen_resolve_name("Game01", &board) == SPINWIN_SCREEN_GAME);
    assert(board == 1);
    assert(spinwin_screen_resolve_name("Game12", &board) == SPINWIN_SCREEN_GAME);
    assert(board == 12);
    assert(spinwin_screen_resolve_name("Game99", &board) == SPINWIN_SCREEN_GAME);
    assert(board == 99);
    assert(spinwin_screen_resolve_name("Game", &board) == SPINWIN_SCREEN_GAME);
    assert(board == -1);
    assert(spinwin_screen_resolve_name("Nope", &board) == SPINWIN_SCREEN_GAME);
    assert(board == -1);
}

static void test_null_name_keeps_default_selector_and_board_index(void)
{
    int32_t board = 7;
    assert(spinwin_screen_resolve_name(NULL, &board) == SPINWIN_SCREEN_GAME);
    assert(board == 7);
}

static void test_game_name_parser_preserves_unvalidated_character_math(void)
{
    int32_t board = 0;
    (void)spinwin_screen_resolve_name("Gameab", &board);
    assert(board == ((int32_t)'a' * 10 + (int32_t)'b' - 0x210));
}

static void test_resource_pairs(void)
{
    SpinWinScreenResource r;
    assert(spinwin_screen_resource_count(SPINWIN_SCREEN_LOADING) == 1u);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_LOADING, 0u, &r));
    assert(strcmp(r.path, "Graphics/Loading.gfx") == 0);
    assert(r.handle_global == SPINWIN_SCREEN_PRIMARY_GFX_HANDLE_GLOBAL);

    assert(spinwin_screen_resource_count(SPINWIN_SCREEN_TRIAL) == 2u);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_TRIAL, 1u, &r));
    assert(strcmp(r.path, "Graphics/Trial2.gfx") == 0);
    assert(r.handle_global == SPINWIN_SCREEN_SECONDARY_GFX_HANDLE_GLOBAL);

    assert(spinwin_screen_resource_count(SPINWIN_SCREEN_GAME) == 2u);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_SPIN, 0u, &r));
    assert(strcmp(r.path, "Graphics/Backdrop.gfx") == 0);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_GAME, 1u, &r));
    assert(strcmp(r.path, "Graphics/Sprites.gfx") == 0);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_TITLE, 0u, &r));
    assert(strcmp(r.path, "Graphics/TitleBG.gfx") == 0);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_TITLE, 1u, &r));
    assert(strcmp(r.path, "Graphics/Title.gfx") == 0);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_PRICES, 0u, &r));
    assert(strcmp(r.path, "Graphics/PricesBG.gfx") == 0);
    assert(spinwin_screen_resource_at(SPINWIN_SCREEN_PRICES, 1u, &r));
    assert(strcmp(r.path, "Graphics/Prices.gfx") == 0);
    assert(spinwin_screen_resource_count(99) == 0u);
    assert(!spinwin_screen_resource_at(99, 0u, &r));
    assert(!spinwin_screen_resource_at(SPINWIN_SCREEN_GAME, 0u, NULL));
}

static void test_every_screen_entry_resets_four_shared_globals(void)
{
    static const uint32_t expected[] = {
        0x008EAD08u, 0x008EAC3Cu, 0x008EACE0u, 0x008EB1C0u
    };
    int32_t selector;
    for (selector = 0; selector <= 5; ++selector) {
        SpinWinScreenPlan p = spinwin_screen_entry_plan(selector, 1, 0);
        size_t i;
        assert(p.event_count >= 4u);
        for (i = 0u; i < 4u; ++i) {
            assert(p.events[i].type == SPINWIN_SCREEN_EVENT_RESET_GLOBAL);
            assert(p.events[i].address == expected[i]);
            assert(p.events[i].value == 0);
        }
    }
}

static void test_loading_entry_resets_only_loading_counter_after_shared_reset(void)
{
    SpinWinScreenPlan p = spinwin_screen_entry_plan(SPINWIN_SCREEN_LOADING, -1, 0);
    assert(p.event_count == 5u);
    assert(p.events[4].type == SPINWIN_SCREEN_EVENT_RESET_LOADING_COUNT);
    assert(p.events[4].address == SPINWIN_SCREEN_LOADING_COUNT_GLOBAL);
}

static void test_trial_entry_requests_trial_callback(void)
{
    SpinWinScreenPlan p = spinwin_screen_entry_plan(SPINWIN_SCREEN_TRIAL, -1, 0);
    assert(p.event_count == 5u);
    assert(p.events[4].type == SPINWIN_SCREEN_EVENT_CALL);
    assert(p.events[4].address == 0x00407FE0u);
}

static void test_title_and_prices_entry_call_order(void)
{
    SpinWinScreenPlan title = spinwin_screen_entry_plan(SPINWIN_SCREEN_TITLE, -1, 0);
    SpinWinScreenPlan prices = spinwin_screen_entry_plan(SPINWIN_SCREEN_PRICES, -1, 0);
    assert(title.event_count == 7u);
    assert(title.events[4].address == 0x004099A0u);
    assert(title.events[5].address == 0x00402390u);
    assert(title.events[6].address == 0x004023B0u);
    assert(prices.event_count == 7u);
    assert(prices.events[4].address == 0x00408310u);
    assert(prices.events[5].address == 0x00402390u);
    assert(prices.events[6].address == 0x004023B0u);
}

static void test_spin_entry_creates_shared_and_spin_graphic_objects(void)
{
    SpinWinScreenPlan p = spinwin_screen_entry_plan(SPINWIN_SCREEN_SPIN, 2, 0);
    assert(p.event_count == 7u);
    assert(p.events[4].type == SPINWIN_SCREEN_EVENT_CREATE_GRAPHIC_OBJECT);
    assert(p.events[4].address == SPINWIN_SCREEN_BASE_GFX_HANDLE_GLOBAL);
    assert(p.events[5].address == 0x00402390u);
    assert(p.events[6].type == SPINWIN_SCREEN_EVENT_CREATE_GRAPHIC_OBJECT);
    assert(p.events[6].address == SPINWIN_SCREEN_SPIN_GFX_HANDLE_GLOBAL);
    assert(p.events[6].argument0 == 0x43050000u);
    assert(p.events[6].argument1 == 0x43250000u);
}

static void test_game_entry_selects_one_of_twelve_board_handles(void)
{
    static const uint32_t expected[] = {
        0x008EACF4u, 0x008EAE88u, 0x008EAD18u, 0x008EA728u,
        0x008EA7BCu, 0x008EAC48u, 0x008EAD2Cu, 0x008EA744u,
        0x008EACE4u, 0x008EA724u, 0x008EA7B8u, 0x008EAC44u
    };
    int32_t board;
    for (board = 1; board <= 12; ++board) {
        SpinWinScreenPlan p = spinwin_screen_entry_plan(SPINWIN_SCREEN_GAME, board, 0);
        assert(p.event_count == 7u);
        assert(p.events[4].address == SPINWIN_SCREEN_BASE_GFX_HANDLE_GLOBAL);
        assert(p.events[5].address == 0x00402390u);
        assert(p.events[6].address == expected[board - 1]);
    }
}

static void test_game_entry_does_not_use_spin_fallback_for_invalid_board(void)
{
    SpinWinScreenPlan p = spinwin_screen_entry_plan(SPINWIN_SCREEN_GAME, -1, -1);
    assert(p.event_count == 6u);
    assert(p.events[4].type == SPINWIN_SCREEN_EVENT_CREATE_GRAPHIC_OBJECT);
    assert(p.events[5].type == SPINWIN_SCREEN_EVENT_CALL);
    assert(p.events[5].address == 0x00402390u);
}

static void test_spin_entry_uses_separate_8ead20_gate(void)
{
    SpinWinScreenPlan p = spinwin_screen_entry_plan(SPINWIN_SCREEN_SPIN, 12, -1);
    assert(p.event_count == 9u);
    assert(p.events[7].type == SPINWIN_SCREEN_EVENT_CALL);
    assert(p.events[7].address == 0x004023B0u);
    assert(p.events[8].type == SPINWIN_SCREEN_EVENT_RESET_GLOBAL);
    assert(p.events[8].address == SPINWIN_SCREEN_SPIN_INIT_GATE_GLOBAL);
    assert(p.events[8].address != SPINWIN_SCREEN_BOARD_INDEX_GLOBAL);
}

static void test_loading_step_waits_for_more_than_four_resources(void)
{
    SpinWinScreenPlan p = spinwin_screen_loading_step_plan(4, 0, 2000);
    assert(p.event_count == 0u);
}

static void test_loading_step_attempts_fmod_once_and_sets_gate_even_without_result(void)
{
    SpinWinScreenPlan p = spinwin_screen_loading_step_plan(5, 0, 1250);
    assert(p.event_count == 2u);
    assert(p.events[0].type == SPINWIN_SCREEN_EVENT_CALL);
    assert(p.events[0].address == 0x00401080u);
    assert(p.events[1].type == SPINWIN_SCREEN_EVENT_WRITE_GLOBAL);
    assert(p.events[1].address == SPINWIN_SCREEN_LOADING_INIT_GATE_GLOBAL);
    assert(p.events[1].value == -1);
}

static void test_loading_step_does_not_retry_nonzero_gate(void)
{
    SpinWinScreenPlan p = spinwin_screen_loading_step_plan(5, -1, 1250);
    assert(p.event_count == 0u);
}

static void test_loading_step_title_label_uses_strictly_greater_than_1250(void)
{
    SpinWinScreenPlan p = spinwin_screen_loading_step_plan(5, -1, 1251);
    assert(p.event_count == 1u);
    assert(p.events[0].type == SPINWIN_SCREEN_EVENT_SET_LABEL_RESOURCE);
    assert(p.events[0].address == SPINWIN_SCREEN_TITLE_LABEL_STRING);
    assert(p.events[0].argument0 == 0x004136B0u);
}

static void test_loading_step_preserves_init_before_title_label_order(void)
{
    SpinWinScreenPlan p = spinwin_screen_loading_step_plan(5, 0, 1251);
    assert(p.event_count == 3u);
    assert(p.events[0].address == 0x00401080u);
    assert(p.events[1].address == SPINWIN_SCREEN_LOADING_INIT_GATE_GLOBAL);
    assert(p.events[2].address == SPINWIN_SCREEN_TITLE_LABEL_STRING);
}

static void test_primary_frame_dispatch_order(void)
{
    SpinWinScreenPlan p = spinwin_screen_frame_primary_plan(SPINWIN_SCREEN_PRICES);
    assert(p.event_count == 4u);
    assert(p.events[0].type == SPINWIN_SCREEN_EVENT_INCREMENT_FRAME_COUNTER);
    assert(p.events[0].address == SPINWIN_SCREEN_FRAME_COUNTER_GLOBAL);
    assert(p.events[1].address == 0x0040A180u);
    assert(p.events[2].address == 0x004087E0u);
    assert(p.events[3].address == 0x00402440u);

    p = spinwin_screen_frame_primary_plan(SPINWIN_SCREEN_GAME);
    assert(p.event_count == 3u);
    assert(p.events[2].address == 0x00402440u);
}

static void test_secondary_frame_dispatch_order(void)
{
    SpinWinScreenPlan p = spinwin_screen_frame_secondary_plan(SPINWIN_SCREEN_TRIAL);
    assert(p.event_count == 1u);
    assert(p.events[0].address == 0x00408020u);

    p = spinwin_screen_frame_secondary_plan(SPINWIN_SCREEN_TITLE);
    assert(p.event_count == 3u);
    assert(p.events[0].address == 0x00409A00u);
    assert(p.events[1].address == 0x00403190u);
    assert(p.events[2].address == 0x004024B0u);

    p = spinwin_screen_frame_secondary_plan(SPINWIN_SCREEN_LOADING);
    assert(p.event_count == 1u);
    assert(p.events[0].address == 0x00407FA0u);
}

static void test_unknown_selector_has_only_shared_frame_work(void)
{
    SpinWinScreenPlan p = spinwin_screen_entry_plan(99, -1, 0);
    assert(p.event_count == 4u);
    p = spinwin_screen_frame_primary_plan(99);
    assert(p.event_count == 2u);
    p = spinwin_screen_frame_secondary_plan(99);
    assert(p.event_count == 0u);
}

int main(void)
{
    test_named_screen_resolution();
    test_game_name_parsing_and_fallback();
    test_null_name_keeps_default_selector_and_board_index();
    test_game_name_parser_preserves_unvalidated_character_math();
    test_resource_pairs();
    test_every_screen_entry_resets_four_shared_globals();
    test_loading_entry_resets_only_loading_counter_after_shared_reset();
    test_trial_entry_requests_trial_callback();
    test_title_and_prices_entry_call_order();
    test_spin_entry_creates_shared_and_spin_graphic_objects();
    test_game_entry_selects_one_of_twelve_board_handles();
    test_game_entry_does_not_use_spin_fallback_for_invalid_board();
    test_spin_entry_uses_separate_8ead20_gate();
    test_loading_step_waits_for_more_than_four_resources();
    test_loading_step_attempts_fmod_once_and_sets_gate_even_without_result();
    test_loading_step_does_not_retry_nonzero_gate();
    test_loading_step_title_label_uses_strictly_greater_than_1250();
    test_loading_step_preserves_init_before_title_label_order();
    test_primary_frame_dispatch_order();
    test_secondary_frame_dispatch_order();
    test_unknown_selector_has_only_shared_frame_work();
    puts("spinwin_screen_state_machine: 21 tests passed");
    return 0;
}
