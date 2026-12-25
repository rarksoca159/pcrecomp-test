#ifndef SPINWIN_ACTIVITY_CATALOG_H
#define SPINWIN_ACTIVITY_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SpinWinActivityKind {
    SPINWIN_ACTIVITY_MINIGAME = 0,
    SPINWIN_ACTIVITY_SPIN_REWARD = 1,
    SPINWIN_ACTIVITY_BONUS_PRIZE_PICK = 2,
    SPINWIN_ACTIVITY_DOUBLE_PRIZE = 3,
    SPINWIN_ACTIVITY_MATCHING_DOORS = 4
} SpinWinActivityKind;

typedef struct SpinWinActivityInfo {
    const char *resource_basename;
    uint32_t callback_address;
    SpinWinActivityKind kind;
    const char *short_label; /* Analysis label, not an original title. */
    const char *instruction_text;
    const char *alternate_instruction_text;
    uint32_t instruction_address;
    uint32_t alternate_instruction_address;
    uint8_t selected_directly_by_wheel;
} SpinWinActivityInfo;

const SpinWinActivityInfo *spinwin_activity_catalog(size_t *count);
const SpinWinActivityInfo *spinwin_activity_find(uint32_t game_number);

#ifdef __cplusplus
}
#endif

#endif
