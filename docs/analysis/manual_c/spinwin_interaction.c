#include "spinwin_interaction.h"

#include <stddef.h>

_Static_assert(offsetof(SpinWinInteractionObject, x) == 0x10,
               "SpinWin object x offset must match the guest layout");
_Static_assert(offsetof(SpinWinInteractionObject, y) == 0x14,
               "SpinWin object y offset must match the guest layout");
_Static_assert(offsetof(SpinWinInteractionObject, width) == 0x18,
               "SpinWin object width offset must match the guest layout");
_Static_assert(offsetof(SpinWinInteractionObject, height) == 0x1C,
               "SpinWin object height offset must match the guest layout");

SpinWinInteractionObject *spinwin_hit_test(
    SpinWinInteractionObject *const objects[SPINWIN_INTERACTION_OBJECT_COUNT],
    int32_t x,
    int32_t y)
{
    if (objects == NULL)
        return NULL;

    /* The original loop checks the highest-numbered slot first. */
    for (int slot = (int)SPINWIN_INTERACTION_OBJECT_COUNT - 1; slot >= 0; --slot) {
        SpinWinInteractionObject *object = objects[slot];
        if (object == NULL)
            continue;

        /* Widen before adding to avoid undefined signed overflow in C. */
        const int64_t left = object->x;
        const int64_t top = object->y;
        const int64_t right = left + (int64_t)object->width;
        const int64_t bottom = top + (int64_t)object->height;

        if ((int64_t)x < left || (int64_t)x >= right)
            continue;
        if ((int64_t)y < top || (int64_t)y >= bottom)
            continue;

        return object;
    }

    return NULL;
}

void spinwin_advance_key_states(uint8_t key_state[SPINWIN_KEY_COUNT])
{
    if (key_state == NULL)
        return;

    for (unsigned key = 0; key < SPINWIN_KEY_COUNT; ++key) {
        if (key_state[key] == 1u)
            key_state[key] = 2u;
        else if (key_state[key] == 3u)
            key_state[key] = 0u;
    }
}

bool spinwin_is_new_key_press(
    const uint8_t key_state[SPINWIN_KEY_COUNT],
    unsigned key,
    bool interaction_blocked,
    bool text_input_mode)
{
    if (key_state == NULL || key >= SPINWIN_KEY_COUNT)
        return false;
    if (interaction_blocked || text_input_mode)
        return false;

    return key_state[key] == 1u;
}

void spinwin_update_clip_bounds(
    SpinWinClipBounds *bounds,
    int32_t client_width,
    int32_t client_height,
    int32_t left,
    int32_t top,
    int32_t right,
    int32_t bottom)
{
    if (bounds == NULL)
        return;

    if (left >= 0)
        bounds->left = left;
    if (top >= 0)
        bounds->top = top;

    if (right >= 0 && client_width > 0) {
        const int32_t maximum = client_width - 1;
        bounds->right = right < maximum ? right : maximum;
    }

    if (bottom >= 0 && client_height > 0) {
        const int32_t maximum = client_height - 1;
        bounds->bottom = bottom < maximum ? bottom : maximum;
    }
}
