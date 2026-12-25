# Spin & Win — frame input polling and relative mouse input

> Manual C-level reconstruction from the supplied Windows PE and the matching instruction-level recomp output. This is not original source and not Ghidra output. Guest global names below are descriptive aliases introduced for readability; original source symbols are not available.

## 1. Where this code runs

The active path in the main loop calls these routines in this order:

```c
uint32_t frame_start = sub_0040F3B0();

sub_004141E0();
sub_0040E9C0_or_sub_0040E9F0();
sub_0040F000();   /* cursor sample + key state / text input */
sub_0040EC40();   /* additional pointer/coordinate processing */
sub_0040ED90();   /* relative cursor delta and recentering */
```

The names in this sequence describe roles inferred from the API calls and data flow. The original binary does not contain these C symbol names.

## 2. Cursor sampling and keyboard-state transition: `sub_0040F000`

The routine first calls `GetCursorPos`. If the call succeeds and guest global `0x008ED55C` is zero, it also calls `ScreenToClient(hwnd, &point)`. It then stores the resulting coordinates:

- `0x008ECB88` receives `POINT.x`.
- `0x008ECB8C` receives `POINT.y`.

When `0x008ED55C` is nonzero, the observed path keeps the screen coordinates instead of converting them to client coordinates. The meaning of this mode flag is still unconfirmed.

Next it clears `0x008ECE7C`, then selects one of two keyboard-processing paths based on `0x008ED564`.

### Ordinary key-state path

When `0x008ED564 == 0`, the routine scans all 256 byte entries beginning at `0x008ECD74`:

- value 1 is changed to 2;
- value 3 is changed to 0;
- all other values are left unchanged.

This proves that key-down and key-up messages create transient states that the frame loop consumes. A likely interpretation is `1 = newly pressed`, `2 = held`, `3 = newly released`, and `0 = inactive`; the writer/transition logic supports that interpretation, but every downstream reader still needs inspection before those names are treated as a formal API.

### Text / callback path

When `0x008ED564 != 0`, the routine instead processes pending flags and key presses:

1. If `0x008ECD81 == 1`, call `sub_0040EFD0(0)`, clear the flag, and return.
2. Otherwise, if `0x008ECD8F == 1`, call `sub_0040EFD0(-1)`, clear the flag, and return.
3. Otherwise, if `0x008ECD7C == 1`, decrement the current text length at `0x008ECEF0` when nonzero, write a null terminator at the new end of the buffer `0x008ECF48`, clear the flag, and return. This behaves like a backspace request.
4. Otherwise, scan the 256 key-state bytes. For each entry equal to 1, clear that key entry, check that the text buffer has room, and call `sub_0040EF10(key_index)` to translate the key. A printable character is appended at the current text length, followed by a null terminator, and the length is incremented.

The exact meanings of the two callback flags `0x008ECD81` and `0x008ECD8F` are not yet known. Their calls and clear-on-consume behavior are directly visible, so the reconstruction retains them as raw flags.

### C-shaped reconstruction

```c
/* Inferred role: sample mouse coordinates and consume input state. */
void sample_frame_input(void)
{
    POINT cursor;

    if (GetCursorPos(&cursor)) {
        if (g_mode_8ED55C == 0)
            ScreenToClient(g_main_hwnd_8ECBA4, &cursor);

        g_mouse_x_8ECB88 = cursor.x;
        g_mouse_y_8ECB8C = cursor.y;
    }

    g_key_state_changed_8ECE7C = 0;

    if (g_text_input_mode_8ED564 == 0) {
        for (unsigned key = 0; key < 256; ++key) {
            uint8_t *state = &g_key_state_8ECD74[key];

            if (*state == 1)
                *state = 2;

            if (*state == 3)
                *state = 0;
        }
        return;
    }

    if (g_callback_flag_8ECD81 == 1) {
        sub_0040EFD0(0);
        g_callback_flag_8ECD81 = 0;
        return;
    }

    if (g_callback_flag_8ECD8F == 1) {
        sub_0040EFD0(-1);
        g_callback_flag_8ECD8F = 0;
        return;
    }

    if (g_backspace_flag_8ECD7C == 1) {
        if (g_text_length_8ECEF0 != 0) {
            --g_text_length_8ECEF0;
            g_text_buffer_8ECF48[g_text_length_8ECEF0] = '\0';
        }
        g_backspace_flag_8ECD7C = 0;
        return;
    }

    for (unsigned key = 0; key < 256; ++key) {
        if (g_key_state_8ECD74[key] != 1)
            continue;

        g_key_state_8ECD74[key] = 0;

        if (g_text_length_8ECEF0 >= g_text_capacity_8ECE74 - 1)
            continue;

        int translated = sub_0040EF10(key);
        if (translated < 0x20 || translated > g_character_limit_8ECEEC)
            continue;

        g_text_buffer_8ECF48[g_text_length_8ECEF0++] =
            (char)translated;
        g_text_buffer_8ECF48[g_text_length_8ECEF0] = '\0';
    }
}
```

