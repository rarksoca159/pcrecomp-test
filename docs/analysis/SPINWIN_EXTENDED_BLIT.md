# Spin & Win — extended DirectDraw blitter

This note reconstructs `sub_0040E5E0` from the supplied PE32 executable. It is the extended path selected by `sub_00413120` when its eighth argument (the blit flags) is nonzero. The geometry model now also has a live runtime replacement that forwards pieces to the existing lower-level blit helper.

## Call shape

The eight arguments passed by `sub_00413120` are:

| Argument | Meaning |
|---:|---|
| 1 | destination X |
| 2 | destination Y |
| 3 | DirectDraw surface-record pointer |
| 4 | source X |
| 5 | source Y |
| 6 | source width |
| 7 | source height |
| 8 | wrap flags |

The routine forwards one or more rectangles to `sub_0040E0E0`. The surface-record pointer is preserved for every piece.

## Flag bits and wrap dimensions

The helper reads the current horizontal wrap dimension from global `0x008ECBA8` and the vertical wrap dimension from `0x008ECE84`.

| Bit | Meaning |
|---:|---|
| `0x01` | Enable horizontal position correction and right-edge splitting. |
| `0x02` | When Y is negative, add the vertical wrap dimension once. |
| `0x04` | When Y is at or beyond the vertical wrap dimension, subtract it once. |

The vertical checks and vertical-edge split are entered only when either bit `0x02` or `0x04` is set. The checks are separate and sequential. With both bits set, the negative-Y correction happens first, then the positive-edge check. These are single corrections, not modulo operations: a coordinate more than one screen period away is not repeatedly normalized.

After position correction, the helper checks the destination end coordinate. A split occurs only when `X + width > wrap_width` or `Y + height > wrap_height`; ending exactly on the boundary does not split. The source rectangle is divided at the same point so that the pieces remain contiguous.

## Rectangle decomposition

For a horizontal split:

- First piece: destination X remains the adjusted X; source X remains unchanged; width becomes `wrap_width - X`.
- Second piece: destination X becomes zero; source X advances by the first width; width becomes the remainder.

For a vertical split:

- The lower piece: destination Y becomes zero; source Y advances by the first height; height becomes the remainder.
- The upper piece: destination Y remains the adjusted Y; source Y remains unchanged; height becomes `wrap_height - Y`.

When both axes split, the executable emits four pieces in this order: upper-left, upper-right, lower-left, lower-right. When only Y splits, the executable emits the lower piece first and the upper piece second. The readable C planner preserves this call order.

The helper does not implement final viewport clipping itself. Each piece is passed to `sub_0040E0E0`, which applies the ordinary destination/source clipping and DirectDraw BltFast path. The original extended helper ignores the lower helper's return value.

## Readable C model

- `manual_c/spinwin_extended_blit.h` defines the original flag bits, addresses, request, and up-to-four-piece output.
- `manual_c/spinwin_extended_blit.c` reconstructs the one-step position adjustments and rectangle decomposition using explicit 32-bit wrap arithmetic.
- `manual_c/test_spinwin_extended_blit.c` covers one-piece, horizontal, vertical, and four-piece cases, flag independence, exact-boundary behavior, one-period-only adjustment, pointer forwarding, and metadata.

The portable model returns geometry only and remains independent of guest memory and DirectDraw.

## Live HLE replacement

`runtime/win32hle/spinwin_extended_blit_entry.c` replaces the generated body of `sub_0040E5E0`. It reads the eight original stack arguments and the two wrap-dimension globals, invokes the geometry planner, and submits each piece to the existing `sub_0040E0E0` live replacement. The lower helper retains the original clipping, source-color-keyed BltFast, busy retry, and lost-surface handling. The wrapper preserves ECX and the four callee-saved general registers.

The DirectDraw HLE workflow exercises the real wrapper with a software backbuffer. Its cases cover a four-piece horizontal-plus-vertical wrap, a negative-Y correction followed by a vertical split, a negative-X correction followed by a horizontal split, and the exact-edge no-split rule. The strict-C11 planner tests also run in that workflow.

The generated body in `recomp_0000_part06.c` is removed while its shared declaration remains. The replacement is compiled by the Android CMake target. No APK or physical-device test is implied by the host-side workflow.

Build and run the strict-C11 tests from `manual_c`:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_extended_blit.c test_spinwin_extended_blit.c \
  -o test_spinwin_extended_blit
./test_spinwin_extended_blit
```
