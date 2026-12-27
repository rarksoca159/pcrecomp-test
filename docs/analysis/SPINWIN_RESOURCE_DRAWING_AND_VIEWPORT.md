# Spin & Win sprite drawing and viewport lifecycle

This batch reconstructs ten call-target routines after the active-list reorder helper:

| Entry | Recovered role |
|---|---|
| \`sub_00412E00\` | Interpolated resource-frame draw; chooses affine or basic sprite rendering based on the optional texture/mode arguments. |
| \`sub_00412FC0\` | Legacy tile-affine frame renderer. |
| \`sub_00413120\` | Masked or ordinary tile-frame rendering path. |
| \`sub_004132E0\` | Draw a selected resource frame at an explicit origin. |
| \`sub_00413320\` | Draw a selected resource frame with caller-provided x/y offsets. |
| \`sub_00413370\` | Iterate the active-resource list, apply per-record viewport bounds, render eligible animated records, and notify their callbacks. |
| \`sub_004135D0\` | Clear all resource registration counts and reset the 512-slot active pool and its links. |
| \`sub_00413620\` | Reset viewport offsets/dimensions and delegate clipping initialization. |
| \`sub_00413670\` | Remove and reload a pending named package, rebuild resources, and clear the pending entry. |
| \`sub_004136B0\` | Resolve a name in the resource map and store the selected entry. |

## Coordinate and draw behavior

The animated frame paths use the 0x28-byte frame records indexed through the font/resource descriptor. Integer placement follows the executable's FISTP conversion (truncate toward zero); x/y origins and per-frame offsets are combined with the current viewport origin. The HLE paths preserve the distinct backend selection for affine, masked, and ordinary sprite/tile calls.

## Viewport and pool state

The viewport pass walks the ordered active-resource list with a capacity guard, saves/restores the current clipping rectangle, processes each visible record, and issues the recovered callback event. Pool reset clears 512 entries (stride 0x140), sets each previous/next link to -1, clears the five registration counts, resets head/tail to -1, and clears the allocation cursor.

## Verification coverage

The HLE tests cover each renderer's backend selection, indexed frame lookup and offset handling, empty viewport traversal, complete pool reset, viewport setup argument conversion, and pending-resource reload/map selection.
