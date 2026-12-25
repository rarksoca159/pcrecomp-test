#include "spinwin_activity_catalog.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_catalog_entries(void)
{
    static const uint32_t callbacks[] = {
        UINT32_C(0x00404C90), UINT32_C(0x00404F80),
        UINT32_C(0x00405290), UINT32_C(0x00405930),
        UINT32_C(0x00406180), UINT32_C(0x004064A0),
        UINT32_C(0x00406BA0), UINT32_C(0x00406F20),
        UINT32_C(0x00407270), UINT32_C(0x00407370),
        UINT32_C(0x00407480), UINT32_C(0x004075A0)
    };
    size_t count = 0U;
    size_t i;
    const SpinWinActivityInfo *catalog = spinwin_activity_catalog(&count);

    CHECK(catalog != NULL);
    CHECK(count == 12U);
    for (i = 0U; i < count; ++i) {
        char expected_name[7];

        (void)snprintf(expected_name, sizeof(expected_name), "Game%02u",
                       (unsigned)(i + 1U));
        CHECK(strcmp(catalog[i].resource_basename, expected_name) == 0);
        CHECK(catalog[i].callback_address == callbacks[i]);
        CHECK(catalog[i].short_label != NULL);
    }

    CHECK(catalog[0].kind == SPINWIN_ACTIVITY_MINIGAME);
    CHECK(catalog[3].instruction_text != NULL);
    CHECK(strstr(catalog[3].instruction_text, "4000 CREDITS") != NULL);
    CHECK(catalog[4].instruction_text != NULL);
    CHECK(strstr(catalog[4].instruction_text, "2000 CREDITS") != NULL);
    CHECK(catalog[8].kind == SPINWIN_ACTIVITY_SPIN_REWARD);
    CHECK(catalog[9].kind == SPINWIN_ACTIVITY_BONUS_PRIZE_PICK);
    CHECK(catalog[9].selected_directly_by_wheel == 0U);
    CHECK(catalog[10].kind == SPINWIN_ACTIVITY_DOUBLE_PRIZE);
    CHECK(catalog[11].kind == SPINWIN_ACTIVITY_MATCHING_DOORS);
    CHECK(catalog[11].alternate_instruction_text != NULL);
    return 0;
}

static int test_find_by_game_number(void)
{
    const SpinWinActivityInfo *entry;

    CHECK(spinwin_activity_find(0U) == NULL);
    CHECK(spinwin_activity_find(13U) == NULL);

    entry = spinwin_activity_find(4U);
    CHECK(entry != NULL);
    CHECK(strcmp(entry->resource_basename, "Game04") == 0);
    CHECK(strcmp(entry->short_label, "Horse Race") == 0);
    CHECK(entry->callback_address == UINT32_C(0x00405930));

    entry = spinwin_activity_find(12U);
    CHECK(entry != NULL);
    CHECK(entry->kind == SPINWIN_ACTIVITY_MATCHING_DOORS);
    return 0;
}

int main(void)
{
    CHECK(test_catalog_entries() == 0);
    CHECK(test_find_by_game_number() == 0);
    puts("SpinWin activity-catalog tests: PASS");
    return 0;
}
