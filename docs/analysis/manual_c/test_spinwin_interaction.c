#include "spinwin_interaction.h"

#include <assert.h>
#include <stdint.h>

static SpinWinInteractionObject object_at(
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    SpinWinInteractionObject object = {0};
    object.x = x;
    object.y = y;
    object.width = width;
    object.height = height;
    return object;
}

int main(void)
{
    SpinWinInteractionObject low = object_at(10, 10, 20, 20);
    SpinWinInteractionObject high = object_at(15, 15, 20, 20);
    SpinWinInteractionObject *objects[SPINWIN_INTERACTION_OBJECT_COUNT] = {0};
    objects[2] = &low;
    objects[29] = &high;

    /* Higher slot wins when hit rectangles overlap. */
    assert(spinwin_hit_test(objects, 16, 16) == &high);
    assert(spinwin_hit_test(objects, 11, 11) == &low);

    /* Right and bottom edges are excluded. */
    assert(spinwin_hit_test(objects, 35, 20) == NULL);
    assert(spinwin_hit_test(objects, 20, 35) == NULL);

    uint8_t keys[SPINWIN_KEY_COUNT] = {0};
    keys[13] = 1;
    keys[14] = 2;
    keys[15] = 3;
    spinwin_advance_key_states(keys);
    assert(keys[13] == 2);
    assert(keys[14] == 2);
    assert(keys[15] == 0);
    assert(!spinwin_is_new_key_press(keys, 13, false, false));

    keys[13] = 1;
    assert(spinwin_is_new_key_press(keys, 13, false, false));
    assert(!spinwin_is_new_key_press(keys, 13, true, false));
    assert(!spinwin_is_new_key_press(keys, 13, false, true));
    assert(!spinwin_is_new_key_press(keys, SPINWIN_KEY_COUNT, false, false));

    SpinWinClipBounds bounds = {0, 0, 99, 99};
    spinwin_update_clip_bounds(&bounds, 80, 60, -1, 5, 100, 70);
    assert(bounds.left == 0);   /* Negative edge ignored. */
    assert(bounds.top == 5);
    assert(bounds.right == 79); /* Clamped to client width - 1. */
    assert(bounds.bottom == 59);

    return 0;
}
