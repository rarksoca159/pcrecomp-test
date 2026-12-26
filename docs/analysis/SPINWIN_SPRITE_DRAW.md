# Spin & Win — sprite-frame selection and dual-surface draw

This note reconstructs \`sub_00413120\` from the supplied PE32 executable (image base \`0x00400000\`). The accompanying C module produces a host-side draw plan for both surface-selection branches. It does not access guest memory, execute DirectDraw, or change the Android runtime.

## Eight-argument call shape

\`sub_00413120\` receives two floating-point coordinates, a resource pointer, a frame index, two scale factors, a surface-selection flag, and a blit-mode flag:

| Argument | Meaning |
|---:|---|
| 1 | X position |
| 2 | Y position |
| 3 | graphics resource pointer |
| 4 | signed frame index |
| 5 | horizontal scale/anchor-adjustment factor |
| 6 | vertical scale/anchor-adjustment factor |
| 7 | request the optional secondary surface when nonzero |
| 8 | blit flags; zero selects the direct blit helper, nonzero selects the extended clipping/wrap helper |

The Spin/Game hover-animation caller passes its computed X, Y \`295.0\`, the graphics resource at \`0x008EA600\`, and \`game_mode + 65\`. It passes zero for arguments 5 through 8, so this caller takes the primary-surface, direct-blit route.

## Resource and frame layout

The resource fields used here are:

| Guest resource offset | Meaning |
|---:|---|
| \`+0x1C\` | primary DirectDraw surface-record pointer |
| \`+0x34\` | optional secondary DirectDraw surface-record pointer |
| \`+0x38\` | signed frame-record count |
| \`+0x40\` | pointer to 0x28-byte frame records |

The routine rejects a negative frame index and an index greater than or equal to the count, then selects:

    frame = resource + 0x40 + frame_index * 0x28

The frame record has ten 32-bit words:

| Frame offset | Use established from the blit/position paths |
|---:|---|
| \`+0x00\` | source rectangle X |
| \`+0x04\` | source rectangle Y |
| \`+0x08\` | source rectangle width; also used in the secondary-surface X transform |
| \`+0x0C\` | source rectangle height |
| \`+0x10\` | horizontal anchor offset |
| \`+0x14\` | vertical anchor offset |
| \`+0x18\` | frame width used in the position transform |
| \`+0x1C\` | frame height used in the position transform |
| \`+0x20\`, \`+0x24\` | not used by this function's draw-planning paths; retained as opaque words |

The first four words are forwarded as source-rectangle inputs to the lower blit helper. The 0x28 stride follows directly from the address calculation (\`index * 5 * 8\`).

## Surface selection

The branch at \`0x0041314C\` checks argument 7. A zero value always selects the primary path. A nonzero value checks resource \`+0x34\`; when that pointer is present, the secondary path is selected. If the pointer is null, the function falls back to the primary path.

The primary route then requires resource \`+0x1C\`; the secondary route requires the already-selected \`+0x34\` pointer. Consequently, a valid secondary surface can be drawn even when the primary surface is absent.

## Coordinate conversion

The helper \`sub_004142EC\` temporarily changes the x87 rounding mode to truncate toward zero, performs \`FISTP\`, and restores the prior control word. The calculations below use \`trunc\` to describe that conversion. The final integer coordinate operations are 32-bit operations.

Let \`x_i = trunc(x)\`, \`y_i = trunc(y)\`, \`ox = global[0x008EDE60]\`, and \`oy = global[0x008EDE54]\`.

### Primary surface (\`resource +0x1C\`)

    width_adjust  = trunc((frame_width  - 1) * scale_x + 0.5)
    height_adjust = trunc((frame_height - 1) * scale_y + 0.5)

    destination_x = x_i + anchor_x - ox - width_adjust
    destination_y = y_i + anchor_y - oy - height_adjust

### Secondary surface (\`resource +0x34\`)

The secondary route uses a complemented horizontal scale but the normal vertical scale:

    width_adjust  = trunc((frame_width  - 1) * (1 - scale_x) + 0.5)
    height_adjust = trunc((frame_height - 1) * scale_y + 0.5)

    destination_x = x_i - width_adjust - anchor_x
                    - source_rect_width - ox + frame_width
    destination_y = anchor_y - height_adjust - oy + y_i

Here \`source_rect_width\` is the frame word at \`+0x08\`. The additional width and rectangle-width terms are present in the machine code; they are not inferred from a conventional sprite-origin formula.

## Direct and extended blit helpers

Both surface paths forward the selected surface pointer and source rectangle words \`+0x00\`, \`+0x04\`, \`+0x08\`, and \`+0x0C\`.

- When argument 8 is zero, \`sub_00413120\` calls \`sub_0040E0E0\` directly.
- When argument 8 is nonzero, it calls \`sub_0040E5E0\`, which applies viewport clipping and can split a wrapped rectangle into multiple calls to \`sub_0040E0E0\`.

The extended helper tests the low flag bits: \`0x01\` enables horizontal wrap handling, \`0x02\` adjusts a negative Y position by the viewport height, and \`0x04\` adjusts a Y position at or beyond the viewport height. A nonzero value still selects the extended helper even when none of those recognized bits are set. The C planner preserves the complete flag word and reports which helper the executable selects; it does not reproduce the clipping/splitting operations themselves.

## Readable-C extraction and limits

\`manual_c/spinwin_sprite_draw.c\` implements \`spinwin_sprite_draw_plan\`. Its input is a safe host-side view of the frame count, 40-byte frame records, availability of both surfaces, the eight call arguments relevant to planning, and the current global drawing origin. Its result reports frame validity, selected surface, destination coordinates, source-rectangle words, and whether the extended blit helper is selected. The prior \`spinwin_sprite_draw_primary_surface_plan\` entry remains as a compatibility wrapper for the primary/direct route.

The implementation preserves the PE's 32-bit coordinate wraparound and uses long-double intermediates to model the x87 conversion expressions. It safely declines non-finite or out-of-range floating-point conversions rather than reproducing the PE's invalid-conversion sentinel behavior. It does not emulate viewport clipping, multi-part wrap blits, DirectDraw execution, frame decoding, or SDL presentation.

Build and run the strict-C11 tests from \`manual_c\`:

    cc -std=c11 -Wall -Wextra -Werror -pedantic \\
      spinwin_sprite_draw.c test_spinwin_sprite_draw.c -lm \\
      -o test_spinwin_sprite_draw
    ./test_spinwin_sprite_draw

The 19 tests cover frame bounds, both surface selections, fallback when the optional surface is absent, source-rectangle forwarding, primary and secondary coordinate formulas, truncation, global origins, 32-bit wraparound, flag preservation, and host-side invalid-input safety.

## Extended blit route

When the eighth argument to `sub_00413120` is nonzero, the selected surface and source rectangle are passed to `sub_0040E5E0`. Its wrap flags and rectangle-splitting behavior are reconstructed separately in [SPINWIN_EXTENDED_BLIT.md](SPINWIN_EXTENDED_BLIT.md), with a standalone C model and tests.

The primary/direct branch now has an end-to-end host-side reconstruction of `sub_0040E0E0`: `spinwin_direct_blit` combines the inclusive clip bounds, source-origin adjustment, BltFast call, and HRESULT handling. See [SPINWIN_BLIT_EXECUTION.md](SPINWIN_BLIT_EXECUTION.md). This is separate from the `sub_0040E5E0` wrap/splitting path described above.

## Complete call chain

The integrated host-side adapter connecting frame calculation, direct/wrap-aware dispatch, per-piece clipping, and BltFast execution is documented in [SPINWIN_SPRITE_PIPELINE.md](SPINWIN_SPRITE_PIPELINE.md). Its seven end-to-end tests cover both the primary direct path and the secondary wrap/split path.
