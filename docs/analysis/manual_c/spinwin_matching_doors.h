#ifndef SPINWIN_MATCHING_DOORS_H
#define SPINWIN_MATCHING_DOORS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_MATCHING_DOORS_COUNT 16U
#define SPINWIN_MATCHING_DOORS_PAIRS 8U
#define SPINWIN_MATCHING_DOORS_SHUFFLE_SWAPS 128U
#define SPINWIN_MATCHING_DOORS_RANDOM_COUNT \
    (SPINWIN_MATCHING_DOORS_SHUFFLE_SWAPS * 2U)
#define SPINWIN_MATCHING_DOORS_SPECIAL_SPIN_VALUE 2U
#define SPINWIN_MATCHING_DOORS_MODE_MEMORY 2U
#define SPINWIN_MATCHING_DOORS_MODE_FORTUNE 4U

typedef enum SpinWinMatchingDoorsStatus {
    SPINWIN_MATCHING_DOORS_OK = 0,
    SPINWIN_MATCHING_DOORS_INVALID_ARGUMENT = 1,
    SPINWIN_MATCHING_DOORS_INVALID_MODE = 2,
    SPINWIN_MATCHING_DOORS_INVALID_RANDOM = 3
} SpinWinMatchingDoorsStatus;

typedef enum SpinWinMatchingDoorsPickResult {
    SPINWIN_MATCHING_DOORS_PICK_INVALID_ARGUMENT = -1,
    SPINWIN_MATCHING_DOORS_PICK_OUT_OF_RANGE = 1,
    SPINWIN_MATCHING_DOORS_PICK_ALREADY_PROCESSED = 2,
    SPINWIN_MATCHING_DOORS_PICK_WAIT_FOR_RESOLUTION = 3,
    SPINWIN_MATCHING_DOORS_PICK_FIRST = 4,
    SPINWIN_MATCHING_DOORS_PICK_MATCH_PENDING = 5,
    SPINWIN_MATCHING_DOORS_PICK_MISMATCH_PENDING = 6,
    SPINWIN_MATCHING_DOORS_PICK_FINISHED = 7
} SpinWinMatchingDoorsPickResult;

typedef enum SpinWinMatchingDoorsPairResult {
    SPINWIN_MATCHING_DOORS_PAIR_INVALID = -1,
    SPINWIN_MATCHING_DOORS_PAIR_NONE = 0,
    SPINWIN_MATCHING_DOORS_PAIR_MATCH = 1,
    SPINWIN_MATCHING_DOORS_PAIR_MISMATCH = 2
} SpinWinMatchingDoorsPairResult;

typedef enum SpinWinMatchingDoorsResolveResult {
    SPINWIN_MATCHING_DOORS_RESOLVE_INVALID = -1,
    SPINWIN_MATCHING_DOORS_RESOLVE_NO_PENDING_PAIR = 0,
    SPINWIN_MATCHING_DOORS_RESOLVE_MISMATCH_CLEARED = 1,
    SPINWIN_MATCHING_DOORS_RESOLVE_MATCH_KEPT = 2,
    SPINWIN_MATCHING_DOORS_RESOLVE_GAME_COMPLETED = 3
} SpinWinMatchingDoorsResolveResult;

typedef enum SpinWinMatchingDoorsOption {
    SPINWIN_MATCHING_DOORS_OPTION_SPINS = 0,
    SPINWIN_MATCHING_DOORS_OPTION_CREDITS = 1,
    SPINWIN_MATCHING_DOORS_OPTION_OTHER = 2
} SpinWinMatchingDoorsOption;

typedef enum SpinWinMatchingDoorsOptionUpdate {
    SPINWIN_MATCHING_DOORS_OPTION_INVALID = -1,
    SPINWIN_MATCHING_DOORS_OPTION_IDLE = 0,
    SPINWIN_MATCHING_DOORS_OPTION_COUNTING = 1,
    SPINWIN_MATCHING_DOORS_OPTION_APPLIED = 2
} SpinWinMatchingDoorsOptionUpdate;

typedef struct SpinWinMatchingDoorsState {
    uint32_t mode;

    /* Original global 0x008EA75C: 16 shuffled matching identities. */
    uint32_t value[SPINWIN_MATCHING_DOORS_COUNT];

    /* Original global 0x008EAF08: 0=available, UINT32_MAX=processed/open. */
    uint32_t position_state[SPINWIN_MATCHING_DOORS_COUNT];

    /* Original object +0xD0 and +0xD4; -1 means no current selection. */
    int32_t first_index;
    int32_t second_index;

    /* Original object +0xCC; 3 in Memory mode, 8 in other modes. */
    int32_t mismatch_counter;

    uint32_t matched_pairs;
    SpinWinMatchingDoorsPairResult pending_pair;
    uint8_t bonus_spin_pair_found;
    uint8_t finished;

    /* Original object +0xC4/+0xC8 three-option selection and timer. */
    int32_t selected_option;
    uint32_t option_timer;
    uint8_t option_reward_applied;
} SpinWinMatchingDoorsState;

/*
 * Creates the original 0,0,1,1,...,7,7 deck and performs 128 independent
 * random pair swaps. In Memory (2) and Fortune (4), positions 4 and 5 are
 * replaced by the special matching value 13 before shuffling.
 *
 * random_units contains 256 values in [0,1), consumed as 128 index pairs.
 */
SpinWinMatchingDoorsStatus spinwin_matching_doors_init(
    SpinWinMatchingDoorsState *state,
    uint32_t mode,
    const double random_units[SPINWIN_MATCHING_DOORS_RANDOM_COUNT]);

/* Selects one board position after the original UI hit-test. */
SpinWinMatchingDoorsPickResult spinwin_matching_doors_pick(
    SpinWinMatchingDoorsState *state,
    uint32_t position);

/*
 * Completes the original pair-reveal delay:
 * - a match remains permanently processed;
 * - a mismatch is returned to the hidden state and decrements +0xCC.
 *
 * When the eighth pair is matched, the game completes. If value 2 was among
 * the matched pairs, extra_spins is set to 2 (the original transient
 * Game09 selector is 1, meaning two extra spins).
 */
SpinWinMatchingDoorsResolveResult spinwin_matching_doors_resolve_pair(
    SpinWinMatchingDoorsState *state,
    uint32_t *extra_spins);

/* Count positions whose original processed-state DWORD is still zero. */
uint32_t spinwin_matching_doors_remaining(
    const SpinWinMatchingDoorsState *state);

/*
 * Starts one of the original three bottom-option controls after hit-testing.
 * Options 0 and 1 use timer 0x2FF; option 2 uses timer 0x1FF.
 */
SpinWinMatchingDoorsStatus spinwin_matching_doors_select_option(
    SpinWinMatchingDoorsState *state,
    SpinWinMatchingDoorsOption option);

/*
 * Advances the option timer by one event-1 update. At timer 0x100:
 * option 0 adds three ordinary spins except in Fortune mode (4);
 * option 1 adds mode-dependent credits (2,500 / 1,500 / 3,500);
 * option 2 has no numeric award in this branch.
 */
SpinWinMatchingDoorsOptionUpdate spinwin_matching_doors_update_option(
    SpinWinMatchingDoorsState *state,
    uint32_t *spins_remaining,
    uint32_t *credits,
    uint32_t *awarded_spins,
    uint32_t *awarded_credits);

#ifdef __cplusplus
}
#endif

#endif
