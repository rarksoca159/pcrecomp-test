# Spin & Win — masked backbuffer draw

This recovers `sub_0040E210` as a clipped masked-pixel renderer and supplies a live DirectDraw HLE replacement.

## Original arguments and resource fields

The function has eight stack arguments:

| Argument | Meaning |
|---:|---|
| 1 | destination X |
| 2 | destination Y |
| 3 | image resource pointer |
| 4 | source mask X |
| 5 | source mask Y |
| 6 | width |
| 7 | height |
| 8 | source-adjustment / orientation flag |

The resource supplies its mask width at `+0x04`, height at `+0x08`, transparency-mask pointer at `+0x24`, and optional secondary surface at `+0x34`. The mask is one byte per pixel. A zero byte leaves the destination unchanged; any nonzero byte paints the selected solid colour.

## Clipping and source orientation

The destination is clipped against the inclusive global bounds:

- left `0x008ECCC0`
- right `0x008ECE78`
- top `0x008ECF1C`
- bottom `0x008ECF40`

The original order is left, right, top, bottom. When argument 8 is nonzero, left clipping advances source X, right clipping advances source X by the removed right-hand width, and top clipping advances source Y. **Bottom clipping only shortens the height; it does not advance source Y.** This differs from a conventional rectangle-intersection helper and is retained in the C planner.

The source is read left-to-right when argument 8 is zero or resource `+0x34` is null. When both are nonzero, each mask row is read right-to-left while destination pixels are still written left-to-right. Rows themselves remain in top-to-bottom order.

## Surface locking and pixel formats

After clipping, the routine obtains the destination pitch through `IDirectDrawSurface::GetSurfaceDesc`, converts the byte pitch to pixels using `(bpp + 7) / 8`, and locks the clipped destination rectangle. `DDERR_WASSTILLDRAWING` (`0x8876021C`) is retried without a limit. A successful non-null lock pointer is always unlocked through `IDirectDrawSurface::Unlock`.

The colour is RGB(240, 240, 240), packed as:

| Display depth | Stored value |
|---:|---|
| 15 bpp | RGB555 `0x7BDE` |
| 16 bpp | RGB565 `0xF79E` |
| 24 bpp | bytes `F0 F0 F0` |
| 32 bpp | bytes `F0 F0 F0 00` |

Other depths reach the cleanup path without painting. The destination pitch is used in pixels by the original loops, so the HLE adapter preserves the corresponding rounded-down byte stride.

The function returns zero when the mask pointer is null or the rectangle is wholly clipped. Once the draw reaches the lock attempt, it returns `0xFFFFFFFF` even when Lock fails; a successful non-null lock is unlocked after the draw. A successful Lock with a null returned surface pointer follows the original no-Unlock path.

## Readable C and tests

- `manual_c/spinwin_mask_blit.c/.h` contains a portable clip planner and pixel renderer.
- `manual_c/test_spinwin_mask_blit.c` checks transparent pixels, pitch padding, left/top/right/bottom clipping, source-offset rules, reversed columns, and 15/16/24/32-bpp packing.
- `runtime/win32hle/spinwin_mask_blit_entry.c` replaces the generated guest body and uses the existing DirectDraw HLE `GetSurfaceDesc`, `Lock`, and `Unlock` shims.
- `runtime/win32hle/ddraw_selftest.c` calls the real replacement against an HLE backbuffer and checks clipped writes, reverse traversal, return values, callee-saved registers, and lock cleanup.

The portable tests are strict-C11. The DirectDraw workflow builds and runs both those tests and the integrated HLE selftest. No Android APK or physical-device test is implied by these host-side checks.
