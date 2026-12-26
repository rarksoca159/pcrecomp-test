# Spin & Win — opaque clipped DirectDraw BltFast

> Reconstructed from the supplied `SpinWin.exe` at `0x0040DFB0`.

## Seven-argument interface

| Argument | Meaning |
|---:|---|
| 1 | Destination X |
| 2 | Destination Y |
| 3 | Source surface-record pointer |
| 4 | Source X |
| 5 | Source Y |
| 6 | Width |
| 7 | Height |

The source COM interface is read from `surface_record + 0x10`. The destination surface is the global at `0x008ECE80`.

## Clipping

The destination rectangle is clipped against inclusive viewport bounds in the order left, right, top, bottom. Left/top clipping advances the source origin by the clipped amount; right/bottom clipping reduce the extent. The source RECT passed to DirectDraw uses exclusive right and bottom edges.

The PE has no unconditional positive-width or positive-height precheck. A degenerate extent that is not emptied by an edge-clipping branch reaches BltFast. The portable helper preserves that behavior; the DirectDraw HRESULT determines the result.

## DirectDraw call and return behavior

The function invokes destination-surface vtable slot `+0x1C`, `IDirectDrawSurface::BltFast`, with the clipped destination X/Y, source interface from record offset `+0x10`, the clipped source RECT, and flags `0`.

This is the opaque-copy counterpart to `sub_0040E0E0`, which makes the same call with `DDBLTFAST_SRCCOLORKEY` (`1`). Neither routine requests `DDBLTFAST_WAIT`.

| HRESULT | Behavior | Return |
|---|---|---:|
| `DD_OK` (`0`) | Return immediately | `0xFFFFFFFF` |
| `DDERR_WASSTILLDRAWING` (`0x8876021C`) | Retry without a limit | eventual result |
| `DDERR_SURFACELOST` (`0x887601C2`) | Call `sub_0040DDD0` to set deferred restoration pending | `0` |
| Other failure | Stop without a restore request | `0` |
| Fully clipped | Do not call BltFast | `0` |

Eight original call sites were found in the executable.

## Readable C and live integration

- `manual_c/spinwin_blit_clip.c` and `manual_c/spinwin_bltfast.c` provide portable clipping and BltFast result handling.
- `spinwin_direct_blit_with_flags(..., 0, ...)` reuses the same implementation as the source-color-key path; the existing `spinwin_direct_blit` API retains flag `1`.
- `runtime/win32hle/spinwin_opaque_bltfast_entry.c` provides both live entries: `sub_0040DFB0` passes flags `0`, while `sub_0040E0E0` passes `DDBLTFAST_SRCCOLORKEY` (`1`). Both map the original arguments, globals and surface record and use the same HLE BltFast shim.
- The generated body was removed from `recomp_0000_part05.c`; the existing declaration and dispatch entry remain.
- Strict-C11 tests cover flags `0`, clipping, exclusive RECT construction, busy retries, surface loss, fully clipped rectangles and zero-sized rectangles.
- The DirectDraw HLE selftest verifies both behaviors: flags `0` copy a color-key pixel, while flags `1` skip that pixel and preserve the destination.

Android APK and physical-device testing have not been performed.
