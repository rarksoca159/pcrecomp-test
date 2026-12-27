# Spin & Win runtime helpers: sub_00411420–sub_004147CB

This note records two consecutive ten-entry reconstruction batches in PE
address order. Their generated instruction bodies are replaced by Android HLE
C implementations and portable helper functions.

## Function-by-function recovery

1. **sub_00411420 — configuration lookup wrapper.** Opens a configuration
   source through `sub_0040FB60` using the constants at `0x00424C84` and
   `0x00424C8C`. If the handle is nonzero, it queries key `0x0042480C`
   using the function's first argument as the default, then closes the handle
   through `sub_0040FB80`.
2. **sub_00411460 — point distance.** Reads four single-precision arguments
   `x1, y1, x2, y2`, computes `sqrt((x1-x2)^2 + (y1-y2)^2)`, and leaves the
   result on the shared x87 stack.
3. **sub_00411490 — point angle.** Computes the point-to-point vector and
   leaves its x87 angle result. The operand order from `FPATAN` is
   `atan2(x2-x1, y2-y1)` (angle measured from the vertical axis).
4. **sub_004114D0 — table A setup.** Clears its 0x18-byte global control
   object, then registers `sub_00411500` as its cleanup callback.
5. **sub_004114E0 — table A initializer.** Clears six DWORDs at `0x00917728`.
6. **sub_004114F0 — table A callback registration.** Registers
   `sub_00411500` with the executable's callback dispatcher.
7. **sub_00411500 — table A cleanup.** Frees each record payload referenced by
   the first DWORD of each 0x10-byte record, frees the record array, and
   clears the count (`+4`), capacity (`+8`), and array pointer (`+0x14`).
8. **sub_00411510 — table B setup.** Clears its 0x18-byte global control
   object, then registers `sub_00411540` as its cleanup callback.
9. **sub_00411520 — table B initializer.** Clears six DWORDs at `0x00917748`.
10. **sub_00411530 — table B callback registration.** Registers
    `sub_00411540` with the executable's callback dispatcher.

11. **sub_00411540 — table B cleanup callback.** Applies the shared record
    cleanup to the control block at `0x00917748`.
12. **sub_00411550 — table C setup.** Clears the six-DWORD control block at
    `0x008EDE30`, then registers `sub_00411580`.
13. **sub_00411560 — table C initializer.** Clears the six-DWORD block at
    `0x008EDE30`.
14. **sub_00411570 — table C callback registration.** Registers
    `sub_00411580`.
15. **sub_00411580 — table C cleanup callback.** Frees each record payload,
    frees the backing record array, then clears count, capacity, and array
    pointer.
16. **sub_00411590 — table D setup.** Clears the six-DWORD block at
    `0x008ED5F0`, then registers `sub_004115C0`.
17. **sub_004115A0 — table D initializer.** Clears the six-DWORD block at
    `0x008ED5F0`.
18. **sub_004115B0 — table D callback registration.** Registers
    `sub_004115C0`.
19. **sub_004115C0 — table D cleanup callback.** Uses the same per-record
    payload and backing-array cleanup as the earlier table callbacks.
20. **sub_004115D0 — selected table-B record teardown.** Resolves the current
    record using the signed index at table offset `+0x0C`. It clears the
    shared active-object pointer at `0x008EDE58` when it names the nested
    object at record offset `+8`, releases nested allocations at object
    offsets `+0x14` and `+0x18`, frees the nested object, then removes the
    record. Record removal frees the payload at record offset `+0`, shifts
    later 16-byte records left, decrements the count, and decrements the
    current index when it is at or past the new end. Invalid current indices
    return without modifying the table.
21. **sub_00411640 — drain table B.** Repeatedly sets the current record index
    at `0x00917754` to zero and calls `sub_004115D0` until the count at
    `0x0091774C` reaches zero. It then clears the shared active-record pointer
    at `0x008EDE58`. The original return value is zero for an initially empty
    table, or the final record-removal result otherwise.
22. **sub_00411670 — image/resource record loader.** Consumes the leading
    swapped dword, reads two scalar fields and a NUL-terminated cached string,
    then reads image dimensions, four IEEE float parameters, and two trailing
    scalar fields. It releases the previous pixel and auxiliary buffers,
    allocates `width * height * 2` bytes, and stores the stream's decoded
    16-bit pixels in row-major order. Float fields are copied from the stream
    without changing their bit patterns; the raw-buffer and generic-stream
    paths follow their respective original cursor/read mechanisms.

23. **sub_00411770 — viewport coordinate clipping.** Accepts a resource-record
    pointer, x/y floats, and an enable flag. When enabled, each axis checks its
    coordinate against the corresponding integer position scaled by 32 and
    the global viewport origin (`0x008ED5B8` for x, `0x00917F90` for y).
    An axis flag at object offsets `+0x2C` and `+0x30` bypasses that axis'
    viewport limit. Enabled processing always clamps negative and unordered
    coordinates to zero. With the enable flag clear, the input floats are
    copied unchanged. Outputs are stored at object offsets `+0x1C` and
    `+0x20`.


24. **sub_00411850 — 32×32 image tile renderer.** Converts the resource's
    floating-point screen position to signed tile coordinates, calculates
    the clipped tile span, and limits that span to the resource dimensions.
    It reads 16-bit tile IDs from the primary index buffer, or the alternate
    buffer at object offset `+0x18` when present. Tile ID zero and IDs at or
    beyond the tileset's count at `+0x38` are skipped. An optional 16-bit
    remap table at tileset offset `+0x44` translates valid IDs before the
    0x28-byte descriptor lookup through offset `+0x40`. Descriptor mode
    `1` calls `sub_0040E0E0`; mode `2` calls `sub_0040DFB0`. Both paths
    receive the destination position, surface, source rectangle, and 32×32
    dimensions. Negative image origins shift the first destination tile into
    the viewport while starting source traversal at resource tile zero.

