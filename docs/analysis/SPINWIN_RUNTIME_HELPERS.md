# Spin & Win runtime helpers: sub_00411420–sub_004115D0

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
