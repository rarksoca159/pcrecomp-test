# Spin & Win — sprite-frame selection and primary-surface draw

This note reconstructs the ordinary primary-surface path of sub_00413120 from the supplied PE32 executable (image base 0x00400000). The accompanying C module produces an ordered draw plan. It does not access guest memory, execute the DirectDraw call, or change the Android runtime.

## Call shape used by the Spin/Game hover animation

At the beginning of sub_0040A910, selectors 2 (Spin) and 3 (Game) call sub_00413120 with these eight stack arguments:

| Argument | Value |
|---:|---|
| 1 | x = 200.0 * progress - 196.0 |
| 2 | y = 295.0 |
| 3 | resource pointer from global 0x008EA600 (Graphics/Sprites.gfx) |
| 4 | game_mode + 65 |
| 5 | 0.0 |
| 6 | 0.0 |
| 7 | 0 |
| 8 | 0 |

The first two are floating-point coordinates; the resource pointer and frame index follow them. Arguments 5 and 6 are the two anchor-adjustment factors used in the primary path. Argument 7 selects the optional second-surface path only when it is nonzero and the resource has a secondary surface at +0x34. The hover caller passes zero for all four trailing arguments and therefore uses the ordinary primary-surface route.

## Frame lookup and bounds

The resource object fields used by the function are:

| Guest resource offset | Meaning in this path |
|---:|---|
| +0x1C | Primary DirectDraw surface-record pointer |
| +0x34 | Optional second DirectDraw surface-record pointer |
| +0x38 | Signed frame-record count |
| +0x40 | Pointer to frame records |

The function rejects a negative frame index and an index greater than or equal to the count. It then calculates the selected record address as:

    frame = resource + 0x40 + frame_index * 0x28

The 0x28 stride is confirmed by the address calculation (index * 5 * 8). In the ordinary path, a null primary surface causes an immediate return. The host-side C model also checks null resource/frame pointers to avoid invalid host dereferences; the PE assumes these pointers are valid when the object is otherwise registered.

## Frame-record words and destination positioning

The ten-DWORD record layout has a proven 0x28-byte stride. The first four DWORDs at +0x00..+0x0C are forwarded unchanged to sub_0040E0E0. Their finer semantic labels are intentionally left address/offset based in the C structure rather than guessed.

The following fields are used by the coordinate calculation:

- +0x10: horizontal anchor offset.
- +0x14: vertical anchor offset.
- +0x18: frame width used by the horizontal anchor adjustment.
- +0x1C: frame height used by the vertical anchor adjustment.
- +0x20 and +0x24: not needed by this ordinary primary-surface path; preserved as opaque words in the 40-byte host record.

The conversion helper sub_004142EC sets x87 rounding control to truncate toward zero, performs FISTP, then restores the prior control word. The primary path computes:

    x_i = trunc(x)
    y_i = trunc(y)
    width_adjust  = trunc((frame_width  - 1) * scale_x + 0.5)
    height_adjust = trunc((frame_height - 1) * scale_y + 0.5)

    destination_x = x_i + anchor_x - global_origin_x - width_adjust
    destination_y = y_i + anchor_y - global_origin_y - height_adjust

The origins are read from globals 0x008EDE60 (X) and 0x008EDE54 (Y). The executable performs these coordinate additions/subtractions as 32-bit integer arithmetic; the C model preserves wraparound for the final coordinate operations.

For the actual hover call, both adjustment factors are zero, so:

    destination_x = trunc(200.0 * progress - 196.0) + anchor_x - global_origin_x
    destination_y = 295 + anchor_y - global_origin_y

This is why the X value in the preceding hover note is the coordinate passed into the sprite helper, not necessarily the final bitmap top-left after the resource frame's anchor and global origin are applied. The sprite is still drawn before the progress value is updated for the next frame.

## Primary surface blit handoff

Once the frame and primary surface are available, sub_00413120 calls:

    sub_0040E0E0(destination_x, destination_y,
                 resource_primary_surface,
                 frame_word_00, frame_word_04,
                 frame_word_08, frame_word_0C)

sub_0040E0E0 is the lower DirectDraw path: it clips the requested rectangle against the current draw bounds, adjusts the source position to preserve alignment, and issues the BltFast operation through the primary display surface. Its implementation and busy/lost-surface handling remain documented separately in SPINWIN_BLIT_EXECUTION.md.

sub_00413120 does not inspect the lower helper's return value. This C extraction therefore reports the verified blit request and coordinates, not whether the image was actually presented.

## Optional second-surface path

If argument 7 is nonzero and the resource has a non-null +0x34 secondary surface record, sub_00413120 takes a different calculation branch and calls sub_0040E5E0. If argument 7 is zero, or the secondary record is absent, it uses the ordinary +0x1C primary-surface route described above. The secondary/composite route is deliberately not included in the current C planner; it requires its own frame-field and compositing analysis.

## Readable-C extraction and limits

manual_c/spinwin_sprite_draw.c implements spinwin_sprite_draw_primary_surface_plan. Its input is a safe host-side view of the frame count, 40-byte records, primary-surface availability, floating-point call coordinates and anchor-adjustment factors, and the two current global origins. Its output preserves the selected frame, destination coordinates, and the four rectangle words passed to the lower blit helper.

The C module uses long double intermediates for the x87 conversion expression and truncates toward zero. It safely declines non-finite or out-of-range floating-point coordinates rather than reproducing the PE's invalid-conversion sentinel behavior; normal game coordinates remain in range. It models only the primary surface route, not the optional secondary surface, frame decoding, clipping, DirectDraw execution, or SDL presentation.

Build and run its strict-C11 tests from manual_c:

    cc -std=c11 -Wall -Wextra -Werror -pedantic \
      spinwin_sprite_draw.c test_spinwin_sprite_draw.c -lm \
      -o test_spinwin_sprite_draw
    ./test_spinwin_sprite_draw

The test suite contains 13 cases for frame bounds, surface checks, 0x28-byte record layout, forwarded rectangle words, coordinate truncation, anchor/origin math, the hover call's zero-adjustment path, integer wraparound, and host-side invalid-input safety.
