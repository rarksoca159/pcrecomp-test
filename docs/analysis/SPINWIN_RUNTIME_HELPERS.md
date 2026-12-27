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

26. **sub_004147DE — non-local exception transfer.** Restores the previous
    FS exception-chain head, restores guest ESP from the supplied registration
    frame, restores EBP from its saved slot, and tail-jumps to the requested
    target. It remains lifted because the jump is non-returning and the target
    stack is caller-defined.

27. **sub_00414812 — exception transfer thunk A.** Pops the target address
    and an auxiliary register value, exchanges the target with the top of the
    guest stack, and jumps through the popped target.

28. **sub_00414819 — exception transfer thunk B.** Performs the same
    pop/pop/exchange/tail-jump sequence as `sub_00414812`, at a distinct
    address used by another compiler-generated continuation.

29. **sub_00414820 — exception-frame registration.** Saves the current
    FS:[0] chain head, registers `sub_00414848` as the local continuation
    through `0x0041C440`, and passes the two caller arguments plus a zero
    flag to the runtime registration helper.

30. **sub_00414848 — exception-frame cleanup continuation.** Clears bit
    `0x02` in the exception-state DWORD at the second argument's `+4)
    field, then restores the prior FS-chain link and callee-saved registers.
    It shares the live stack frame created by `sub_00414820`, so it remains
    an instruction-level funclet.

31. **sub_0041486F — exception-dispatch bridge.** Forwards four stack
    arguments, the incoming EAX value, and three trailing zero DWORDs to
    `0x004166FB`. It stores the returned value into the fourth caller stack
    slot, returns it in EAX, and preserves EBX, ESI, and EDI. This is now a
    readable HLE implementation with argument, result-slot, register, and
    stack-balance tests.

32. **sub_004148A5 — guarded exception-dispatch wrapper.** Builds a local
    exception frame with `sub_004148F9` as its handler, increments its
    range/count value, and calls `0x00416F00` with the recovered arguments.
    It restores the prior FS-chain head on normal completion.

33. **sub_004148F9 — guarded-dispatch handler continuation.** On exceptional
    exit from `sub_004148A5`, rebuilds the original eight-argument frame for
    `0x004166FB` from the supplied exception context. It remains lifted so
    the handler executes against the caller's live local frame.

34. **sub_0041491E — callback try/finally entry.** Allocates a 0x34-byte
    local frame, records the prior FS:[0] chain, installs
    `sub_004149A4` as its cleanup continuation, prepares two local callback
    arguments, and calls the function pointer stored at `0x00918854`.

35. **sub_004149A4 — callback cleanup funclet.** Checks the frame-local
    completion flag. Depending on that flag, it either unlinks the nested
    exception registration or restores the original FS-chain head, then
    continues through the shared epilogue at `sub_004149CA`.

36. **sub_004149CA — callback frame epilogue.** Returns the saved status
    DWORD from the local frame, restores EDI/ESI/EBX and the caller's EBP,
    and returns using the original cdecl stack convention.

37. **sub_004149D2 — exception-state handler.** Tests the exception flags
    at the first argument's `+4` field against mask `0x66`. If already
    handled, it sets the second argument's `+0x24` state to one and returns
    one. Otherwise it dispatches the exception, optionally registers the
    continuation at `sub_00414820`, restores ESP/EBP from the context, and
    tail-jumps through the context's `+0x18` target.

38. **sub_00414A47 — exception-range boundary lookup.** Walks backward
    through 20-byte records from the count at object offset `+0x0C`, using
    signed comparisons against each record's low/high values at offsets
    `+4` and `+8`. It writes the selected index and its upper boundary
    through two output pointers and returns the corresponding record address.
    This is now a readable HLE implementation with interval-match,
    invalid-boundary, register-preservation, and stack-balance tests. A
    negative search count forms a one-past-end index; the original bounds
    check then invokes the invalid-parameter helper at `0x00416FA2`.

39. **sub_00414AC4 — destructor exception-frame registration.** Saves the
    callee-saved registers and calls `0x0041C440` with
    `sub_00414ADC` as its continuation. The registration helper owns the
    guest exception-chain setup.

40. **sub_00414ADC — destructor exception-frame epilogue.** Restores the
    saved EBP/EDI/ESI/EBX state and returns through the frame established by
    `sub_00414AC4`. It remains lifted because it is entered as a
    frame-sharing continuation.

The 13 stack-sensitive exception entries and funclets remain in the generated
translation, preserving their exact guest ESP/EBP changes, FS:[0] links,
and tail-jump behavior. The two ordinary dispatch/search routines are
replaced by readable HLE C.

## Exception-runtime tests

The HLE tests verify the eight-argument dispatch bridge, including the
incoming EAX value, three trailing zero arguments, the caller-slot result,
callee-saved registers, and cdecl stack balance. The range-lookup tests cover
signed interval matching, output indices and boundaries, the invalid-parameter
path for the negative-count one-past-end result, callee-saved registers, and
stack balance.


## Next CRT exception, arithmetic, and stream helpers: sub_00414AE4–sub_00414FF2

