# Spin & Win backbuffer text renderer

Recovered function: `sub_0040EAA0` (`0x0040EAA0`).

## Arguments

The function is cdecl and accepts five stack arguments:

1. text string;
2. horizontal coordinate;
3. vertical coordinate;
4. font face name;
5. font size in points.

## Recovered sequence

1. Reads the backbuffer surface from `0x008ECE80`.
2. Calls `IDirectDrawSurface::GetDC` through vtable offset `+0x44`.
3. Sets transparent background mode and white text (`0x00FFFFFF`).
4. Queries `GetDeviceCaps(hdc, LOGPIXELSY)` (index 90).
5. Converts point size to pixels with `MulDiv(pointSize, dpiY, 72)`.
6. Creates a normal-weight font with the requested face, using the recovered
   fixed GDI options, and a negative pixel height.
7. Selects the new font, draws the exact string length with `TextOutA`, then
   restores the previous font and deletes the temporary one.
8. Calls `IDirectDrawSurface::ReleaseDC` through vtable offset `+0x68`.

The routine returns the `ReleaseDC` HRESULT and uses a plain `ret`, leaving
its five arguments for the caller to clean up.

## HLE integration

`runtime/win32hle/spinwin_text_out_entry.c` preserves the surface COM
dispatch and delegates the GDI operations to the existing HLE APIs. Guest
scratch memory is used for the GetDC output pointer. The GDI device-capability
shim now reports the standard 96-DPI baseline for LOGPIXELSX/LOGPIXELSY.

The DirectDraw HLE selftest draws a string into a real software surface,
checks that drawing marks the surface dirty, captures the ReleaseDC vtable
dispatch, verifies the returned HDC is no longer live, and confirms that
surface pixels outside the rendered region remain unchanged.
