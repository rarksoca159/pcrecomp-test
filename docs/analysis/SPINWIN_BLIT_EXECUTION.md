# Spin & Win — DirectDraw BltFast execution

> Manual reconstruction from SpinWin.exe and its instruction-level recomp. The C adapter and tests are analysis-only; they are not wired into the Android build.

## 1. Recovered call in sub_0040E0E0

The function receives seven stack arguments in this order:

1. Destination X
2. Destination Y
3. Source surface-record pointer
4. Source X
5. Source Y
6. Width
7. Height

It clips the destination rectangle against the inclusive bounds at 0x008ECCC0, 0x008ECE78, 0x008ECF1C, and 0x008ECF40. Left/top clipping advances the source origin by the same amount. Right/bottom clipping reduces the extent. If no positive rectangle remains, the function exits without calling DirectDraw.

For a visible rectangle, it:

- reads the source IDirectDrawSurface interface token from surface_record + 0x10;
- reads the destination surface from global 0x008ECE80;
- calls the destination interface's vtable slot +0x1C (IDirectDrawSurface::BltFast);
- passes destination X/Y, the source surface, a source RECT with exclusive right/bottom edges, and flags 1 (`DDBLTFAST_SRCCOLORKEY`). It does not pass `DDBLTFAST_WAIT` (`0x10`).

The BltFast result handling is exact and slightly unusual:

| HRESULT | Original behavior | Function return |
|---|---|---:|
| 0 (DD_OK) | Finish immediately | -1 |
| 0x8876021C (DDERR_WASSTILLDRAWING) | Retry the same call, without a retry limit | eventual result |
| 0x887601C2 (DDERR_SURFACELOST) | Call sub_0040DDD0 to mark restoration pending | 0 |
| Any other nonzero result | Stop; no retry and no restore request | 0 |

The success value is the 32-bit all-ones value (-1), not 1. Fully clipped requests and other early exits also return 0.

## 2. Lost-surface request is deferred

sub_0040DDD0 consists of one relevant store:

MEM32(0x008ED550) = 0xFFFFFFFF

It does not call IDirectDrawSurface::Restore. The main tick later observes the pending flag and calls sub_0040DDE0, which restores the global surfaces and walks the surface-record pool. The adapter therefore exposes a request_surface_restore callback; it must set the pending state, not perform restoration synchronously.

## 3. Readable C adapter

The module manual_c/spinwin_bltfast.c reconstructs the call/result layer independently from the clipping and glyph-layout helpers.

- spinwin_execute_bltfast accepts an already-clipped SpinWinBlitRect and the source SpinWinSurfaceRecord. It reads the interface value at record +0x10, creates the exclusive-edge source RECT, calls a host-supplied backend with DDBLTFAST_SRCCOLORKEY (the original flag value 1), preserves the busy retry loop, requests deferred restoration on surface loss, and returns -1 only for DD_OK.
- spinwin_bltfast_glyph_draw_callback adapts SpinWinGlyphDrawRequest values emitted by the existing clipped text visitors into spinwin_execute_bltfast.
- SpinWinBltFastGlyphRenderer records draw requests, HRESULT attempts, successes, failures, and restore requests for tests and host-side inspection.

The normal HLE implementation described in [DirectDraw HLE and SDL presentation](SPINWIN_DDRAW_HLE.md) handles this call synchronously in software and returns `DD_OK` for a valid blit; it does not normally produce the busy/lost-surface HRESULTs below. The adapter keeps the original game's retry/recovery behavior for alternate backends that can return them.

The backend is intentionally a boundary, not a fake DirectDraw implementation. A Windows/HLE adapter must map the 32-bit destination/source interface tokens to its native surface objects and implement the two callbacks. The source-rectangle and HRESULT behavior remain independent of the host rendering API.

Example composition with the previously recovered text pipeline:

~~~c
SpinWinBltFastGlyphRenderer renderer;
spinwin_bltfast_glyph_renderer_init(&renderer, &backend);

spinwin_visit_clipped_bitmap_glyph_draws(
    text, font_surface_record, glyph_records, glyph_count,
    character_base, x, y, letter_spacing, &clip_bounds,
    spinwin_bltfast_glyph_draw_callback, &renderer);
~~~

The visitor performs clipping first; the BltFast callback then executes each visible request.

Build the isolated adapter test from docs/analysis/manual_c:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic spinwin_bltfast.c test_spinwin_bltfast.c -o test_spinwin_bltfast
./test_spinwin_bltfast
~~~

The tests verify exact call arguments and the original source-colour-key flag, source-RECT construction, success return value, busy retry, deferred lost-surface request, other-error behavior, glyph callback adaptation, and invalid-rectangle rejection.

## 4. Limits

- This is a platform-neutral call adapter. It does not implement COM vtables, the real HLE software blitter, Android SDL rendering, or device lifecycle.
- The C helper expects the caller to supply an already-clipped rectangle. Use spinwin_visit_clipped_bitmap_glyph_draws or spinwin_visit_clipped_centered_bitmap_glyph_draws for text, or call the existing spinwin_clip_blit_rect first for other sprites.
- The original busy retry has no limit. The C helper deliberately preserves that behavior; a backend that returns 0x8876021C forever will also retry forever.
- The HLE source now has separate integration self-tests for the software copy, source-colour-key, self-overlap, validation, and nearest-neighbour paths. They were added but not executed in this environment because the integrated HLE self-test build requires SDL2 and SDL2_ttf development packages.
- None of this manual C adapter is linked into the generated recomp or Android build. No APK or device test was performed.
