#ifndef SPINWIN_SCREEN_STATE_MACHINE_H
#define SPINWIN_SCREEN_STATE_MACHINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_SCREEN_LOADING 0
#define SPINWIN_SCREEN_TRIAL 1
#define SPINWIN_SCREEN_SPIN 2
#define SPINWIN_SCREEN_GAME 3
#define SPINWIN_SCREEN_TITLE 4
#define SPINWIN_SCREEN_PRICES 5

#define SPINWIN_SCREEN_SELECTOR_GLOBAL 0x008EAC50u
#define SPINWIN_SCREEN_BOARD_INDEX_GLOBAL 0x008EAD1Cu
#define SPINWIN_SCREEN_SPIN_INIT_GATE_GLOBAL 0x008EAD20u
#define SPINWIN_SCREEN_LOADING_COUNT_GLOBAL 0x008EADCCu
#define SPINWIN_SCREEN_LOADING_INIT_GATE_GLOBAL 0x008EACDCu
#define SPINWIN_SCREEN_FRAME_COUNTER_GLOBAL 0x008EA7B4u
#define SPINWIN_SCREEN_LOADING_FRAME_TIME_GLOBAL 0x008ED618u
#define SPINWIN_SCREEN_TITLE_LABEL_STRING 0x00423A0Cu

#define SPINWIN_SCREEN_PRIMARY_GFX_HANDLE_GLOBAL 0x008EA710u
#define SPINWIN_SCREEN_SECONDARY_GFX_HANDLE_GLOBAL 0x008EA600u
#define SPINWIN_SCREEN_BASE_GFX_HANDLE_GLOBAL 0x008EA720u
#define SPINWIN_SCREEN_SPIN_GFX_HANDLE_GLOBAL 0x008EAC2Cu

#define SPINWIN_SCREEN_MAX_EVENTS 24u

typedef struct SpinWinScreenResource {
    const char *path;
    uint32_t handle_global;
} SpinWinScreenResource;

typedef enum SpinWinScreenEventType {
    SPINWIN_SCREEN_EVENT_RESET_GLOBAL = 0,
    SPINWIN_SCREEN_EVENT_RESET_LOADING_COUNT = 1,
    SPINWIN_SCREEN_EVENT_CALL = 2,
    SPINWIN_SCREEN_EVENT_CREATE_GRAPHIC_OBJECT = 3,
    SPINWIN_SCREEN_EVENT_INCREMENT_FRAME_COUNTER = 4,
    SPINWIN_SCREEN_EVENT_WRITE_GLOBAL = 5,
    SPINWIN_SCREEN_EVENT_SET_LABEL_RESOURCE = 6
} SpinWinScreenEventType;

typedef struct SpinWinScreenEvent {
    SpinWinScreenEventType type;
    uint32_t address;
    int32_t value;
    uint32_t argument0;
    uint32_t argument1;
} SpinWinScreenEvent;

typedef struct SpinWinScreenPlan {
    size_t event_count;
    SpinWinScreenEvent events[SPINWIN_SCREEN_MAX_EVENTS];
} SpinWinScreenPlan;

/* Mirrors sub_00407E60. A null name leaves board_index unchanged. */
int32_t spinwin_screen_resolve_name(
    const char *resource_name,
    int32_t *board_index);

/* Mirrors the file selection portion of sub_0040A500. */
size_t spinwin_screen_resource_count(int32_t screen_selector);
bool spinwin_screen_resource_at(
    int32_t screen_selector,
    size_t index,
    SpinWinScreenResource *resource);

/* Mirrors the ordered side effects of sub_0040A600 after name resolution. */
SpinWinScreenPlan spinwin_screen_entry_plan(
    int32_t screen_selector,
    int32_t board_index,
    int32_t spin_init_gate_8ead20);

/* Deferred loading/FMOD/title-label gate inside sub_00407F60. */
SpinWinScreenPlan spinwin_screen_loading_step_plan(
    int32_t completed_resource_count,
    int32_t loading_init_gate_8eacdc,
    int32_t frame_time_8ed618);

/* First frame phase: sub_0040A890. */
SpinWinScreenPlan spinwin_screen_frame_primary_plan(
    int32_t screen_selector);

/* Second frame phase: sub_0040A910 callback dispatch only. */
SpinWinScreenPlan spinwin_screen_frame_secondary_plan(
    int32_t screen_selector);

#ifdef __cplusplus
}
#endif

#endif
