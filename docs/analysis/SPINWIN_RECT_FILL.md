# Spin & Win — clipped DirectDraw rectangle fill

> Reconstructed from SpinWin.exe. This documents recovered behavior, not original source.

## sub_0040DE30

The function takes five cdecl arguments: x, y, width, height, and color. It clips against inclusive display bounds at 0x008ECCC0 (left), 0x008ECE78 (right), 0x008ECF1C (top), and 0x008ECF40 (bottom). Display setup initializes the left/top bounds to zero and the right/bottom bounds to the current surface dimensions minus one.

Clipping runs left, right, top, then bottom. A dimension at or below zero exits only when an edge-clipping branch recalculates it; the original has no general positive-size precheck.

For a visible rectangle, the function builds an exclusive-right/exclusive-bottom RECT and calls IDirectDrawSurface::Blt on the backbuffer at 0x008ECE80 with DDBLT_COLORFILL (0x400). DDBLTFX is 0x64 bytes and dwFillColor is at offset 80.

DD_OK returns 0xFFFFFFFF. DDERR_WASSTILLDRAWING (0x8876021C) retries the same fill. DDERR_SURFACELOST (0x887601C2) sets the deferred-restore DWORD at 0x008ED550 and returns false. Other HRESULTs return false.

sub_0040DF50 calls this helper four times with one-pixel-thick rectangles to draw a border.

## Readable C and runtime integration

- manual_c/spinwin_rect_fill.c contains the portable clipping and HRESULT policy.
- runtime/win32hle/spinwin_rect_fill_entry.c maps the guest arguments and globals, builds RECT/DDBLTFX, and invokes the DirectDraw HLE Blt method.
- The generated sub_0040DE30 definition is removed from recomp_0000_part05.c; the new adapter provides the same guest function entry.
- Nine strict-C11 tests cover clipping, fully clipped rectangles, the original nonpositive-size quirk, retries, surface-lost signaling, and generic failures. The runtime test paints into an 8x6 software backbuffer and checks the resulting pixels.
