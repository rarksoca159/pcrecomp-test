#include "spinwin_prize_dispatch.h"

#include <stddef.h>

static const uint8_t k_result_by_mode[SPINWIN_PRIZE_MODE_COUNT]
                                     [SPINWIN_PRIZE_SECTOR_COUNT] = {
    /* Mode 0: Original Classic. */
    {
        2U, 7U, 3U, 1U, 15U, 0U, 12U, 9U,
        2U, 5U, 1U, 11U, 3U, 6U, 1U, 13U,
        0U, 10U, 3U, 15U, 14U, 9U, 1U, 8U,
        2U, 4U, 0U, 6U
    },
    /* Mode 1: Stairway. */
    {
        7U, 14U, 3U, 3U, 5U, 9U, 3U, 3U,
        4U, 10U, 2U, 2U, 6U, 12U, 2U, 2U,
        8U, 15U, 1U, 1U, 9U, 10U, 1U, 1U,
        11U, 13U, 0U, 0U
    },
    /* Mode 2: Memory. */
    {
        0U, 1U, 2U, 3U, 2U, 1U, 0U, 1U,
        2U, 3U, 2U, 1U, 0U, 13U, 0U, 1U,
        2U, 3U, 2U, 1U, 0U, 1U, 2U, 3U,
        2U, 1U, 0U, 13U
    },
    /* Mode 3: Marathon (same table as Original Classic). */
    {
        2U, 7U, 3U, 1U, 15U, 0U, 12U, 9U,
        2U, 5U, 1U, 11U, 3U, 6U, 1U, 13U,
        0U, 10U, 3U, 15U, 14U, 9U, 1U, 8U,
        2U, 4U, 0U, 6U
    },
    /* Mode 4: Fortune. */
    {
        7U, 0U, 10U, 2U, 3U, 2U, 6U, 0U,
        5U, 2U, 11U, 0U, 9U, 1U, 10U, 3U,
        14U, 0U, 15U, 1U, 6U, 2U, 5U, 1U,
        11U, 2U, 9U, 1U
    }
};

typedef struct PrizeResultMapping {
    const char *resource_basename;
    bool writes_auxiliary_selector;
    int32_t auxiliary_selector;
} PrizeResultMapping;

static const PrizeResultMapping k_result_mapping[SPINWIN_PRIZE_RESULT_COUNT] = {
    {"Game12", true,  0}, /* Result 0. */
    {"Game12", true,  1}, /* Result 1. */
    {"Game12", true,  2}, /* Result 2. */
    {"Game12", true,  3}, /* Result 3. */
    {"Game01", false, 0}, /* Result 4. */
    {"Game02", false, 0}, /* Result 5. */
    {"Game03", false, 0}, /* Result 6. */
    {"Game04", false, 0}, /* Result 7. */
    {"Game05", false, 0}, /* Result 8. */
    {"Game06", false, 0}, /* Result 9. */
    {"Game07", false, 0}, /* Result 10. */
    {"Game08", false, 0}, /* Result 11. */
    {"Game09", true,  0}, /* Result 12. */
    {"Game09", true,  1}, /* Result 13. */
    {"Game09", true,  2}, /* Result 14. */
    {"Game11", false, 0}  /* Result 15. */
};

SpinWinPrizeDispatchResult spinwin_prize_selection_for_sector(
    uint32_t game_mode,
    int32_t normalized_sector,
    SpinWinPrizeSelection *selection)
{
    uint8_t result_code;
    const PrizeResultMapping *mapping;

    if (selection == NULL) {
        return SPINWIN_PRIZE_DISPATCH_INVALID_ARGUMENT;
    }
    if (game_mode >= SPINWIN_PRIZE_MODE_COUNT) {
        return SPINWIN_PRIZE_DISPATCH_INVALID_MODE;
    }
    if (normalized_sector < 0 ||
        normalized_sector >= (int32_t)SPINWIN_PRIZE_SECTOR_COUNT) {
        return SPINWIN_PRIZE_DISPATCH_INVALID_SECTOR;
    }

    result_code = k_result_by_mode[game_mode][(uint32_t)normalized_sector];
    if (result_code >= SPINWIN_PRIZE_RESULT_COUNT) {
        return SPINWIN_PRIZE_DISPATCH_INVALID_SECTOR;
    }

    mapping = &k_result_mapping[result_code];
    selection->result_code = result_code;
    selection->resource_basename = mapping->resource_basename;
    selection->writes_auxiliary_selector =
        mapping->writes_auxiliary_selector;
    selection->auxiliary_selector = mapping->auxiliary_selector;
    return SPINWIN_PRIZE_DISPATCH_OK;
}
