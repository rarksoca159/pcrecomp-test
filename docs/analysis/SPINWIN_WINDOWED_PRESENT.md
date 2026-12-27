# Spin & Win windowed backbuffer presentation

Recovered function: `sub_0040E9F0` (`0x0040E9F0`).

The routine presents a windowed frame by blitting the backbuffer into the
primary surface's screen-space client rectangle. It does not call
`Flip`.

## Recovered call sequence

1. Read the window handle from `0x008ECBA4`.
2. Call `GetClientRect(hwnd, &rect)` through the IAT slot at
   `0x0041D158`.
3. Convert the rectangle's upper-left point with
   `ClientToScreen(hwnd, &rect.left)`, using IAT slot `0x0041D134`.
4. Convert the lower-right point with
   `ClientToScreen(hwnd, &rect.right)`.
5. Read the primary surface from `0x008ECF18`, then call its vtable method
   at offset `+0x14` (`IDirectDrawSurface::Blt`) with:
   - `this`: primary surface;
   - destination rectangle: the converted screen-space RECT;
   - source surface: `0x008ECE80` (the backbuffer);
   - source rectangle: `NULL`;
   - flags: `0x01000000` (`DDBLT_WAIT`);
   - effects: `NULL`.

The two User32 BOOL return values are ignored by the original routine. The
Blt HRESULT remains in EAX, and the function returns with `ret 4`.

## HLE implementation and validation

`runtime/win32hle/spinwin_windowed_present_entry.c` performs the same three
guest calls and resolves Blt through the primary surface's live vtable. The
RECT is held in guest scratch memory so every pointer passed to a guest shim
is a guest virtual address.

The DirectDraw HLE selftest creates a window at a nonzero screen origin and
verifies the backbuffer pixels land at that origin, verifies untouched pixels
outside the destination, then substitutes a private vtable slot to assert the
exact RECT, source arguments, `DDBLT_WAIT` flag, vtable offset, and HRESULT
propagation.