This is a readable reconstruction of the observed branch structure. The global aliases and the names `g_text_input_mode`, `g_backspace_flag`, and `g_character_limit` are inferred labels, not recovered symbols.

## 3. Key-to-character conversion: `sub_0040EF10`

The helper uses these imported Windows APIs:

- `GetKeyboardLayout(0)`
- `GetKeyboardState(key_state)`
- `MapVirtualKeyExA(...)`
- `ToAsciiEx(...)`

It uses the active keyboard layout, the current 256-byte keyboard state, and the virtual-key index supplied by the caller to obtain an ASCII/ANSI character result. The caller uses the low byte of the return value as the candidate character, rejects control characters below `0x20`, applies the upper bound at `0x008ECEEC`, and appends accepted bytes to the buffer at `0x008ECF48`.

The helper returns zero when keyboard-state translation fails or no usable character is produced. This is the part of the code that turns key presses into text rather than merely maintaining the pressed-key array.

## 4. Relative mouse input and cursor recentering: `sub_0040ED90`

This routine runs only when `0x008ECE88 != 0`. The sequence is:

1. Call `GetCursorPos(&point)`.
2. Call `ScreenToClient(hwnd, &point)`.
3. Calculate the center of the client area using half of the stored client width `0x008ECBA8` and height `0x008ECE84`.
4. Store the cursor offset from the center:
   - `0x008ECF34 = point.x - client_width / 2`
   - `0x008ECF30 = point.y - client_height / 2`
5. Replace the point with the client-area center.
6. Call `ClientToScreen(hwnd, &point)`.
7. Call `SetCursorPos(point.x, point.y)` to move the host cursor back to that center position.

### Readable reconstruction

```c
/* Inferred role: read a relative mouse delta, then recenter the OS cursor. */
void sample_relative_mouse(void)
{
    if (g_relative_mouse_enabled_8ECE88 == 0)
        return;

    POINT point;
    GetCursorPos(&point);
    ScreenToClient(g_main_hwnd_8ECBA4, &point);

    int center_x = g_client_width_8ECBA8 / 2;
    int center_y = g_client_height_8ECE84 / 2;

    g_mouse_delta_x_8ECF34 = point.x - center_x;
    g_mouse_delta_y_8ECF30 = point.y - center_y;

    point.x = center_x;
    point.y = center_y;

    ClientToScreen(g_main_hwnd_8ECBA4, &point);
    SetCursorPos(point.x, point.y);
}
```

The original code handles signed dimensions explicitly when dividing by two. The normal positive-window-size case is represented by the ordinary integer divisions above.

This is strong evidence of a relative-mouse mode: movement is captured as a delta from the window center while the visible system cursor is continuously returned to the center.

## 5. Other coordinate processing: `sub_0040EC40`

This helper also uses `GetCursorPos` and `SetCursorPos`. It reads client dimensions and several floating-point globals, computes pointer-relative values, clamps one integer-backed value between bounds at `0x008ECCBC` and `0x008ECF28`, then updates floating-point state using constants at `0x008ECF3C`, `0x008ECCB8`, and `0x008ECCAC`.

The helper's role is clearly pointer/cursor processing, but its higher-level purpose (for example, a particular camera, aim, or drag behavior) is not proven by the current evidence. Keep it under its address name until the consumers of those globals are traced.

## 6. What this makes editable

There are now three distinct layers that should not be mixed:

1. **Window event capture** — `sub_0040F660` maps Win32 messages to key/mouse state and capture flags. See [SPINWIN_INPUT.md](SPINWIN_INPUT.md).
2. **Per-frame input consumption** — `sub_0040F000` consumes key transitions, pointer coordinates, callbacks, and text input.
3. **Relative pointer update** — `sub_0040ED90` produces mouse deltas and recenters the OS cursor; `sub_0040EC40` adds a separate, not-yet-named pointer transform.

A clean replacement can preserve these boundaries as normal C functions. Do not remove the existing generated code until the replacement has been compared against the original behavior and checked in the working recomp runtime.