41. **sub_00414AE4 — exception-filter callback.** Reads the exception-record
    flags at argument one plus four. When neither unwind bit in mask `0x06`
    is set, it returns disposition `1`. Otherwise it copies argument two
    through the output pointer in argument four and returns disposition `3`.
    This is now a readable HLE routine, with both branches covered by tests.

42. **sub_00414B06 — C++ scope-unwind dispatcher.** Installs an FS:[0]
    registration record using `sub_00414AE4` as its filter, then walks the
    scope table in twelve-byte records. It updates the active try-level before
    invoking each required cleanup funclet indirectly. It remains instruction
    lifted because exception-chain and indirect-funclet execution are coupled.

43. **sub_00414B6E — active-unwind filter.** Checks the current FS:[0] record
    for handler `0x00414AE4`, follows its nested registration pointer, and
    returns one only when the saved frame pointer matches. It remains lifted
    to preserve the live guest exception-chain reads.

44. **sub_00414B91 — exception metadata save entry.** Saves the incoming
    ECX, EAX, and EBP values into the global exception metadata block at
    `0x00424CF0`, then returns while consuming one stack argument.

45. **sub_00414B9A — exception metadata save continuation.** Loads ECX from
    the caller's frame at EBP+8, stores it alongside EAX and EBP in the same
    global metadata block, and returns with the original one-argument cleanup.

46. **sub_00414BA4 — shared metadata-save epilogue.** Performs the three
    global stores and restores ECX/EBX from the shared frame. It remains
    lifted because both preceding entries branch into this live epilogue.

47. **sub_00414BB2 — CRT floating-point exception conversion.** Uses the
    current CRT floating-point context and x87 value to classify exceptional
    values, then selects the original math-error and conversion paths through
    the helpers at `0x004176E8`, `0x004176AD`, `0x00416FF8`, and
    `0x0041704B`. It remains lifted to preserve the x87 stack and status-word
    branches.

48. **sub_00414C90 — signed 64-bit division helper.** Computes a signed
    64-bit quotient from two stack-passed 64-bit operands, returns the
    quotient in EDX:EAX, and uses an unsigned magnitude-division path with
    correction for a high divisor. It remains lifted to preserve x86 divide
    fault and signed-overflow behavior.

49. **sub_00414D40 — 64-bit multiplication helper.** Multiplies two unsigned
    64-bit stack arguments and returns the low/high DWORDs in EDX:EAX. The
    HLE implementation uses defined unsigned 64-bit arithmetic, preserves
    nonvolatile registers, and reproduces the `ret 16` stack cleanup. Tests
    cover the 32-by-32 fast path and the cross-product/carry path.

50. **sub_00414D74 — buffered stream input.** Reads the requested byte count
    (`count × element_size`) from the stream object. It consumes buffered
    bytes first, uses direct block reads when possible, and falls back to
    character reads for small requests. It updates buffer cursors and stream
    EOF/error flags, returning the number of complete elements read. It remains
    lifted because its buffer and stream-handle side effects span several CRT
    helpers.

51. **sub_00414E41 — stream-input shared epilogue.** Restores the saved
    registers and frame on success, or updates the stream EOF/error bit before
    computing the number of complete elements. It remains lifted as a
    continuation that shares the caller's live frame.

52. **sub_00414E5C — buffered stream output.** Writes `count × element_size`
    bytes, copying into an existing stream buffer where possible, flushing
    full buffers, using direct block writes for large requests, and falling
    back to per-character output for small writes. It maintains stream status
    flags and returns the number of complete elements written. It remains
    lifted to preserve those CRT helper interactions.

53. **sub_00414F4D — stream-output shared epilogue.** Calculates complete
    elements written from the original request and remaining-byte count, then
    restores the shared frame and nonvolatile registers. It remains lifted as
    a frame-sharing continuation.

54. **sub_00414F66 — stream flush/commit helper.** Validates the stream state
    and requested operation, clears the pending output flag, optionally
    prepares the buffer, synchronizes the stream through the CRT flush helper,
    and returns zero or minus one. Invalid operation values set the global
    stream error to `0x16`. It remains lifted because the operation combines
    buffer mutation, helper-driven flushes, and CRT error state.

55. **sub_00414FF2 — current-stream wrapper.** Pushes the current stream
    pointer at `0x0091885C` and forwards it with the caller's first argument
    to the shared stream setup helper at `0x00415004`. It remains lifted as
    a small ABI-preserving wrapper.

For this batch, two functions now have readable HLE implementations
(`sub_00414AE4` and `sub_00414D40`). The remaining thirteen stay as
instruction-level lifted code: the exception routines depend on the live
FS:[0] chain and shared funclet frames, the division helper must retain x86
fault semantics, and the stream routines preserve interdependent CRT buffer,
handle, and status updates.

## CRT exception and arithmetic tests

The new exception-filter tests verify both disposition branches, output-pointer
publication, ECX/EDX behavior, and caller-stack balance. The 64-bit multiply
tests cover the optimized low-DWORD case, the general cross-product path,
EDX:EAX return placement, nonvolatile-register preservation, and the original
16-byte callee stack cleanup.
