#ifndef SPINWIN_INTERACTION_H
#define SPINWIN_INTERACTION_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_INTERACTION_OBJECT_COUNT 32u
#define SPINWIN_KEY_COUNT 256u

/*
 * Recovered guest-object fields used by sub_0040AB20.
 * The original type name is unavailable. The first 0x10 bytes are unknown.
 */
typedef struct SpinWinInteractionObject {
    uint8_t unknown_00[0x10];
    int32_t x;       /* guest offset +0x10 */
    int32_t y;       /* guest offset +0x14 */
    int32_t width;   /* guest offset +0x18 */
    int32_t height;  /* guest offset +0x1C */
} SpinWinInteractionObject;

/* Recovered four guest clipping-bound values written by sub_0040D310. */
typedef struct SpinWinClipBounds {
    int32_t left;    /* guest global 0x008ECCC0 */
    int32_t top;     /* guest global 0x008ECF1C */
    int32_t right;   /* guest global 0x008ECE78 */
    int32_t bottom;  /* guest global 0x008ECF40 */
} SpinWinClipBounds;

/*
 * Recovered from sub_0040AB20.
 * Scans slots 31 down to 0 and returns the first rectangle containing x,y.
 * Object rectangle semantics are [x, x+width) by [y, y+height).
 */
SpinWinInteractionObject *spinwin_hit_test(
    SpinWinInteractionObject *const objects[SPINWIN_INTERACTION_OBJECT_COUNT],
    int32_t x,
    int32_t y);

/*
 * Recovered from the key-state pass in sub_0040F000:
 *   1 (new press) -> 2 (held)
 *   3 (new release) -> 0 (inactive)
 * Other values are preserved.
 */
void spinwin_advance_key_states(uint8_t key_state[SPINWIN_KEY_COUNT]);

/*
 * Recovered from sub_0040EE60. The guest helper returns -1 for a fresh
 * key-down and 0 otherwise. This portable wrapper returns bool.
 */
bool spinwin_is_new_key_press(
    const uint8_t key_state[SPINWIN_KEY_COUNT],
    unsigned key,
    bool interaction_blocked,
    bool text_input_mode);

/*
 * Recovered from sub_0040D310. Negative edges are ignored; right/bottom
 * edges are clamped to the client rectangle's last valid coordinate.
 */
void spinwin_update_clip_bounds(
    SpinWinClipBounds *bounds,
    int32_t client_width,
    int32_t client_height,
    int32_t left,
    int32_t top,
    int32_t right,
    int32_t bottom);

#ifdef __cplusplus
}
#endif

#endif
