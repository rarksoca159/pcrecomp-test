# Spin & Win — DirectDraw BltFast execution

> Manual reconstruction from the supplied `SpinWin.exe` and instruction-level recomp. The readable C modules and tests are analysis-only; they are not wired into the Android build.

## 1. Recovered function: `sub_0040E0E0`

The routine receives seven stack arguments in this order:

| Argument | Meaning |
|---:|---|
| 1 | destination X |
| 2 | destination Y |
| 3 | source surface-record pointer |
| 4 | source X |
| 5 | source Y |
| 6 | width |
| 7 | height |

The destination clip rectangle is stored as four inclusive edges:

| Guest global | Meaning |
|---:|---|
| `0x008ECCC0` | left |
| `0x008ECE78` | right |
| `0x008ECF1C` | top |
| `0x008ECF40` | bottom |

The clipping is applied in this order:

1. **Left:** if destination X is less than the left edge, increase source X by the clipped amount, reduce width by that amount, and set destination X to the left edge. If width is no longer positive, return 0.
2. **Right:** calculate the inclusive right edge as `destination_x + width - 1`. If it exceeds the clip edge, shorten width to `right_bound - destination_x + 1`. A non-positive result returns 0.
3. **Top:** if destination Y is less than the top edge, increase source Y by the clipped rows, reduce height, and set destination Y to the top edge. If height is no longer positive, return 0.
4. **Bottom:** calculate the inclusive bottom edge as `destination_y + height - 1`. If it exceeds the clip edge, shorten height to `bottom_bound - destination_y + 1`. A non-positive result returns 0.

Left/top clipping therefore moves the source origin; right/bottom clipping only reduces the extent. The function builds a DirectDraw source RECT using exclusive right/bottom edges: `right = source_x + width` and `bottom = source_y + height`.

## 2. DirectDraw call and HRESULT behavior

For a visible rectangle, the function:

- reads the source `IDirectDrawSurface` interface from `surface_record + 0x10`;
- reads the destination surface interface from global `0x008ECE80`;
- calls the destination interface's vtable slot `+0x1C`, corresponding to `IDirectDrawSurface::BltFast`;
- passes destination X/Y, the source interface, the exclusive-edge source RECT, and flag `1` (`DDBLTFAST_SRCCOLORKEY`). It does not pass `DDBLTFAST_WAIT` (`0x10`).

| HRESULT | Original behavior | Function return |
|---|---|---:|
| `0` (`DD_OK`) | Finish immediately | `-1` |
| `0x8876021C` (`DDERR_WASSTILLDRAWING`) | Retry the same call, without a retry limit | eventual result |
| `0x887601C2` (`DDERR_SURFACELOST`) | Call `sub_0040DDD0` to mark restoration pending | `0` |
| Other nonzero result | Stop; no retry and no restore request | `0` |

The success value is the 32-bit all-ones value (`-1`), not 1. Fully clipped requests also return 0 without calling DirectDraw.

## 3. Lost-surface request is deferred

`sub_0040DDD0` writes:

```c
MEM32(0x008ED550) = 0xFFFFFFFF;
```

It does not call `IDirectDrawSurface::Restore`. The main tick later observes the pending flag and calls `sub_0040DDE0`, which restores the global surfaces and walks the surface-record pool. The readable C backend's `request_surface_restore` callback represents this flag-setting request, not immediate restoration.

## 4. Readable C reconstruction

The complete operation is now exposed as `spinwin_direct_blit` in `manual_c/spinwin_bltfast.c`. It composes the existing independently tested clipping and BltFast helpers:

- `spinwin_clip_blit_rect` performs the four-edge inclusive clipping and preserves the source origin for visible pixels.
- `spinwin_execute_bltfast` builds the exclusive-edge source RECT, reads the source interface token at record `+0x10`, issues the host-backed BltFast call with flag 1, and models the original HRESULT responses.
- `spinwin_direct_blit` ties the steps together in the original order and preserves the function's `-1` success / `0` no-draw-or-failure return convention. Its `SpinWinDirectBlitOutcome` exposes the clipping result, clipped rectangle, and BltFast result/attempt count for tests.

The host-side call accepts a snapshot of the four guest clip-bound globals and a backend whose destination-surface token represents `0x008ECE80`. This keeps guest global access and COM/native object mapping outside the portable geometry module.

The glyph draw callback remains available for bitmap-text rendering. Text visitors that already clip their glyph requests can continue to call `spinwin_execute_bltfast` directly; ordinary sprite callers can use `spinwin_direct_blit` to obtain the complete `sub_0040E0E0` behavior.

## 5. Build and tests

Run these strict-C11 tests from `docs/analysis/manual_c`:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_blit_clip.c test_spinwin_blit_clip.c \
  -o test_spinwin_blit_clip
./test_spinwin_blit_clip

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_blit_clip.c spinwin_bltfast.c test_spinwin_bltfast.c \
  -o test_spinwin_bltfast
./test_spinwin_bltfast

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_blit_clip.c spinwin_bltfast.c test_spinwin_direct_blit.c \
  -o test_spinwin_direct_blit
./test_spinwin_direct_blit
```

The complete-function test covers all four clipping edges, combined corner clipping, inclusive boundary equality, fully invisible rectangles, exact BltFast arguments, busy retries, and deferred lost-surface requests.

## 6. Limits

- This is a platform-neutral adapter. It does not implement COM vtables, the real HLE software blitter, Android SDL rendering, or device lifecycle.
- The existing host clipping primitive uses 64-bit intermediate arithmetic and rejects values that cannot be represented safely. The original x86 instructions perform 32-bit arithmetic; ordinary in-viewport coordinates match, while malformed extreme-overflow inputs are deliberately guarded on the host side.
- The original busy retry has no limit. The C helper deliberately preserves that behavior; a backend that returns `0x8876021C` forever will also retry forever.
- None of this manual C code is linked into the generated recomp or Android build. No APK or device test was performed.
