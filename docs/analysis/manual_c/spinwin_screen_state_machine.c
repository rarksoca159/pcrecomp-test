#include "spinwin_screen_state_machine.h"

#include <string.h>

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

static const SpinWinScreenResource loading_resources[] = {
    {"Graphics/Loading.gfx", SPINWIN_SCREEN_PRIMARY_GFX_HANDLE_GLOBAL}
};
static const SpinWinScreenResource trial_resources[] = {
    {"Graphics/Trial.gfx", SPINWIN_SCREEN_PRIMARY_GFX_HANDLE_GLOBAL},
    {"Graphics/Trial2.gfx", SPINWIN_SCREEN_SECONDARY_GFX_HANDLE_GLOBAL}
};
static const SpinWinScreenResource shared_game_resources[] = {
    {"Graphics/Backdrop.gfx", SPINWIN_SCREEN_PRIMARY_GFX_HANDLE_GLOBAL},
    {"Graphics/Sprites.gfx", SPINWIN_SCREEN_SECONDARY_GFX_HANDLE_GLOBAL}
};
static const SpinWinScreenResource title_resources[] = {
    {"Graphics/TitleBG.gfx", SPINWIN_SCREEN_PRIMARY_GFX_HANDLE_GLOBAL},
    {"Graphics/Title.gfx", SPINWIN_SCREEN_SECONDARY_GFX_HANDLE_GLOBAL}
};
static const SpinWinScreenResource prices_resources[] = {
    {"Graphics/PricesBG.gfx", SPINWIN_SCREEN_PRIMARY_GFX_HANDLE_GLOBAL},
    {"Graphics/Prices.gfx", SPINWIN_SCREEN_SECONDARY_GFX_HANDLE_GLOBAL}
};

static const uint32_t board_gfx_handle_globals[12] = {
    0x008EACF4u, 0x008EAE88u, 0x008EAD18u, 0x008EA728u,
    0x008EA7BCu, 0x008EAC48u, 0x008EAD2Cu, 0x008EA744u,
    0x008EACE4u, 0x008EA724u, 0x008EA7B8u, 0x008EAC44u
};

static unsigned char ascii_lower(unsigned char c)
{
    if (c >= (unsigned char)'A' && c <= (unsigned char)'Z')
        return (unsigned char)(c + ((unsigned char)'a' - (unsigned char)'A'));
    return c;
}

