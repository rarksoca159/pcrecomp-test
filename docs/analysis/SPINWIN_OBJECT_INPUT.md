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
    uint32_t pending_word = g_word_8EC754;
    uint32_t previous_word_8EC768 = g_word_8EC768;
    uint32_t left_state = g_left_state_8ED554;
    uint32_t previous_word_8EC490 = g_word_8EC490;
    uint32_t right_state = g_right_state_8ECB84;

    g_word_8EC410 = previous_word_8EC768;
    g_word_8EC6D0 = previous_word_8EC490;
    g_word_8EC768 = left_state;
    g_word_8EC490 = right_state;

    if (pending_word != 0) {
        g_current_target_8EC48C = (void *)(uintptr_t)pending_word;
        return;
    }

    if (previous_word_8EC768 != 0 ||
        left_state != 0 ||
        previous_word_8EC490 != 0 ||
        right_state != 0) {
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
- initializes `0x008ECB80` to -1 when `0x008EC30C` is nonzero, otherwise clears it to zero;
- iterates the snapshot in ascending slot order and skips null entries or objects whose `+0x04` registration field is zero;
- sends each object's `+0x10/+0x14/+0x18/+0x1C` rectangle to `sub_0040D310`, using inclusive right/bottom coordinates (`x + width - 1`, `y + height - 1`);
- compares each object with `0x008EC30C`: when they match, it clears `0x008ECB80` before calling the first function in the object's vtable and sets it to -1 after the callback; when they do not match, it calls the vtable function without toggling that global;
- clears the object's `+0x08` field after its callback, then calls `sub_0040D370` to restore the full-client clip rectangle;
- calls `sub_0040ABF0` to copy the cursor coordinates to `0x008EC75C/0x008EC760`, then clears `0x008EC758` before returning.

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


## 6. Object initialization, registration and removal

`sub_0040B480` initializes the base 0x38-byte portion of an object. It writes vtable pointer `0x0041D434` at `+0x00` and clears DWORD fields from `+0x04` through `+0x34`. The first method pointer in that default vtable is `0x0040B840`. `sub_0040B4C0` only restores the vtable pointer.

`sub_0040B4D0(object, x, y, width, height)` writes the rectangle after clamping negative x/y to zero and moving the rectangle back inside the client dimensions when `x + width` or `y + height` reaches or exceeds the client edge. Width and height are retained. If object `+0x04` is zero, it inserts the pointer into the first empty slot in the 32-entry registry, writes -1 to `+0x04` and `+0x08`, then calls `sub_0040B5C0`. If `+0x04` is already nonzero, it updates the rectangle and still calls the ordering helper without inserting a duplicate.

`sub_0040B5C0` scans adjacent registry slots. When the previous slot holds the target object and the next slot is occupied, it swaps the two pointers; repeated iterations move the target to the end of the contiguous occupied region. Because hit testing scans the registry in reverse, this also makes the most recently raised object win overlapping pointer tests.

`sub_0040B570` clears every slot that equals the object pointer, makes one forward pass moving the next occupied pointer left when its preceding slot is empty, then writes zero to object `+0x04`. Normal registry contents are contiguous and unique; with malformed duplicate/gapped data, the literal one-pass loop can leave a gap. It does not free storage or clear the `+0x08` field.

## 7. Readable C reconstruction

The analysis-only module `manual_c/spinwin_ui_manager.c` exposes `spinwin_ui_object_initialize`, `spinwin_ui_object_register`, `spinwin_ui_registry_move_object_to_end`, `spinwin_ui_object_unregister`, and `spinwin_ui_manager_build_dispatch_plan`. The frame-dispatch plan uses a caller-supplied snapshot and logical object descriptors; it reports callback entry addresses, clip bounds, lock-state changes, and guest-field writes without invoking function pointers or modifying guest memory.

Strict-C11 tests cover base initialization, first-free registration, rectangle clamping, reordering, a full registry, unregistration, callback snapshot ordering, registered-field gating, clip reset, focused-object lock changes, cursor snapshot writes, and interaction-gate reset.


## 8. Constructor families and vtables

The common base initializer is `sub_0040B480`. It writes `0x0041D434` to object `+0x00`, then clears DWORDs `+0x04` through `+0x34`. The first entry at vtable `0x0041D434` is `0x0040B840`. Derived constructor bodies call this initializer and replace `+0x00` with their own vtable pointer.

The following class families have a verified constructor body and vtable first-method address. Labels are descriptive IDs, not recovered original class names.

| Static object / family | Constructor wrapper → body | Vtable | Virtual method(s) recorded | Registration/open path |
|---|---:|---:|---:|---:|
| `0x008EAD88`, glyph-0x46 info panel | `0x00403870` → `0x004038B0` | `0x0041D25C` | `0x004038D0` | `sub_00403D60`, bounds `(166,153,309,174)` |
| `0x008EAC58`, glyph-0x51 notice panel | `0x00403D90` → `0x00403DD0` | `0x0041D290` | `0x00403DF0`, `0x00403FC0` | `sub_00403F30`, bounds `(166,149,309,182)` |
| `0x008EADD8`, glyph-0x47 title-row panel | `0x00403F60` → `0x00403FA0` | `0x0041D294` | `0x00403FC0` | `sub_00404340`, bounds `(166,165,309,151)` |
| `0x008EC418`, unnamed static family | `0x0040ADD0` → `0x0040ADF0` | `0x0041D428` | `0x0040AE50` | Constructor initializes a secondary member at `+0x44` through `sub_0040CCC0`; zeroes `+0x40` |
| `0x008EC498`, unnamed static family | `0x0040B170` → `0x0040B190` | `0x0041D42C` | `0x0040B1B0` | Static constructor wrapper |
| `0x008EC1D0`, unnamed static family | `0x0040B2C0` → `0x0040B2E0` | `0x0041D430` | `0x0040B300` | Static constructor wrapper |
| Caller-provided base object | — → `0x0040B480` | `0x0041D434` | `0x0040B840` | Shared object base initializer |
| `0x008EEEA0`, full-client root object | `0x00413E90` → `0x00413EE0` | `0x0041D464` | `0x00413F00` | Registered during startup at `0x00414173` using the current client width and height |

Two popup details matter for callback routing:

- `sub_00403D60` registers `0x008EAD88`. The object's first vtable entry is `0x004038D0`; it is not `0x00403DF0`. This glyph-0x46 callback uses the transition progress field at `+0x40`.
- `sub_00403F30` registers `0x008EAC58`. The first vtable entry is `0x00403DF0`; a second entry at vtable `+0x04` is `0x00403FC0`. The separate glyph-0x47 title-row object is at `0x008EADD8`, uses vtable `0x0041D294`, and is registered by `sub_00404340`. The notice and title-row callbacks use progress `+0x38`.

`sub_0040B880` invokes the first DWORD in each object's vtable. The additional `0x00403FC0` entry in vtable `0x0041D290` is recorded as a second method address; this catalog does not claim the generic frame loop invokes that second entry.

The analysis-only `manual_c/spinwin_ui_constructor_catalog.c` stores these verified relationships in eight descriptors. Its API supports lookup by family and indexed enumeration. The strict-C11 tests check the three popup families, the non-popup static families, and each vtable entry without touching guest memory.