25. **sub_004147CB — fixed-size stream-transfer wrapper.** Reads the two
    caller-supplied DWORD arguments, appends a fixed third argument of
    `0x40` bytes, and invokes `sub_004147AB`. The underlying helper
    acquires the active stream and forwards the three values plus the acquired
    stream handle to `0x0041648C`. The wrapper retains its cdecl return
    behavior and performs the original 12-byte temporary-argument cleanup.

## Tests

The strict-C11 helper tests validate Euclidean distance and the x87
`FPATAN` operand order. The guest HLE tests cover configuration open/query/close ordering,
default-value forwarding, x87 result-stack updates, all four table
initialization/registration paths, the table-B/C/D cleanup callbacks,
per-record freeing, and selected-record teardown. The teardown tests verify
nested allocation release order, active-object invalidation, 16-byte record
compaction, count/current-index updates, the no-record path, and stack balance.

The image record tests verify parser call order, cached-string ownership, field offsets,
old-buffer release, allocation size, 16-bit pixel ordering, generic-stream
float reads, raw-buffer cursor advancement, callee-saved registers, and stack
balance. Coordinate-clipping tests cover disabled mode, exact and exceeded
boundaries, independent axis opt-outs, negative inputs, and unordered values.
Tile-renderer tests cover both DirectDraw dispatch modes, tile-grid iteration,
transparent/unsupported entries, alternate index buffers, palette remapping,
negative-origin clipping, resource bounds, callee-saved registers, and stack balance.

## Next exception-runtime helpers: sub_004147DE–sub_00414ADC

25. **sub_004147DE — non-local exception transfer.** Restores the previous
    FS exception-chain head, then restores the saved guest ESP and EBP from
    the supplied registration frame before jumping to the requested target.
    It is deliberately kept as lifted guest code because its final jump is
    non-returning and the target stack is caller-defined.

26. **sub_00414812 and sub_00414819 — exception transfer thunks.** Both
    pop the target and an auxiliary register value, exchange the target with
    the top of the guest stack, and tail-jump. Their exact instruction-level
    stack effects are retained.

27. **sub_00414820 and sub_00414848 — exception-frame registration and
    cleanup.** The entry registers a frame through `0x0041C440`, with
    `sub_00414848` as its continuation. The cleanup continuation clears
    the handled-state bit in the exception record and restores the prior
    FS-chain link. Both remain lifted because the second address is entered
    with the first function's live frame.

28. **sub_0041486F — exception-dispatch bridge.** Forwards four stack
    arguments, the incoming EAX value, and three zero DWORDs to
    `0x004166FB`. It stores the result into the fourth caller stack slot,
    returns that result in EAX, and preserves EBX, ESI, and EDI. This wrapper
    is now a readable HLE implementation with argument and stack tests.

29. **sub_004148A5 and sub_004148F9 — guarded exception dispatch.** The
    first entry installs a temporary FS exception frame, increments its
    range/count argument, and calls `0x00416F00`. The handler continuation
    at `0x004148F9` forwards the captured exception context to
    `0x004166FB`. These are kept lifted so the protected call and its
    handler share the original guest frame.

30. **sub_0041491E, sub_004149A4, and sub_004149CA — callback try/finally
    frame.** The main entry creates a 0x34-byte local frame, links the
    cleanup handler into FS:[0], and calls the callback stored at
    `0x00918854`. Its cleanup funclet restores the previous exception
    chain according to the frame-local completion flag; the common epilogue
    restores registers and returns the saved status.

31. **sub_004149D2 — exception-state handler.** Checks the exception flags
    at the first argument's `+4` field. For handled states it marks the
    context at the second argument's `+0x24` and returns one. Otherwise it
    dispatches the exception, optionally registers the frame continuation,
    then restores ESP/EBP and tail-jumps through the continuation stored in
    the context object.

32. **sub_00414A47 — exception-range boundary lookup.** Walks backward
    through 20-byte records using signed low/high comparisons, records the
    boundary above each matching interval, writes the resulting index and
    boundary to two output pointers, and returns the corresponding record
    address. The negative search-count path returns the table-end sentinel.
    This routine is now a readable HLE implementation with interval,
    sentinel, register-preservation, and stack-balance tests.

33. **sub_00414AC4 and sub_00414ADC — destructor exception-frame wrapper.**
    The entry registers `sub_00414ADC` through `0x0041C440`; the
    continuation restores the saved EBP/EDI/ESI/EBX state. They remain
    instruction-lifted because the continuation consumes the entry's live
    stack frame.

The remaining exception funclets in this range intentionally stay in the
generated translation. They are already instruction-reconstructed, and
converting non-local transfers or frame-sharing continuations into ordinary
returning HLE functions would change their control-flow semantics.

## Exception-runtime tests

The HLE tests verify the eight-argument dispatch bridge, including the
incoming EAX value, the three trailing zero arguments, the caller-slot result,
callee-saved registers, and cdecl stack balance. The range-lookup tests cover
signed interval matching, output indices and boundaries, invalid-parameter handling for the negative-count
one-past-end result, callee-saved registers, and stack balance.
