# Spin & Win resource registry and active-object lifecycle

This batch reconstructs ten consecutive entries from \`0x004124B0\` through \`0x00412D50\`.

## Registry removal and path geometry

- \`sub_004124B0\` removes a resource pointer from the matching type-specific registry (types 1, 2, 4, 8, and 16), compacts that pointer array, decrements the registry count, and clears the object's five registration fields at \`+0xA0..+0xB0\`.
- \`sub_00412660\` releases the prior expanded path buffer, builds a forward or closed/reversed point sequence from the record's source points, and caches the summed segment length at \`+0x2C\`.

## Resource-manager initialization

- \`sub_004127B0\` resolves the current table-B resource, refreshes its pixel buffer, and runs the shared resource-manager initialization tail.
- \`sub_00412855\` is an alternate control-flow entry inside the previous routine (the original jumps into this block at \`0x0041292A\`). The HLE implementation shares the tail logic rather than copying the lifted block.
- The shared tail initializes per-resource index arrays, records the timer, calls the state/cache reset hooks, expands each resource path, and creates eligible active-resource records.
- \`sub_00412930\` is an unconditional tail-jump to the shared cleanup routine at \`0x0040A900\`.

## Active-object pool

- \`sub_00412940\` inserts a pooled record into the ordered doubly linked active list, sorting by resource key and, for the selected active key, by time.
- \`sub_00412AC0\` unlinks a pooled record, updates neighboring links or the head/tail globals, and marks both links unused.
- \`sub_00412B40\` finds a free slot in the 512-record pool, initializes the record from its source metadata, links its optional parent, inserts it into the active list, and invokes its initial callback.
- \`sub_00412C80\` snapshots per-frame fields, advances the primary/secondary countdowns, invokes the update callback when due, and retires linked records.
- \`sub_00412D50\` scans adjacent records belonging to the active key and, when the next record's \`+0x78\` timestamp is strictly less than its predecessor's \`+0x78\` timestamp, unlinks and reinserts it to restore time order.

## Verification

The self-test covers pointer-array compaction and field clearing, expanded path data and length, empty manager initialization paths, cleanup-thunk delegation, doubly linked insertion and removal, pool allocation, update snapshots/countdowns, the no-active-key reorder gate, and a timestamp-based reorder case that distinguishes the observed \`+0x78\` field from unrelated record fields. See [sprite drawing and viewport lifecycle](SPINWIN_RESOURCE_DRAWING_AND_VIEWPORT.md) for the shared renderer entries and their interior manifest aliases.


## Following manifest window (0x00413549–0x00413BBB)

The ordered manifest includes a number of overlapping entries in this span.
`sub_00413549` and `sub_004135A0` are viewport-render/epilogue continuations
owned by `sub_00413370`; `sub_004138BA`, `sub_004139DC`, `sub_004139E3`,
and `sub_00413BBB` are internal resource-group loop blocks owned by
`sub_004138A0`. They should not be reconstructed as independent C routines.
The distinct pool, viewport, package-map, status-reset, manager-reset, and
frame-pacing entrypoints in the same range already have runtime HLE
replacements and strict self-test coverage.

The resource-update descriptor walk uses a signed table count. A negative
count follows the original empty-table branch; the HLE regression test checks
that it performs no map-entry lookup, descriptor drawing, or descriptor
refresh for that malformed/empty state.
