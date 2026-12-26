# Spin & Win — DirectDraw presentation and surface recovery

> Manual reconstruction from the supplied PE and its matching instruction-level recomp. This is analysis documentation, not original source, not Ghidra output, and not wired into the Android build.

## 1. Two presentation paths

The active-frame branch selects one of two functions based on guest flag `0x008ED55C`:

- Nonzero: `sub_0040E9C0`
- Zero: `sub_0040E9F0`

Both are short, self-contained presentation routines. Their DirectDraw calls are made through COM vtable slots, rather than imported DLL function names.

### Path A — surface Flip: `sub_0040E9C0`

`0x008ECE80` gates this path. When it is nonzero, the function uses the surface pointer stored at `0x008ECF18` and calls COM vtable offset `0x2C` with arguments equivalent to:

```c
HRESULT hr = front_surface->Flip(NULL, 0);
```

If the call returns `0x8876021C`, the routine retries the same Flip operation. Otherwise it returns. The PE code therefore has an explicit busy-surface retry path; it does not treat this result as a fatal presentation failure.

C-shaped reconstruction:

```c
/* Inferred role: present a DirectDraw flipping surface. */
void present_with_flip(void)
{
    if (g_flip_surface_enabled_8ECE80 == 0)
        return;

    IDirectDrawSurface *surface = g_primary_or_flip_surface_8ECF18;

    HRESULT result;
    do {
        result = surface->Flip(NULL, 0);
    } while (result == 0x8876021C);
}
```

The names `g_flip_surface_enabled` and `g_primary_or_flip_surface` are descriptive analysis labels, not recovered program symbols. The surface pointer at `0x008ECF18` and the zero/nonzero test at `0x008ECE80` are direct observations.

### Path B — Blt to the destination surface: `sub_0040E9F0`

This branch:

1. Reads the main HWND from `0x008ECBA4`.
2. Calls `GetClientRect(hwnd, &rect)`.
3. Calls `ClientToScreen(hwnd, ...)` for the rectangle corners.
4. Reads the destination surface pointer from `0x008ECF18`.
5. Reads the other surface pointer from `0x008ECE80`.
6. Calls the destination surface's COM vtable slot `+0x14`, equivalent to `IDirectDrawSurface::Blt`.

The flags argument is the literal `0x01000000` (`DDBLT_WAIT`). The observed call shape is:

```c
/* Inferred role: copy the back buffer into the primary/window surface. */
void present_with_blt(void)
{
    RECT client_rect;
    GetClientRect(g_main_hwnd_8ECBA4, &client_rect);

    POINT top_left = { client_rect.left, client_rect.top };
    POINT bottom_right = { client_rect.right, client_rect.bottom };
    ClientToScreen(g_main_hwnd_8ECBA4, &top_left);
    ClientToScreen(g_main_hwnd_8ECBA4, &bottom_right);

    RECT screen_rect = {
        top_left.x, top_left.y,
        bottom_right.x, bottom_right.y
    };

    IDirectDrawSurface *destination = g_surface_8ECF18;
    IDirectDrawSurface *source = g_surface_8ECE80;

    destination->Blt(
        &screen_rect,
        source,
        NULL,
        DDBLT_WAIT,
        NULL
    );
}
```

The reconstruction shows the API-level intent. The exact local rectangle-field layout and all pointer aliasing should still be checked in a source-level Ghidra listing before replacing the machine-code lift. In particular, the guest addresses may refer to structures whose fields are reused between calls.

## 2. Lost-surface recovery: `sub_0040DDE0`

The main tick coordinator calls this when guest flag `0x008ED550` is nonzero. The readable C extraction is `spinwin_restore_surfaces` in `manual_c/spinwin_surface_restore.c`; see [Deferred DirectDraw surface restoration](SPINWIN_SURFACE_RESTORE.md). That flag is set by `sub_0040DDD0`, which only writes `0xFFFFFFFF` to `0x008ED550`; the `BltFast` caller does not restore surfaces synchronously. The function:

- checks the surface at `0x008ECF18` and calls its COM vtable slot `+0x6C`;
- checks the surface at `0x008ECE80` and calls its COM vtable slot `+0x6C`;
- walks 64 records with a 0x14-byte stride, beginning at `0x008ED050`; for qualifying records it calls the same vtable slot `+0x6C` on the stored surface/object pointer;
- clears `0x008ED550` when the pass is complete.

For `IDirectDrawSurface`, vtable offset `+0x6C` is `Restore`. The observable operation is therefore equivalent to:

```c
/* Inferred role: restore all DirectDraw surfaces after surface loss. */
void restore_lost_surfaces(void)
{
    if (g_surface_8ECF18 != NULL)
        g_surface_8ECF18->Restore();

    if (g_surface_8ECE80 != NULL)
        g_surface_8ECE80->Restore();

    for (unsigned i = 0; i < 20; ++i) {
        SurfaceRecord *record = &g_surface_records[i];

        if (record->restore_object != NULL &&
            record->surface != NULL) {
            record->surface->Restore();
        }
    }

    g_surface_restore_pending_8ED550 = 0;
}
```