static bool ascii_equal_case_insensitive(const char *a, const char *b)
{
    if (a == NULL || b == NULL)
        return false;
    while (*a != '\0' && *b != '\0') {
        if (ascii_lower((unsigned char)*a) !=
            ascii_lower((unsigned char)*b))
            return false;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

int32_t spinwin_screen_resolve_name(
    const char *resource_name,
    int32_t *board_index)
{
    int32_t selector = SPINWIN_SCREEN_GAME;
    size_t length;

    if (resource_name == NULL)
        return selector;

    if (ascii_equal_case_insensitive(resource_name, "Loading"))
        selector = SPINWIN_SCREEN_LOADING;
    if (ascii_equal_case_insensitive(resource_name, "Trial"))
        selector = SPINWIN_SCREEN_TRIAL;
    if (ascii_equal_case_insensitive(resource_name, "Spin"))
        selector = SPINWIN_SCREEN_SPIN;
    if (ascii_equal_case_insensitive(resource_name, "Title"))
        selector = SPINWIN_SCREEN_TITLE;
    if (ascii_equal_case_insensitive(resource_name, "Prices"))
        selector = SPINWIN_SCREEN_PRICES;

    if (selector == SPINWIN_SCREEN_GAME && board_index != NULL) {
        length = strlen(resource_name);
        *board_index = -1;
        if (length >= 6u) {
            const int32_t tens = (int32_t)(int8_t)resource_name[4];
            const int32_t ones = (int32_t)(int8_t)resource_name[5];
            *board_index = tens * 10 + ones - 0x210;
        }
    }

    return selector;
}

size_t spinwin_screen_resource_count(int32_t screen_selector)
{
    switch (screen_selector) {
    case SPINWIN_SCREEN_LOADING:
        return ARRAY_COUNT(loading_resources);
    case SPINWIN_SCREEN_TRIAL:
        return ARRAY_COUNT(trial_resources);
    case SPINWIN_SCREEN_SPIN:
    case SPINWIN_SCREEN_GAME:
        return ARRAY_COUNT(shared_game_resources);
    case SPINWIN_SCREEN_TITLE:
        return ARRAY_COUNT(title_resources);
    case SPINWIN_SCREEN_PRICES:
        return ARRAY_COUNT(prices_resources);
    default:
        return 0u;
    }
}

bool spinwin_screen_resource_at(
    int32_t screen_selector,
    size_t index,
    SpinWinScreenResource *resource)
{
    const SpinWinScreenResource *resources = NULL;
    size_t count = 0u;

    if (resource == NULL)
        return false;

    switch (screen_selector) {
    case SPINWIN_SCREEN_LOADING:
        resources = loading_resources;
        count = ARRAY_COUNT(loading_resources);
        break;
    case SPINWIN_SCREEN_TRIAL:
        resources = trial_resources;
        count = ARRAY_COUNT(trial_resources);
        break;
    case SPINWIN_SCREEN_SPIN:
    case SPINWIN_SCREEN_GAME:
        resources = shared_game_resources;
        count = ARRAY_COUNT(shared_game_resources);
        break;
    case SPINWIN_SCREEN_TITLE:
        resources = title_resources;
        count = ARRAY_COUNT(title_resources);
        break;
    case SPINWIN_SCREEN_PRICES:
        resources = prices_resources;
        count = ARRAY_COUNT(prices_resources);
        break;
    default:
        return false;
    }

    if (index >= count)
        return false;
    *resource = resources[index];
    return true;
}

static void add_event(
    SpinWinScreenPlan *plan,
    SpinWinScreenEventType type,
    uint32_t address,
    int32_t value,
    uint32_t argument0,
    uint32_t argument1)
{
    SpinWinScreenEvent *event;

    if (plan->event_count >= SPINWIN_SCREEN_MAX_EVENTS)
        return;
    event = &plan->events[plan->event_count++];
    event->type = type;
    event->address = address;
    event->value = value;
    event->argument0 = argument0;
    event->argument1 = argument1;
}

static void add_call(SpinWinScreenPlan *plan, uint32_t function_address)
{
    add_event(plan, SPINWIN_SCREEN_EVENT_CALL, function_address, 0, 0u, 0u);
}

static void add_graphic_object_request(
    SpinWinScreenPlan *plan,
    uint32_t handle_global,
    uint32_t x_bits,
    uint32_t y_bits)
{
    add_event(plan, SPINWIN_SCREEN_EVENT_CREATE_GRAPHIC_OBJECT,
              handle_global, 0, x_bits, y_bits);
}

SpinWinScreenPlan spinwin_screen_entry_plan(
    int32_t screen_selector,
    int32_t board_index,
    int32_t spin_init_gate_8ead20)
{
    static const uint32_t entry_reset_globals[] = {
        0x008EAD08u, 0x008EAC3Cu, 0x008EACE0u, 0x008EB1C0u
    };
    SpinWinScreenPlan plan = {0};
    size_t i;

    for (i = 0u; i < ARRAY_COUNT(entry_reset_globals); ++i) {
        add_event(&plan, SPINWIN_SCREEN_EVENT_RESET_GLOBAL,
                  entry_reset_globals[i], 0, 0u, 0u);
    }

    switch (screen_selector) {
    case SPINWIN_SCREEN_LOADING:
        add_event(&plan, SPINWIN_SCREEN_EVENT_RESET_LOADING_COUNT,
                  SPINWIN_SCREEN_LOADING_COUNT_GLOBAL, 0, 0u, 0u);
        break;
    case SPINWIN_SCREEN_TRIAL:
        add_call(&plan, 0x00407FE0u);
        break;
    case SPINWIN_SCREEN_PRICES:
        add_call(&plan, 0x00408310u);
        add_call(&plan, 0x00402390u);
        add_call(&plan, 0x004023B0u);
        break;
    case SPINWIN_SCREEN_TITLE:
        add_call(&plan, 0x004099A0u);
        add_call(&plan, 0x00402390u);
        add_call(&plan, 0x004023B0u);
        break;
    case SPINWIN_SCREEN_SPIN:
    case SPINWIN_SCREEN_GAME:
        add_graphic_object_request(&plan, SPINWIN_SCREEN_BASE_GFX_HANDLE_GLOBAL,
                                   0u, 0u);
        add_call(&plan, 0x00402390u);
        if (screen_selector == SPINWIN_SCREEN_SPIN) {
            add_graphic_object_request(&plan, SPINWIN_SCREEN_SPIN_GFX_HANDLE_GLOBAL,
                                       0x43050000u, 0x43250000u);
            if (spin_init_gate_8ead20 == -1) {
                add_call(&plan, 0x004023B0u);
                add_event(&plan, SPINWIN_SCREEN_EVENT_RESET_GLOBAL,
                          SPINWIN_SCREEN_SPIN_INIT_GATE_GLOBAL, 0, 0u, 0u);
            }
        } else if (board_index >= 1 && board_index <= 12) {
            add_graphic_object_request(
                &plan, board_gfx_handle_globals[(size_t)board_index - 1u],
                0x43050000u, 0x43250000u);
        }
        break;
    default:
        break;
    }

    return plan;
}

SpinWinScreenPlan spinwin_screen_loading_step_plan(
    int32_t completed_resource_count,
    int32_t loading_init_gate_8eacdc,
    int32_t frame_time_8ed618)
{
    SpinWinScreenPlan plan = {0};

    if (completed_resource_count <= 4)
        return plan;

    if (loading_init_gate_8eacdc == 0) {
        add_call(&plan, 0x00401080u);
        add_event(&plan, SPINWIN_SCREEN_EVENT_WRITE_GLOBAL,
                  SPINWIN_SCREEN_LOADING_INIT_GATE_GLOBAL, -1, 0u, 0u);
    }

    if (frame_time_8ed618 > 1250) {
        add_event(&plan, SPINWIN_SCREEN_EVENT_SET_LABEL_RESOURCE,
                  SPINWIN_SCREEN_TITLE_LABEL_STRING, 0,
                  0x004136B0u, 0u);
    }

    return plan;
}

SpinWinScreenPlan spinwin_screen_frame_primary_plan(
    int32_t screen_selector)
{
    SpinWinScreenPlan plan = {0};

    add_event(&plan, SPINWIN_SCREEN_EVENT_INCREMENT_FRAME_COUNTER,
              SPINWIN_SCREEN_FRAME_COUNTER_GLOBAL, 1, 0u, 0u);
    add_call(&plan, 0x0040A180u);

    switch (screen_selector) {
    case SPINWIN_SCREEN_LOADING:
        add_call(&plan, 0x00407F60u);
        break;
    case SPINWIN_SCREEN_TRIAL:
        add_call(&plan, 0x0040A900u);
        break;
    case SPINWIN_SCREEN_PRICES:
        add_call(&plan, 0x004087E0u);
        add_call(&plan, 0x00402440u);
        break;
    case SPINWIN_SCREEN_TITLE:
        add_call(&plan, 0x004099F0u);
        add_call(&plan, 0x00402440u);
        break;
    case SPINWIN_SCREEN_SPIN:
    case SPINWIN_SCREEN_GAME:
        add_call(&plan, 0x00402440u);
        break;
    default:
        break;
    }

    return plan;
}

SpinWinScreenPlan spinwin_screen_frame_secondary_plan(
    int32_t screen_selector)
{
    SpinWinScreenPlan plan = {0};

    switch (screen_selector) {
    case SPINWIN_SCREEN_LOADING:
        add_call(&plan, 0x00407FA0u);
        break;
    case SPINWIN_SCREEN_TRIAL:
        add_call(&plan, 0x00408020u);
        break;
    case SPINWIN_SCREEN_PRICES:
        add_call(&plan, 0x004088D0u);
        add_call(&plan, 0x00403190u);
        add_call(&plan, 0x004024B0u);
        break;
    case SPINWIN_SCREEN_TITLE:
        add_call(&plan, 0x00409A00u);
        add_call(&plan, 0x00403190u);
        add_call(&plan, 0x004024B0u);
        break;
    case SPINWIN_SCREEN_SPIN:
    case SPINWIN_SCREEN_GAME:
        add_call(&plan, 0x00403190u);
        add_call(&plan, 0x004024B0u);
        break;
    default:
        break;
    }

    return plan;
}
