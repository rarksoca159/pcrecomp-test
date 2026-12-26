# Spin & Win — wrapped masked blitter

This reconstructs sub_0040E780, the wrapping front-end for the masked
backbuffer renderer sub_0040E210. The generated body is replaced by a
readable C planner and a live Win32 HLE entry.

## Arguments

The original caller passes nine cdecl arguments:

| Argument | Meaning |
|---:|---|
| 1 | destination X |
| 2 | destination Y |
| 3 | masked image/resource record |
| 4 | source mask X |
| 5 | source mask Y |
| 6 | width |
| 7 | height |
| 8 | source adjustment / mirrored traversal flag forwarded to E210 |
| 9 | wrap flags; only the low byte is read |

Wrap width and height come from 0x008ECBA8 and 0x008ECE84.

## Wrapping rules

- 0x01 enables horizontal correction and splitting.
- 0x02 corrects a negative destination Y once.
- 0x04 corrects a destination Y at or beyond the wrap height once.
- A vertical split is considered only when either vertical flag is set.
- Corrections are one period at most, not modulo normalization.
- The strict overflow comparison means an exact edge does not split.

The ordinary geometry planner preserves the original submission order:
horizontal pieces are submitted left then right; when both axes split, the
four pieces are top-left, top-right, bottom-left, bottom-right. A vertical-only
split submits the lower segment before the upper segment.

## Mirrored horizontal seam

The masked renderer already scans mask columns right-to-left when argument 8
is nonzero and resource field +0x34 is present. The wrapping front-end also
reverses which source segment belongs on each side of a horizontal seam:
the left destination piece starts at sourceX + secondWidth, and the right
piece starts at sourceX. Each segment is then independently traversed in
reverse by E210. The same left/right source mapping is used for both rows of a
four-piece wrap.

manual_c/spinwin_mask_extended_blit.c reuses the tested E5E0 wrap planner and
applies only that source-segment mapping. The live adapter constructs a guest
stack frame and invokes E210 once per piece, preserving the guest resource VA
and the original source-adjustment argument.

## Tests

- manual_c/test_spinwin_mask_extended_blit.c has five strict-C11 tests for
  normal and mirrored source segmentation, four-piece mapping, vertical-only
  call order, and null-request handling.
- runtime/win32hle/ddraw_selftest.c drives the replacement against a real
  software DirectDraw backbuffer, checks four-way masked drawing and the
  mirrored horizontal seam, and verifies stack/register and lock cleanup.

The GitHub Actions workflow runs these host-side tests. No Android APK or
physical-device test is implied by this validation.
