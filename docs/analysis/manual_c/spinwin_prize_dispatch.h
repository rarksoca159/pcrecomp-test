#ifndef SPINWIN_PRIZE_DISPATCH_H
#define SPINWIN_PRIZE_DISPATCH_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_PRIZE_MODE_COUNT 5U
#define SPINWIN_PRIZE_SECTOR_COUNT 28U
#define SPINWIN_PRIZE_RESULT_COUNT 16U

typedef enum SpinWinPrizeDispatchResult {
    SPINWIN_PRIZE_DISPATCH_OK = 0,
    SPINWIN_PRIZE_DISPATCH_INVALID_ARGUMENT = 1,
    SPINWIN_PRIZE_DISPATCH_INVALID_MODE = 2,
    SPINWIN_PRIZE_DISPATCH_INVALID_SECTOR = 3
} SpinWinPrizeDispatchResult;

typedef struct SpinWinPrizeSelection {
    uint8_t result_code;
    const char *resource_basename;
    bool writes_auxiliary_selector;
    int32_t auxiliary_selector; /* Meaningful only when writes_* is true. */
} SpinWinPrizeSelection;

/*
 * Looks up the mode-specific result code for a normalized wheel sector and
 * maps it to the resource name selected by the original 16-way jump table.
 *
 * The source binary indexes the 28-entry mode table in reverse order. These
 * arrays are already stored in normalized sector order (0..27).
 *
 * This is analysis-only: it does not load the resource or invoke its callback.
 */
SpinWinPrizeDispatchResult spinwin_prize_selection_for_sector(
    uint32_t game_mode,
    int32_t normalized_sector,
    SpinWinPrizeSelection *selection);

#ifdef __cplusplus
}
#endif

#endif
