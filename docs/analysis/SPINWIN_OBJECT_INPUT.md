# Spin & Win — pointer hit-testing and interaction objects

> Manual C-level reconstruction from the original PE and matching recomp output. This is analysis documentation, not recovered original source, not Ghidra output, and not part of the Android build. Descriptive variable names are introduced for readability; the guest addresses remain visible.

## 1. A 32-entry object table

The table starts at guest address `0x008EC6D4` and contains 32 four-byte object pointers:

```c
void *g_interaction_objects[32]; /* guest base: 0x008EC6D4 */
```

The hit-test helper `sub_0040AB20(x, y)` starts at slot 31 and scans down toward slot 0. It therefore checks higher-numbered entries first. The first object whose rectangle contains the point is returned; if no object matches, it returns NULL.

The object rectangle uses four 32-bit fields:

| Object offset | Observed use | Interpretation |
|---:|---|---|
| `+0x10` | left-edge comparison | X |
| `+0x14` | top-edge comparison | Y |
| `+0x18` | added to X | width |
| `+0x1C` | added to Y | height |

The hit test is half-open: it accepts `x >= left` and `x < left + width`, plus `y >= top` and `y < top + height`.

### Readable reconstruction of `sub_0040AB20`

```c
/* Inferred name: find the topmost registered interaction object at x,y. */
void *find_interaction_object(int x, int y)
{
    for (int slot = 31; slot >= 0; --slot) {
        InteractionObject *object = g_interaction_objects[slot];
        if (object == NULL)
            continue;

        int left   = object->x;
        int top    = object->y;
        int right  = left + object->width;
        int bottom = top + object->height;

        if (x < left || x >= right)
            continue;
        if (y < top || y >= bottom)
            continue;

        return object;
    }

    return NULL;
}
```

The field names in the reconstruction are inferred from the arithmetic and the hit-test comparisons. The 32-entry count, scan direction, table base, field offsets, and rectangle comparisons are directly visible in the lifted function.

## 2. Updating the current interaction target: `sub_0040AB80`

This routine reads several global pointer/state values, preserves them into related globals, and then decides whether to run the hit test:

1. It copies the value at `0x008EC768` to `0x008EC410`.
2. It snapshots `0x008EC490` at `0x008EC6D0`.
3. It copies the left-button state at `0x008ED554` into `0x008EC768`.
4. It copies the right-button state at `0x008ECB84` into `0x008EC490`.
5. If the pending pointer at `0x008EC754` is nonzero, it takes precedence and is copied to `0x008EC48C`.
6. Otherwise, if any of the copied state values are nonzero, it leaves the current target unchanged.
7. Only when those state values are all zero does it call `sub_0040AB20(mouse_x, mouse_y)`, using the current cursor coordinates at `0x008ECB88` and `0x008ECB8C`, and stores the result at `0x008EC48C`.

Readable shape:

```c
/* Inferred role: refresh the current pointer target when no transition is pending. */
void update_interaction_target(void)
{
    void *pending_object = g_pending_object_8EC754;
    uint32_t previous_state = g_pointer_state_8EC768;
    uint32_t previous_left_state = g_left_state_8ED554;
    uint32_t previous_right_state = g_right_state_8ECB84;
    void *previous_object = g_current_object_8EC490;

    g_previous_state_8EC410 = previous_state;
    g_previous_object_8EC6D0 = previous_object;
    g_pointer_state_8EC768 = previous_left_state;
    g_current_object_8EC490 = (void *)(uintptr_t)previous_right_state;

    if (pending_object != NULL) {
        g_current_target_8EC48C = pending_object;
        return;
    }

    if (previous_state != 0 ||
        previous_left_state != 0 ||
        previous_object != NULL ||
        previous_right_state != 0) {
        return;
    }

    g_current_target_8EC48C =
        find_interaction_object(g_mouse_x_8ECB88, g_mouse_y_8ECB8C);
}
```

This is a C-shaped summary, not a replacement implementation. In particular, several guest words have mixed pointer/state use; their precise types should not be fixed until all writers and readers are traced. The exact stores and branch gating are the authoritative evidence.

## 3. Per-frame object-list processing: `sub_0040B940`

The frame coordinator calls `sub_0040B940` after `sub_00413670`. This function:

- calls `sub_0040AB80` to update the current pointer target;
- copies the 32 pointers at `0x008EC6D4` to a local 32-entry snapshot;
- chooses between `sub_0040EE20` and `sub_0040EE30` based on guest flag `0x008EC30C`;
- iterates the snapshot and ignores null entries or objects whose field at `+0x04` is null;
- reads the object's rectangle fields at `+0x10`, `+0x14`, `+0x18`, and `+0x1C`, converts X/Y/width/height to inclusive right/bottom values, and sends those bounds to `sub_0040D310`;
- compares each object pointer with the active pointer at `0x008EC30C`; on a mismatch, it calls the two state helpers and an object vtable function, then clears the object's field at `+0x08`;
- calls `sub_0040ABF0` and clears `0x008EC758` before returning.

That is enough to identify an object/interaction update pass, but not enough to claim it is a sprite manager, UI widget manager, or gameplay entity manager. Those are plausible interpretations, not established symbols.

### Rectangle-bound accumulator

`sub_0040D310(left, top, right, bottom)` updates four global bounds:

- ignores negative left and top values;
- stores left at `0x008ECCC0`;
- stores top at `0x008ECF1C`;
- clamps right to `client_width - 1` and stores it at `0x008ECE78`;
- clamps bottom to `client_height - 1` and stores it at `0x008ECF40`.

`sub_0040D370()` resets the four bounds to the full client rectangle. The two functions appear to manage a current clipping/viewport rectangle; the exact downstream consumer has not yet been traced.

## 4. Interaction-state helpers

Two tiny functions set or clear a global flag:

```c
void set_interaction_blocked(void)   { g_interaction_blocked_8ECB80 = -1; }
void clear_interaction_blocked(void) { g_interaction_blocked_8ECB80 = 0; }
```

These are the observed bodies of `sub_0040EE20` and `sub_0040EE30`. The name “blocked” is descriptive rather than original.

`sub_0040EE60(key)` returns false when either `0x008ECB80` is nonzero or text-input mode `0x008ED564` is nonzero. Otherwise it returns `-1` when `key_state[key] == 1`, and zero for other states. This is consistent with a key-down edge query, but downstream use should be traced before assigning a public name.

Readable shape:

```c
/* Inferred role: ask whether key has a fresh down transition. */
int is_new_key_press(unsigned key)
{
    if (g_interaction_blocked_8ECB80 != 0)
        return 0;
    if (g_text_input_mode_8ED564 != 0)
        return 0;

    return g_key_state_8ECD74[key] == 1 ? -1 : 0;
}
```

## 5. Why this area matters for feature work

This is the first subsystem so far that exposes a concrete, editable game interaction model instead of only the operating-system shell:

- the object table defines which objects can be selected by pointer;
- object rectangles define their hit areas;
- scan order defines which overlapping object wins;
- the current-target global remembers the selected/hovered candidate;
- left/right button and key-state values gate when the target is refreshed;
- the frame loop consumes the state separately from the window-message handlers.

A feature such as changing click priority, adding an interactive object, changing its hit area, or altering keyboard edge behavior should be investigated here. Preserve the table ordering and state-transition behavior until the full consumers are understood.
