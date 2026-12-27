# Spin & Win — repeated image renderer

## `sub_00411AB0`

This routine is the high-level placement and repetition wrapper around
`sub_00411850`, the 32×32 tile renderer.

### Descriptor fields

The renderer consumes the same image/tile-grid descriptor as
`sub_00411850`:

| Offset | Observed meaning |
|---|---|
| `+0x08` | Tile-set/resource object |
| `+0x0C` | Image width in 32-pixel tiles |
| `+0x10` | Image height in 32-pixel tiles |
| `+0x14` | Primary tile-index buffer; null prevents rendering |
| `+0x1C` | Floating-point horizontal position |
| `+0x20` | Floating-point vertical position |
| `+0x2C` | Horizontal-repeat enable |
| `+0x30` | Vertical-repeat enable |

Before rendering, it checks the tile-set's primary surface-record pointer at
`+0x1C`. If missing, it calls `sub_0040C910(tile_set)` to prepare the
DirectDraw surface.

### Repetition and placement

The image period is its tile-grid dimension multiplied by 32 pixels. When
horizontal repetition is enabled, a nonnegative X position is reduced by
`trunc(x / image_width_pixels) * image_width_pixels`. Vertical repetition
uses the same calculation with the image height. Negative positions are left
unchanged.

The number of copies on a repeated axis is
`viewport_extent / image_period + 2`; a non-repeated axis uses one copy.
The routine walks rows first, then columns. Each copy moves left or upward by
one full image period, and its position is translated by the current viewport
origin at `0x008ED610` (X) and `0x008ED60C` (Y). It calls
`sub_00411850(resource, draw_x, draw_y)` for every copy; clipping and tile
dispatch remain owned by that lower-level routine.

The readable implementation is integrated into
`runtime/win32hle/spinwin_runtime_helpers_entry.c`. The generated function
body in the split recompilation source is replaced by an HLE stub so there is
only one implementation. Tests cover horizontal and vertical repetition,
positive-position period wrapping, surface setup, missing-buffer early exit,
and register/stack preservation.