This is strong evidence for DirectDraw surface-loss recovery. The record structure and exact record-base pointer should remain provisional until the full object layout is recovered.

## 3. DirectDraw shutdown: `sub_0040D700` and `sub_0040DA70`

These routines release the display objects rather than presenting a frame.

### `sub_0040D700`

- If the DirectDraw object at `0x008ECBA0` exists, calls vtable offset `+0x4C` (`RestoreDisplayMode`).
- If the surface at `0x008ECF18` exists, calls vtable offset `+0x08` (`Release`), then clears both surface slots `0x008ECF18` and `0x008ECE80`.
- Calls vtable offset `+0x08` on the DirectDraw object and clears `0x008ECBA0`.

The readable C counterparts for both teardown paths are `spinwin_teardown_display_mode` and `spinwin_shutdown_directdraw` in `manual_c/spinwin_display_teardown.c`. The callback-based tests preserve the different release orders and the front-surface/clipper gates. See [DirectDraw display teardown](SPINWIN_DISPLAY_TEARDOWN.md).

### `sub_0040DA70`

This is the broader teardown path. When the DirectDraw object exists, it releases the surface at `0x008ECE80` if present, then the surface at `0x008ECF18` if present. Before releasing the latter it calls vtable offset `+0x70` with a null clipper. For `IDirectDrawSurface`, this is `SetClipper(NULL)`, which detaches the clipper before release. It then releases the DirectDraw object and clears its pointer.

The object slots are not safe to rename as a specific front/back buffer pair until the creation routines are fully mapped. Their presentation roles are inferred from the Flip/Blt call paths.

### `sub_0040DC80` and `sub_0040DC60`

The shutdown helper walks 64 records from `0x008ED050` to `0x008ED550`, stepping by `0x14). For each record whose first DWORD is nonzero, it calls `sub_0040DC60`. That helper releases the COM pointer at record offset `+0x10), then clears the pointer and the record's first DWORD. This is the teardown counterpart to the 64-record surface restore loop in `sub_0040DDE0`.

## 4. Window/viewport bounds reset: `sub_0040D370`

This helper reads client width `0x008ECBA8` and height `0x008ECE84`, subtracts one from each, then writes:

- `0x008ECCC0 = 0`
- `0x008ECE78 = width - 1`
- `0x008ECF1C = 0`
- `0x008ECF40 = height - 1`

That is a proven rectangle-like bounds reset: left/top are zero, right/bottom are client width/height minus one. It is called after the two different game-mode setup paths and by other cleanup/update paths.

```c
/* Inferred role: reset the logical viewport/clipping bounds. */
void reset_view_bounds(void)
{
    g_view_left_8ECCC0 = 0;
    g_view_top_8ECF1C = 0;
    g_view_right_8ECE78 = g_client_width_8ECBA8 - 1;
    g_view_bottom_8ECF40 = g_client_height_8ECE84 - 1;
}
```

## 5. Display setup

Runtime switching and FMOD pause/resume are described in [DirectDraw display setup](SPINWIN_DISPLAY_SETUP.md). The separate 256-entry named-resource registry and its references into the 64-record surface pool are described in [Named resources and surface lifetime](SPINWIN_RESOURCE_OBJECTS.md).

The two DirectDraw initialization paths have now been mapped in detail:

- [DirectDraw display setup](SPINWIN_DISPLAY_SETUP.md) documents sub_0040D3A0 (exclusive fullscreen with a primary flip surface and one attached backbuffer) and sub_0040D750 (windowed primary/off-screen surfaces and HWND clipper), including the low-color fallback.
- [Manual C display plan](manual_c/README.md) includes a standalone reconstruction of the branch selection and surface descriptor constants. It is analysis-only and does not create DirectDraw objects.

The display-path choice is best understood together with the Flip/Blt frame-presentation paths above. Surface creation and surface presentation are separate operations.

## 6. Android porting boundary

The above functions describe the Windows PE's DirectDraw object operations. The Android build's SDL renderer and Win32 HLE DirectDraw implementation are a compatibility layer, not a direct rendering path from the original game.

Keep these concerns separate while rebuilding:

- guest game logic decides when to Flip/Blt, and handles surface-lost state;
- the HLE layer implements the DirectDraw surface methods and maps them to the Android renderer;
- Android-specific present scheduling, scaling, frame pacing, and device lifecycle belong to the host/runtime layer.

Replacing guest Flip/Blt calls with direct SDL drawing would change the abstraction boundary and risks bypassing the existing guest surfaces and state semantics.
