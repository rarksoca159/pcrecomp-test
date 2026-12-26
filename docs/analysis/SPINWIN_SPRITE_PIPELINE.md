# Spin & Win — complete sprite-drawing pipeline

This note connects the three recovered layers from the supplied `SpinWin.exe` into one tested host-side path:

```
sub_00413120
  ├─ blit flags == 0 ───────────────────────────────┐
  │                                                  v
  │                                           sub_0040E0E0
  │                                                  |
  └─ blit flags != 0 -> sub_0040E5E0 -> 1–4 calls ──┘
                                                     |
                                              BltFast adapter
```

The C implementation is analysis-only. It does not dereference guest PE addresses, call the real guest COM vtables, or change the Android runtime.

## 1. Sprite selection and destination calculation

`spinwin_sprite_draw_plan` reconstructs the frame selection and coordinate work in `sub_00413120`:

- validates the signed frame index against resource `+0x38`;
- reads the 0x28-byte record from the table at resource `+0x40`;
- selects the optional `+0x34` surface when argument 7 is nonzero and that surface exists, otherwise falling back to the primary `+0x1C` surface;
- applies the primary or secondary anchor/scale formula and the global origin;
- returns source rectangle words `+0x00`, `+0x04`, `+0x08`, and `+0x0C`.

The final destination coordinate is not simply the X/Y passed by the caller; it includes the frame anchor, scale adjustment, and global drawing origin. The secondary surface has its distinct complemented horizontal-scale formula.

## 2. Direct versus wrap-aware dispatch

The eighth argument selects the next layer based on whether it is zero, not on whether any recognized flag bit is set.

- **Zero:** `sub_00413120` calls `sub_0040E0E0` once.
- **Nonzero:** it calls `sub_0040E5E0`. That helper applies its one-step screen-wrap corrections, splits the source/destination rectangle at the horizontal and/or vertical edge, and forwards each piece to `sub_0040E0E0`.

The wrap-aware path can emit four pieces. The original order is preserved: upper-left, upper-right, lower-left, lower-right when both axes split; lower piece before upper piece when only Y splits. Each piece is independently passed to the lower helper.

## 3. Lower-level clipping and DirectDraw call

For each rectangle, `spinwin_direct_blit` composes the clipping and call/result portions of `sub_0040E0E0`:

1. Intersect destination coordinates with the four inclusive viewport edges.
2. Advance source X/Y for left/top clipping, and shorten width/height for right/bottom clipping.
3. Build the DirectDraw source RECT with exclusive right/bottom values.
4. Use the source surface interface at surface-record `+0x10`, the destination surface represented by `0x008ECE80`, and `DDBLTFAST_SRCCOLORKEY` (flag 1).
5. Retry `DDERR_WASSTILLDRAWING`, request deferred restoration on `DDERR_SURFACELOST`, and report `-1` on success or 0 otherwise.

The wrap-aware helper does not stop after a failed lower-level blit; later pieces are still submitted. The integrated model preserves that behavior.

## 4. Integrated readable C adapter

`manual_c/spinwin_sprite_render.c` exposes `spinwin_sprite_render`. Its request bundles:

- the resource/frame view and the eight `sub_00413120` inputs relevant to drawing;
- the primary and secondary surface-record pointers;
- the global drawing origin and current wrap dimensions;
- the inclusive viewport bounds;
- the host BltFast backend.

The result retains the frame draw plan, the extended-wrap plan when selected, and up to four per-piece clipping/BltFast outcomes. Aggregate visible, successful, failed, and deferred-restore counts are diagnostic host-side results; the original wrappers themselves do not return this aggregate.

The resource view's surface-availability flags must agree with the supplied surface-record pointers. A missing selected host pointer is rejected safely rather than dereferenced.

## 5. Tests

`manual_c/test_spinwin_sprite_render.c` exercises seven end-to-end cases:

- ordinary primary-surface draw, viewport clipping, and one BltFast call;
- secondary-surface selection and a four-piece horizontal-plus-vertical wrap;
- the original bottom-first ordering for a vertical-only split;
- continuing the remaining split pieces after one piece reports surface loss;
- a nonzero unrecognized flag still selecting the extended helper;
- missing selected surface-record safety;
- invalid-frame rejection.

Build and run from `docs/analysis/manual_c`:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_sprite_draw.c spinwin_extended_blit.c spinwin_blit_clip.c \
  spinwin_bltfast.c spinwin_sprite_render.c \
  test_spinwin_sprite_render.c -lm -o test_spinwin_sprite_render
./test_spinwin_sprite_render
```

The module is not linked into the Android APK or generated recomp. It is a testable normal-C starting point for a future replacement renderer.
