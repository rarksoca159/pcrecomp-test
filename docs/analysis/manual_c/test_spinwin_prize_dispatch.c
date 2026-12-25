#include "spinwin_prize_dispatch.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static const uint8_t k_expected[SPINWIN_PRIZE_MODE_COUNT]
                               [SPINWIN_PRIZE_SECTOR_COUNT] = {
    {
        2U, 7U, 3U, 1U, 15U, 0U, 12U, 9U,
        2U, 5U, 1U, 11U, 3U, 6U, 1U, 13U,
        0U, 10U, 3U, 15U, 14U, 9U, 1U, 8U,
        2U, 4U, 0U, 6U
    },
    {
        7U, 14U, 3U, 3U, 5U, 9U, 3U, 3U,
        4U, 10U, 2U, 2U, 6U, 12U, 2U, 2U,
        8U, 15U, 1U, 1U, 9U, 10U, 1U, 1U,
        11U, 13U, 0U, 0U
    },
    {
        0U, 1U, 2U, 3U, 2U, 1U, 0U, 1U,
        2U, 3U, 2U, 1U, 0U, 13U, 0U, 1U,
        2U, 3U, 2U, 1U, 0U, 1U, 2U, 3U,
        2U, 1U, 0U, 13U
    },
    {
        2U, 7U, 3U, 1U, 15U, 0U, 12U, 9U,
        2U, 5U, 1U, 11U, 3U, 6U, 1U, 13U,
        0U, 10U, 3U, 15U, 14U, 9U, 1U, 8U,
        2U, 4U, 0U, 6U
    },
    {
        7U, 0U, 10U, 2U, 3U, 2U, 6U, 0U,
        5U, 2U, 11U, 0U, 9U, 1U, 10U, 3U,
        14U, 0U, 15U, 1U, 6U, 2U, 5U, 1U,
        11U, 2U, 9U, 1U
    }
};

static const char *expected_resource(uint8_t result_code)
{
    static const char *const names[SPINWIN_PRIZE_RESULT_COUNT] = {
        "Game12", "Game12", "Game12", "Game12",
        "Game01", "Game02", "Game03", "Game04",
        "Game05", "Game06", "Game07", "Game08",
        "Game09", "Game09", "Game09", "Game11"
    };

    return names[result_code];
}

static int test_all_mode_sector_entries(void)
{
    uint32_t mode;
    int32_t sector;

    for (mode = 0U; mode < SPINWIN_PRIZE_MODE_COUNT; ++mode) {
        for (sector = 0; sector < (int32_t)SPINWIN_PRIZE_SECTOR_COUNT;
             ++sector) {
            SpinWinPrizeSelection selection;

            CHECK(spinwin_prize_selection_for_sector(
                      mode, sector, &selection) == SPINWIN_PRIZE_DISPATCH_OK);
            CHECK(selection.result_code == k_expected[mode][sector]);
            CHECK(selection.result_code < SPINWIN_PRIZE_RESULT_COUNT);
            CHECK(strcmp(selection.resource_basename,
                         expected_resource(selection.result_code)) == 0);
        }
    }

    /* The executable copies the same source table for modes 0 and 3. */
    CHECK(memcmp(k_expected[0], k_expected[3],
                 sizeof(k_expected[0])) == 0);
    return 0;
}

static int test_auxiliary_selector_write_rules(void)
{
    SpinWinPrizeSelection selection;
    int32_t sector;

    /* Result codes 0..3 set selectors 0..3. */
    for (sector = 0; sector < 4; ++sector) {
        CHECK(spinwin_prize_selection_for_sector(2U, sector, &selection) ==
              SPINWIN_PRIZE_DISPATCH_OK);
        CHECK(selection.result_code == (uint8_t)sector);
        CHECK(selection.writes_auxiliary_selector);
        CHECK(selection.auxiliary_selector == sector);
    }

    /* Memory mode includes result 13, which maps to Game09 / selector 1. */
    CHECK(spinwin_prize_selection_for_sector(2U, 13, &selection) ==
          SPINWIN_PRIZE_DISPATCH_OK);
    CHECK(selection.result_code == 13U);
    CHECK(strcmp(selection.resource_basename, "Game09") == 0);
    CHECK(selection.writes_auxiliary_selector);
    CHECK(selection.auxiliary_selector == 1);

    /* Result 15 selects Game11 but leaves the selector unchanged. */
    CHECK(spinwin_prize_selection_for_sector(0U, 4, &selection) ==
          SPINWIN_PRIZE_DISPATCH_OK);
    CHECK(selection.result_code == 15U);
    CHECK(strcmp(selection.resource_basename, "Game11") == 0);
    CHECK(!selection.writes_auxiliary_selector);

    /* Ordinary graphic results do not write the transient selector. */
    CHECK(spinwin_prize_selection_for_sector(0U, 25, &selection) ==
          SPINWIN_PRIZE_DISPATCH_OK);
    CHECK(selection.result_code == 4U);
    CHECK(strcmp(selection.resource_basename, "Game01") == 0);
    CHECK(!selection.writes_auxiliary_selector);
    return 0;
}

static int test_invalid_arguments_and_ranges(void)
{
    SpinWinPrizeSelection selection;

    CHECK(spinwin_prize_selection_for_sector(0U, 0, NULL) ==
          SPINWIN_PRIZE_DISPATCH_INVALID_ARGUMENT);
    CHECK(spinwin_prize_selection_for_sector(5U, 0, &selection) ==
          SPINWIN_PRIZE_DISPATCH_INVALID_MODE);
    CHECK(spinwin_prize_selection_for_sector(0U, -1, &selection) ==
          SPINWIN_PRIZE_DISPATCH_INVALID_SECTOR);
    CHECK(spinwin_prize_selection_for_sector(0U, 28, &selection) ==
          SPINWIN_PRIZE_DISPATCH_INVALID_SECTOR);
    return 0;
}

int main(void)
{
    CHECK(test_all_mode_sector_entries() == 0);
    CHECK(test_auxiliary_selector_write_rules() == 0);
    CHECK(test_invalid_arguments_and_ranges() == 0);
    puts("SpinWin prize-dispatch tests: PASS");
    return 0;
}
