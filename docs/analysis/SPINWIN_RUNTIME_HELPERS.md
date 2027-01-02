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

42. **sub_00414B06 — C++ scope-unwind dispatcher.** Installs the native
    FS:[0] registration record with filter `0x00414AE4` and initial try-state
    `-2`, then walks the scope table's twelve-byte records until it reaches
    the requested state or `-1`. Each transition is published to both the
    registration and caller's state slot before the cleanup decision. Required
    cleanup funclets are called indirectly after `sub_00414B9A` publishes
    their callback address and the inherited EBP context. The HLE restores the
    previous FS chain and EBX/ESI/EDI while retaining the caller's frame.
    Tests cover callback and skip branches, state publication, callback ABI,
    metadata, and stack/register restoration. The portable host does not route
    asynchronous guest exceptions raised by funclets through guest SEH.

43. **sub_00414B6E — active-unwind filter.** Reads the current FS:[0]
    registration, requires handler `0x00414AE4`, follows its context pointer,
    and returns one only when the nested saved frame marker matches the
    registration's marker. This already has a readable HLE with guarded
    guest-memory reads and tests for the matching, wrong-handler, and
    mismatched-marker cases.

44. **sub_00414B91 — exception metadata save entry.** Saves the incoming
    ECX, EAX, and EBP values into the global exception metadata block at
    `0x00424CF0`, then returns while consuming one stack argument.

45. **sub_00414B9A — exception metadata save continuation.** Loads ECX from
    the caller's frame at EBP+8, stores it alongside EAX and EBP in the same
    global metadata block, and returns with the original one-argument cleanup.

46. **sub_00414BA4 — shared metadata-save epilogue.** Performs the three
    global stores and restores ECX/EBX from the shared frame. It remains
    lifted because both preceding entries branch into this live epilogue.

47. **sub_00414BB2 — CRT floating-point exception conversion.** This
    entry now has a readable HLE implementation. It installs the process CRT
    control word, classifies infinities/NaNs, rounds finite values with
    `sub_004176AD`, and routes unmasked errors through `sub_00416FF8` or
    `sub_0041704B`. Its tests cover ST(0), control-word save/restore, helper
    argument order, infinities, quiet/signalling NaNs, and masked/unmasked
    precision exceptions. The generated duplicate body was removed so only
    the HLE implementation defines this entry.

48. **sub_00414C90 — signed 64-bit division helper.** Computes a signed
    64-bit quotient from two stack-passed 64-bit operands, returns the
    quotient in EDX:EAX, and uses an unsigned magnitude-division path with
    correction for a high divisor. It remains lifted to preserve x86 divide
    fault and signed-overflow behavior. The original timer routine
    `sub_0040F3B0` calls this after scaling its performance-counter delta by
    1000; the timer HLE performs the equivalent 64-bit scaling/division
    directly, so this low-level helper need not be separately HLE-dispatched.

49. **sub_00414D40 — 64-bit multiplication helper.** The original
    routine multiplies two unsigned 64-bit stack arguments and returns the
    low/high DWORDs in EDX:EAX. Its identified caller is `sub_0040F3B0`;
    that parent is replaced by `spinwin_timer_entry.c`, whose high-resolution
    timer path performs the equivalent wrapped `(now - base) * 1000`
    calculation with `uint64_t`. The multiplication is therefore folded
    into the timer HLE rather than exposed as a separate `sub_00414D40`
    entry shim; the native `ret 16` contract remains in the generated
    translation for any future direct caller.

50. **sub_00414D74 — buffered stream input.** This now has a readable
    HLE with the native `(buffer, element_size, element_count, stream)`
    argument order. It consumes existing buffered bytes with overlap-safe
    copying, uses aligned descriptor reads for large requests, and falls back
    to the buffered character reader for the tail. It updates the stream cursor
    and remaining-byte count, distinguishes EOF from read errors, and returns
    only complete elements on a partial read.

51. **sub_00414E41 — stream-input shared epilogue.** Restores the saved
    registers and frame on success, or updates the stream EOF/error bit before
    computing the number of complete elements. It remains lifted as a
    continuation that shares the caller's live frame.

52. **sub_00414E5C — buffered stream output.** This now has a readable
    HLE with the native `(buffer, element_size, element_count, stream)`
    argument order. It fills existing output-buffer space with overlap-safe
    copying, flushes pending bytes before aligned full-block descriptor writes,
    and uses the buffered character-output helper for a smaller tail. It
    preserves the stream's EOF/error state rules and returns only complete
    elements on a partial write.

53. **sub_00414F4D — stream-output shared epilogue.** This now has a
    readable HLE for the live parent-frame continuation. It pops EDI, ESI, and
    EBX from the active stack, restores the caller's EBP with LEAVE, and
    returns past the parent return address. EAX, ECX, EDX, flags, and x87 state
    are preserved; the element-count result is already computed by the parent.

54. **sub_00414F66 — stream flush/commit and seek helper.** This now
    has a readable HLE. It validates the stream's low status bits and the
    origin (0–2), clears the pending output flag, optionally commits buffered
    bytes for origin 1 and adds that byte count to the caller's offset, then
    flushes the stream. It applies the native text/write-state cleanup and
    buffer-size initialization rules before calling the descriptor seek helper
    with the exact descriptor, offset, and origin. It returns zero for a
    successful seek and minus one for failure; invalid state/origins publish
    CRT error `0x16`.

55. **sub_00414FF2 — current-stream setup wrapper.** This now has a
    readable HLE. It forwards the caller's first argument followed by the
    global current-stream pointer at `0x0091885C` to `sub_00415004`, returns
    the helper's EAX value and flags, and reproduces the two POP ECX results:
    the final ECX is the current-stream pointer. The wrapper retains its plain
    RET stack cleanup.

Seven functions in this range now have readable HLE implementations
(`sub_00414AE4`, `sub_00414D40`, `sub_00414D74`, `sub_00414E5C`,
`sub_00414F4D`, `sub_00414F66`, and `sub_00414FF2`). The remaining eight
stay instruction-lifted where their behavior depends on the live FS:[0] chain,
indirect exception funclets, x86 divide-fault semantics, or helper-owned
buffer transitions.

## CRT exception and arithmetic tests

The `sub_00414FF2` wrapper test verifies the exact two-argument order to
`sub_00415004`, the incoming ECX at call time, the final current-stream ECX,
EAX and flag propagation, nonvolatile-register preservation, and plain-RET
stack balance.
The `sub_00414E5C` buffered-write tests cover zero-length output,
an existing-buffer prefix, character-helper output, flush-before-block order,
short direct writes with partial-element counts, and flush failures. The shared-output-epilogue test verifies saved-register and caller-frame restoration while preserving EAX, ECX, EDX, flags, and x87 state. The
`sub_00414D74` buffered-read tests cover an existing-buffer prefix,
aligned descriptor reads, character-reader fallback, complete-element counts
on partial EOF, distinct EOF/error flags, nonvolatile-register preservation,
and cdecl stack balance. The new `sub_00414F66` stream test checks the commit/flush/seek call order,
the committed-byte offset update for origin 1, origin 2 forwarding, stream
status and buffer-size conditions, invalid-state error publication, the
zero/minus-one result mapping, preserved ESI/EDI, caller stack balance, and
the final DEC/OR flags.
The new exception-filter tests verify both disposition branches, output-pointer
publication, ECX/EDX behavior, and caller-stack balance. The scope-unwind
dispatcher tests cover FS:[0] registration and restoration, twelve-byte table
progression, the nonzero cleanup-flag skip path, callback metadata publication,
zero-argument funclet invocation with the inherited EBP/ECX, and callee-saved
register/stack restoration. The tests exercise the normal callback-return
path; they do not imply support for asynchronous guest SEH unwinding. The
64-bit multiply tests cover the optimized low-DWORD case, the general
cross-product path, EDX:EAX return placement, nonvolatile-register preservation,
and the original 16-byte callee stack cleanup.


## Next CRT heap and startup helpers: sub_00415004–sub_004153F3

56. **sub_00415004 — bounded heap-buffer acquisition wrapper.** This now
    has a readable HLE. It rejects unsigned requests above `0xFFFFFFE0`,
    calls the aligned allocator at `sub_00415030`, and returns immediately
    when allocation succeeds. A null reclamation context suppresses retry;
    otherwise it calls `sub_00418244` and repeats allocation only when that
    callback reports reclaimed capacity. The HLE preserves the caller's
    requested size in ECX, the plain-RET stack behavior, and the original
    comparison/zero-result flags.

57. **sub_00415030 — aligned heap allocation.** Checks the existing allocation
    registry through `0x0041862F`; when no matching block is available, it
    rounds a nonzero request up to a 16-byte boundary and calls the heap
    allocator in the function slot at `0x0041D108` with the process heap
    handle. Existing registered blocks are returned directly.

58. **sub_00415066 — size-product heap allocation/initialization.** This now
    has a readable HLE. It computes the low 32-bit product, rounds the
    HeapAlloc size to 16 bytes (promoting zero to one before rounding), and
    checks the allocation registry when the raw product is within the global
    cache threshold at `0x00424E84`. A cached block is zeroed for exactly the
    raw product length through `sub_00418DE0`; otherwise it calls the heap
    allocator with `HEAP_ZERO_MEMORY`. On failure, a non-null current-stream
    global enables reclamation through `sub_00418244` and a retry. The HLE
    preserves EBX/ESI/EDI, plain-RET stack behavior, and path-specific flags.

59. **sub_004150E3 — heap-buffer resize helper.** This now has a readable
    HLE. A null input buffer delegates to `sub_00414FF2`; a zero-size request
    releases the old buffer through `sub_00415203`. Pool-owned blocks first
    try `sub_00418AE4` in place, then allocate a replacement through
    `sub_0041862F` or HeapAlloc, copy the retained prefix with
    `sub_00417B70`, and release the old block through `sub_00418304`.
    Unregistered blocks use HeapReAlloc. Failed allocation can reclaim memory
    through `sub_00418244` and retry.

60. **sub_0041510D — failed-resize return continuation.** This now has a
    readable HLE. It sets EAX to zero with the native XOR flag behavior, then
    runs the shared four-register return tail using the live stack layout.

61. **sub_004151FE — resize-helper shared epilogue.** This now has a readable
    HLE. It restores EDI, ESI, EBP, and EBX from four live stack slots and
    consumes the parent return address. EAX, ECX, EDX, and incoming flags are
    preserved. The caller remains responsible for cdecl argument cleanup.

62. **sub_00415203 — heap-buffer release.** For a non-null pointer, queries the
    block registry through `0x004182D9`. A registered block is released by
    `0x00418304`; an unregistered block falls back to the imported
    `HeapFree(heap, 0, pointer)` slot at `0x0041D100`. A null pointer is a
    no-op and preserves the incoming EAX. This is now readable HLE with tests
    for all three branches and register/stack behavior.

63. **sub_00415232 — string-conversion wrapper.** This now has a readable
    HLE. It acquires the stream conversion context through `sub_00418E38`,
    calls the still instruction-lifted `sub_00415A97` with the stream, input
    value, and the address of the caller's third-argument slot, then releases
    the context through `sub_00418EC5`. It preserves the converter's EAX
    result across release and restores ESI/EDI/EBP with the original cdecl
    stack cleanup.

64. **sub_00415264 — runtime/device initialization entry.** The entry
    installs a parent FS:[0] registration with handler `0x004196CC` and
    scope metadata at `0x0041D468`. Its first zero-argument import result is
    unpacked into the four globals at `0x0091880C`–`0x00918818`. It then
    initializes the CRT descriptor table, environment and command-line state,
    runs the startup callback tables, obtains startup information, and
    dispatches the resulting object through `sub_00418F02`. The normal path
    consumes a pointer chain rooted at `[EBP-0x14]`; the exception path enters
    `sub_0041534F`, now HLE-backed, using the saved ESP at `[EBP-0x18]` and
    cleanup object at `[EBP-0x68]`. This parent entry remains instruction-
    lifted until the pointer-chain provenance and final SEH/callback teardown
    can be reproduced together without guessing.

65. **sub_0041534F — startup cleanup continuation.** This now has a
    readable HLE. It restores ESP from the active parent frame's `EBP-0x18`
    slot, releases the captured interface at `EBP-0x68` through
    `sub_00415895`, then enters the shared cleanup tail. Regression coverage
    verifies the parent-frame arguments, mode-one cleanup, object release,
    callback order, final registers, flags, and stack position.

66. **sub_0041535A — shared startup-cleanup entry.** This now has a
    readable HLE. It runs `sub_004197A4` only when the mode global at
    `0x009187EC` equals one, releases the caller-supplied object through
    `sub_004197DD`, invokes the callback slot at `0x00424D10` with
    `0xFF`, and reproduces the two explicit POPs before RET. Tests cover
    both mode branches, call order, callback argument, ECX, and stack balance.

67. **sub_0041537F — alternate startup-cleanup entry.** This now has a
    readable HLE. It shares the mode-one cleanup and object release, then
    invokes the imported callback at `0x0041D0E4` with `0xFF`. The import
    uses its stdcall argument cleanup before the continuation's RET. Tests
    verify dispatch order, callback argument, return state, and stack balance.

68. **sub_004153A3 — fixed-parameter startup initializer.** Calls
    `0x00419965(0x00010000, 0x00030000)` and returns the helper's EAX result.
    This is now a readable HLE wrapper with argument-order and stack-balance
    tests.

69. **sub_004153B5 — floating-point tolerance check.** This has a readable
    HLE and regression coverage. It computes the residual
    `B - (B / A) * A` from the executable's double constants, tests the
    ordered residual against the tolerance, and models the native zero-result
    XOR path versus the one-result comparison-flags path. Tests cover both
    outcomes, nonvolatile registers, stack balance, and preservation of the
    guest x87 stack.

70. **sub_004153F3 — processor-feature probe.** This has a readable HLE and
    regression coverage. It resolves `IsProcessorFeaturePresent`, queries
    feature zero (`PF_FLOATING_POINT_PRECISION_ERRATA`), and returns the API
    result. When the export is absent, it tail-jumps to
    `sub_004153B5`; tests cover present-export results, fallback behavior,
    flags, register preservation, and invalid caller-stack handling.

Fourteen entries in this range now have readable HLE replacements:
`sub_00415004`, `sub_00415030`, `sub_00415066`, `sub_004150E3`,
`sub_0041510D`, `sub_004151FE`, `sub_00415203`, `sub_00415232`,
`sub_004153A3`, `sub_0041535A`, `sub_0041537F`, `sub_0041534F`,
`sub_004153B5`, and `sub_004153F3`. Only `sub_00415264` remains
instruction-lifted in this range because it owns the parent startup SEH frame
and coordinates the interface-driven device initialization sequence.

The `sub_00415066` tests cover cached-block lookup and exact-length zeroing,
aligned `HEAP_ZERO_MEMORY` allocation, zero-product promotion, allocation
failure with and without a current stream, reclaim-and-retry, failed reclaim,
and over-limit products. They verify the heap/import arguments, nonvolatile
register restoration, ECX after the native POP, and the final CMP/TEST/ADD flags.
The new `sub_004150E3` tests cover null-buffer allocation, zero-size release,
in-place pool resizing, pool replacement/copy/free, HeapAlloc fallback,
HeapReAlloc for unregistered blocks, reclamation and retry, and over-limit
requests. The shared-tail regression tests also verify both resize continuations' exact saved-register order, plain-RET stack cleanup, zero-result flags, and preserved EAX/flags on the shared tail.
The `sub_00415004` tests cover immediate allocation success, null-context
no-retry behavior, successful reclamation followed by an allocation retry,
failed reclamation, and the inclusive `0xFFFFFFE0` size boundary. They also
check helper argument order, ECX restoration, result flags, and plain-RET
stack behavior.
The `sub_00415232` wrapper test checks context acquisition, the exact
three-argument converter call (including the address of the third argument
slot), release ordering and stream cleanup, converter-result preservation,
nonvolatile-register restoration, and cdecl stack balance.
## CRT heap-release and startup-wrapper tests

The heap-release tests cover null-pointer no-op behavior, registered-block
release, and the imported HeapFree fallback with exact argument order. They
also verify ESI preservation and cdecl stack balance. The fixed-parameter
initializer test checks both constants, the helper return value, and stack
balance.


## Next locale formatting and CRT termination helpers: sub_0041541C–sub_004158A6

71. **sub_0041541C — locale-aware numeric-string normalization.** Uses the CRT
    character-classification helpers and locale table at `0x00424FBC` to
    locate the numeric-run boundary. It then rotates the configured decimal
    separator (`0x00424FB4`) through the remaining text. It remains lifted
    because the byte rotation and locale-dependent classification are tightly
    coupled to the executable's CRT state.

72. **sub_00415476 — trim fractional trailing zeros.** Locates the configured
    decimal separator, scans to the exponent marker or terminator, removes
    trailing fractional zeroes, and removes the separator when the fractional
    portion becomes empty. The exponent suffix is retained. This is now a
    readable HLE implementation with tests for exponent preservation, empty
    fractions, and significant trailing digits.

73. **sub_004154C4 — large-double threshold check.** Compares the input double
    against the constant at `0x0041D458` (`2^33`) and returns one when the
    value is greater than or equal to the threshold. An unordered comparison
    follows the original false-result path. This is now readable HLE with
    below-boundary, exact-boundary, and NaN tests.

74. **sub_004154DC — CRT numeric decomposition wrapper.** This now has a
    readable HLE. Nonzero mode calls `sub_00419F68` with the wrapper-local
    two-DWORD record and copies both words to the caller's output. Zero mode
    calls `sub_00419F95` with the address of the caller's end-pointer slot
    and copies the parser-updated pointer to output[0]. Both paths return the
    output pointer and preserve the converter's flags and cdecl stack contract.

75. **sub_0041551A — scientific numeric formatter.** Converts the
    pointed-to binary64 value through `0x0041A137`, rounds the requested
    significant digits, and writes the sign, locale decimal separator, and
    signed three-digit exponent. It reuses the shared decimal record during
    recursive formatting and supports uppercase `E`. This is now a readable
    HLE; tests cover the pointer argument ABI, rounding carry, zero, recursive
    reuse, exponent case, and register/stack preservation.

76. **sub_0041561E — fixed numeric formatter.** Converts the pointed-to
    binary64 value into the CRT decimal record, rounds scale plus precision
    digits, writes the sign and integer part, and inserts the configured
    decimal separator. Nonpositive scales receive a leading zero; negative
    scales receive fractional zero padding. The recursive path reuses the
    shared decimal record. This now has a readable HLE and tests for positive
    and negative values, zero padding, zero precision, and recursive state.

77. **sub_004156FC — general numeric conversion preparer.** Converts the
    pointed-to binary64 value into the shared decimal record, rounds the
    requested significant digits, and stores the record, adjusted decimal
    exponent, and scale-growth flag at `0x009187F0`–`0x009187FC`. It selects
    fixed output for exponents from -4 through precision - 1, otherwise
    scientific output; a scale increase trims the last digit on the fixed
    path. This is now a readable HLE with tests for both format branches,
    signed exponents, rounding carry, argument forwarding, and recursion-state
    cleanup.

78. **sub_00415797 — guarded scientific-format wrapper.** Sets the formatter
    recursion flag at `0x009187F4`, calls `sub_0041551A` with four arguments,
    and clears the flag before returning. This is now a readable HLE wrapper;
    tests verify its argument order, return value, and flag reset.

79. **sub_004157BE — guarded fixed-format wrapper.** Sets the same recursion
    flag, calls `sub_0041561E` with three arguments, then clears the flag.
    This is now readable HLE with argument-forwarding and state-reset tests.

80. **sub_004157E1 — numeric format dispatcher.** Routes `e` and `E` to
    `sub_0041551A`, `f` to `sub_0041561E`, and other conversion letters
    to `sub_004156FC`, preserving the original argument subsets and return
    value. This is now readable HLE with one test for each dispatch branch.

81. **sub_00415832 — prefix-space string shifter.** Measures the existing
    NUL-terminated string, then uses overlap-safe `sub_00414320` to move it
    right by the requested offset, including the terminator. A zero offset is
    a no-op. This is now readable HLE, with the helper call arguments and
    cdecl stack behavior tested.

82. **sub_00415857 — startup callback and cleanup-table runner.** Invokes the
    optional callback at `0x00424CDC`, then walks the static ranges
    [`0x0041F034`, `0x0041F048`) and [`0x0041F000`, `0x0041F030`)
    through `sub_0041593F`. This is now a readable HLE. Tests verify the
    optional callback runs first, both table ranges are forwarded in native
    order, a null optional callback is skipped, and the caller stack is
    balanced. The callback-table helper has separate tests for null table
    slots and ESI preservation.

83. **sub_00415884 — CRT normal-termination wrapper.** Forwards
    `(exit_code, 0, 0)` to `sub_004158A6`. This is now a readable HLE
    wrapper.

84. **sub_00415895 — CRT reduced-cleanup termination wrapper.** Forwards
    `(exit_code, 1, 0)` to `sub_004158A6`. This is now a readable HLE
    wrapper.

85. **sub_004158A6 — CRT termination dispatcher.** Checks the exit-in-progress
    flag at `0x00918848`; a reentrant call first obtains the current process
    and attempts `TerminateProcess` with the original exit code. It then
    records the exit state at `0x00918844` and `0x00918840`. Mode zero
    invokes the registered on-exit callbacks in reverse order, skips null
    entries, and drains the normal-only callback range
    [`0x0041F04C`, `0x0041F054`). Both modes drain the common callback
    range [`0x0041F058`, `0x0041F060`). A zero third argument marks exit
    in progress and calls `ExitProcess`; a nonzero third argument returns to
    the caller after cleanup. This is now a readable HLE implementation.

The readable HLE implementations in this numeric-formatting and startup slice
include `sub_00415476`, `sub_004154C4`, `sub_004154DC`,
`sub_0041551A`, `sub_0041561E`, `sub_004156FC`, `sub_00415797`,
`sub_004157BE`, `sub_004157E1`, `sub_00415832`, `sub_00415857`,
`sub_00415884`, `sub_00415895`, and now `sub_004158A6`; the
termination dispatcher was the remaining instruction-lifted entry in this
slice.

The `sub_004154DC` tests check both descriptor modes, the exact parser call
arguments, the local two-DWORD record copy, the alternate parser's end-pointer
write-back, the output pointer/ECX results, and preservation of parser flags
and caller stack balance.
## Locale-formatting and CRT termination tests

The tests verify decimal-zero trimming and exponent preservation, the `2^33`
double threshold including unordered values, scientific/fixed/general format
dispatch and argument ordering, the guarded formatter flag reset, overlap-safe
string-shift arguments, optional startup callback ordering and null handling,
both termination-wrapper argument sets, reverse-order on-exit callbacks,
null-slot skipping, cleanup-table ordering, reduced-cleanup behavior,
ExitProcess argument forwarding, reentrant TerminateProcess handling, and
callee-saved register and stack preservation.


## Next CRT callback-table, heap-size, and formatted-output helpers: sub_0041593F–sub_00415F1D

86. **sub_0041593F — callback-table runner.** Walks the half-open DWORD
    range supplied by its two arguments, skips null entries, and invokes
    each non-null callback with no arguments. This is now a readable HLE
    implementation. Tests cover multiple callbacks, null-slot skipping,
    an empty range, ESI preservation, and cdecl stack balance.

87. **sub_00415959 — allocation-size query.** Checks the private allocation
    registry through sub_004182D9. For a registered block, it reads the
    recorded size at pointer - 4 and subtracts the allocator's nine-byte
    header. Otherwise it calls the imported HeapSize slot at 0x0041D0AC
    with the process heap at 0x00919D7C, zero flags, and the original
    pointer. This is now a readable HLE implementation with both allocator
    and Win32 fallback paths tested.

88. **sub_00415982 — CRT stream-buffer character output.** Validates stream
    state and write mode, prepares or clears the buffer as required, updates
    the stream's error flags, and forwards buffered or direct output through
    the CRT low-level writer. This is now a readable HLE implementation.
    Tests cover rejected stream modes, unbuffered writes, buffer flushes,
    short-write error reporting, register preservation, and stack balance.

89. **sub_00415A97 — variadic formatted-output parser.** Establishes the
    native 0x248-byte local conversion workspace, parses flags, width,
    precision, length modifiers, and conversion characters, and advances the
    caller's va_list cursor through the recovered argument readers. It
    formats integer, pointer, narrow/wide string, character, and floating
    conversions; handles the length-prefixed %Z form and %n count stores; and
    emits output through sub_004161D8 while maintaining the native output
    count at [EBP-0x14]. This is now a readable HLE implementation. Tests
    cover literal output, string/integer conversions, star width/precision,
    %n, UTF-16 strings, %Z descriptors, floating output, writer failure,
    register preservation, va_list advancement, and stack balance.

90–100. **Internal continuation labels within sub_00415A97.** These
    addresses are basic-block targets inside the single variadic formatter,
    not independent functions with their own call/return boundaries. They
    share the parser's 0x248-byte frame, conversion state, va_list cursor,
    and scratch buffer. Their behavior is covered by the sub_00415A97 HLE:
    format-table dispatch, width/precision parsing, narrow/wide string and
    character conversion, floating conversion, null-string fallback, and
    integer prefix/output preparation. In particular, sub_00415AC3 is the
    short continuation reached by the parser's jump from 0x00415AC1; it
    reloads live frame values before entering the common dispatch loop.
    These labels are not separate outstanding HLE targets.

For this slice, four standalone entries have readable HLE replacements:
sub_0041593F, sub_00415959, sub_00415982, and sub_00415A97. The internal
formatter labels 90–100 are subsumed by sub_00415A97 and should not be counted
as independently lifted routines.

## Callback-table, stream-output, and formatted-output tests

The HLE tests verify callback ordering, null callback skipping, empty ranges,
the private allocator's recorded-size calculation, the imported HeapSize
fallback arguments, stream-mode validation, direct and buffered output,
short-write error flags, format conversion and argument forwarding,
va_list advancement, %n stores, wide-character conversion, output failure,
callee-saved register preservation, and caller stack balance.


## Next CRT integer-formatting and output helpers: sub_00415F70–sub_0041620D

101–113. **Internal integer-format and epilogue blocks within
     sub_00415A97.** These labels continue the same formatter body through
     integer argument retrieval, signed/unsigned normalization, precision
     handling, digit generation, alternate-form prefixes, field padding,
     output emission, next-character dispatch, and the shared epilogue.
     They use the parent routine's live va_list cursor and local conversion
     buffer and do not have independent function prologues. Their behavior
     is covered by the sub_00415A97 HLE, so these labels are not separate
     outstanding targets.

114. **sub_004161D8 — buffered stream character writer.** Decrements the
     stream's remaining buffer count and writes the character directly when
     space remains. If the buffer is full, it calls sub_00415982. It then
     increments the caller's output count or sets it to -1 on EOF. This
     is now a readable HLE implementation with direct-buffer, flush, EOF,
     EBP-preservation, and stack-balance tests.

115. **sub_0041620D — repeated-character output helper.** Calls
     sub_004161D8 the requested number of times, stopping when the output
     counter becomes -1. It preserves ESI/EDI and returns immediately for
     nonpositive signed counts. This is now a readable HLE implementation
     with repetition-count, early-error, register-preservation, and
     stack-balance tests.

The standalone HLE replacements in this section are sub_004161D8 and
sub_0041620D. Labels 101–113 are internal blocks of sub_00415A97 and are
covered by its formatted-output parser HLE rather than being independently
lifted functions.

## Buffered character and repeated-output tests

The new tests cover direct buffered writes, full-buffer delegation,
EOF/error publication through the output-count pointer, repeated-character
argument forwarding, early termination, nonpositive counts, callee-saved
registers, and caller stack balance.


## Next CRT byte-stream, FILE lifecycle, and string helpers: sub_0041623E–sub_00416680

116. **sub_0041623E — bounded byte-stream writer.** Reads the requested
     number of bytes from the source buffer and emits each byte through
     sub_004161D8. Embedded NUL bytes are preserved as data. It stops when
     the shared output counter becomes EOF. This is now readable HLE with
     byte forwarding, early failure, signed-count, register, and stack tests.

117. **sub_00416276 — DWORD va_list reader.** Advances the caller's va_list
     cursor by four bytes and returns the consumed DWORD. This is now
     readable HLE with cursor-advance and return-value tests.

118. **sub_00416283 — QWORD va_list reader.** Advances the cursor by eight
     bytes and returns the low/high DWORDs in EAX and EDX. This is now
     readable HLE with both halves, ECX cursor state, and stack tests.

119. **sub_00416293 — WORD va_list reader.** Reads the low WORD from the
     current argument slot while advancing the cursor by four bytes. The
     high half of EAX remains from the updated cursor value. This is now
     readable HLE with the original partial-register behavior tested.

120. **sub_004162A1 — CRT descriptor close.** Validates the descriptor
     against the CRT page table and its live flag, obtains the backing OS
     handle, and avoids closing a shared stdout/stderr handle when both
     standard descriptors refer to the same handle. Otherwise it calls the
     imported CloseHandle path; on failure it retrieves GetLastError and
     maps the result through the CRT errno table. It releases the page record
     and clears its descriptor flags on the close path. This is now a
     readable HLE implementation. Tests cover successful close, error
     retrieval/mapping, standard-handle aliasing, invalid bounds, page
     release, callee-saved registers, and cdecl stack balance.

121. **sub_00416354 — stream-buffer release/reset helper.** For a stream
     with active buffered-write state, calls sub_00415203 with the buffer,
     clears the corresponding mode bits, and zeros the current pointer,
     buffer pointer, and count. This is now readable HLE with active and
     inactive stream-state tests.

122. **sub_0041637F — CRT stream close wrapper.** A null stream
     forwards mode zero to sub_0041641F and returns its result unchanged.
     A non-null stream first flushes through sub_004163BA; a nonzero flush
     result returns -1 immediately. When byte [stream+0x0D] has bit 0x40 set,
     it calls sub_0041A6FF with the descriptor at [stream+0x10], then
     collapses the callback result to 0 or -1 using the native NEG/SBB
     sequence. Without that bit, a successful flush returns zero. This is
     now a readable HLE implementation. Tests cover close-all forwarding,
     flush failure/short-circuit, the no-callback branch, callback argument
     forwarding, both callback results, EFLAGS from SBB, register
     preservation, and cdecl stack balance.

123. **sub_004163BA — buffered stream flush.** For a write-mode stream with
     pending bytes, calls the low-level writer at 0x00417EA5 with the
     descriptor, buffer, and byte count. A short write sets the stream error
     flag; successful line-buffered output clears the write-state bit. It
     always resets the buffer cursor/count. This is now readable HLE with
     successful, short-write, and inactive-mode tests.

124. **sub_00416416 — close-all stream wrapper.** Pushes mode one,
     calls sub_0041641F, then pops the argument into ECX before returning.
     This is already a readable HLE forwarding entry. Its integration test
     verifies the mode, worker result, ECX value, and caller stack balance.

125. **sub_0041641F — stream-table flush/close dispatcher.** Walks the
     pointer table at the global table base up to the current stream
     capacity. It skips null entries and streams whose low flag byte has no
     bits in 0x83. In mode one it invokes sub_0041637F for each live stream
     and returns the count of results other than -1. In mode zero it calls
     sub_0041637F only for writable streams (flag bit 0x02) and returns -1
     if any selected call fails. Other modes do no work and return zero.
     This is now a readable HLE implementation. Tests cover close counts,
     null/unused slots, write-only flush selection, aggregate errors,
     unsupported modes, empty tables, callee-saved registers, lazy flags,
     and cdecl stack balance.

126. **sub_0041648C — CRT file-open mode parser.** Parses the initial
     `r`, `w`, or `a` mode, then applies the supported `+`, `b`, `t`,
     `c`, `n`, `D`, `R`, `S`, and `T` modifiers. It forwards the
     filename, accumulated open flags, sharing mode, and permission 0x1A4
     to `sub_0041A756`. On success it initializes the FILE record and
     increments the CRT open-stream count. An invalid initial mode returns
     NULL without opening; an unknown or repeated/conflicting suffix stops
     modifier parsing and opens with the flags accumulated so far. This is
     now a readable HLE with regression coverage for the parser and epilogue.

127. **sub_004164D0 — file-open modifier continuation.** This is an
     interior continuation in the active `sub_0041648C` frame, not an
     independent callable routine. Its modifier loop is now covered by the
     `sub_0041648C` HLE and its focused tests.

128. **sub_004165F7 — file-open parser epilogue.** Restores EDI, ESI,
     EBX, and the caller's EBP from the active parser frame, preserves EAX,
     and performs the shared LEAVE/RET cleanup. This is a readable HLE
     epilogue; tests verify register restoration, EAX preservation, stack
     position, and that it makes no helper calls.

129. **sub_004165FC — CRT FILE-slot acquisition.** Scans the global
     FILE pointer table for the first null or unused record. It skips records
     whose flag byte intersects 0x83, allocates 0x20 bytes at the first null
     slot, and initializes the six native fields before returning the record.
     A full table or failed allocation returns NULL. This is now a readable
     HLE; tests cover occupied/free entries, allocation success/failure,
     exact field initialization, callee-saved registers, and stack balance.

130. **sub_00416680 — optimized strlen.** Uses an alignment prologue and
     word-at-a-time zero-byte detection to return the byte length of a
     NUL-terminated string. This is now readable HLE; tests cover empty and
     unaligned strings spanning multiple words.

For this section, fourteen entries have readable HLE replacements:
sub_0041623E, sub_00416276, sub_00416283, sub_00416293, sub_004162A1,
sub_00416354, sub_0041637F, sub_004163BA, sub_00416416, sub_0041641F,
sub_0041648C, sub_004165FC, sub_004165F7, and sub_00416680. All
standalone entries in this subsection now have readable HLE replacements.

## FILE-slot acquisition tests

The FILE-slot tests cover skipping active flag combinations, reusing a free
record, allocating and registering a 0x20-byte record, allocation failure,
a full table, zero capacity, exact FILE-field initialization, preserved
uninitialized fields, callee-saved registers, and cdecl stack balance.

## Stream-open mode parser tests

The tests cover the `r`, `w`, and `a` base modes; sharing and permission
forwarding; plus, binary, text, commit, no-commit, and other supported
modifiers; duplicate and conflicting modifiers; and unknown suffixes.
They also verify invalid initial-mode rejection, failed-open behavior,
FILE-record initialization and open-count updates, saved registers, lazy
flags, and cdecl stack balance.

## Byte-stream, va_list, stream-flush, and descriptor-close tests

The new tests verify embedded-NUL byte forwarding, EOF early termination,
signed byte-count handling, DWORD/QWORD/WORD va_list cursor movement,
partial-register behavior for WORD fetches, stream-buffer release/reset,
low-level descriptor-write arguments, short-write error publication,
buffer cursor reset, descriptor-page validation and release, CloseHandle and
GetLastError argument/order behavior, errno mapping, standard-handle alias
avoidance, stream close-all forwarding, stream-table close counts,
write-only flush selection, aggregate stream failures, unsupported/empty
table modes, wrapper result and ECX propagation, SBB flags, callee-saved
register preservation, stack balance, and strlen results for empty and
unaligned strings.


## Next CRT C++ exception-dispatch helpers: sub_004166FB–sub_00416B71

131. **sub_004166FB — C++ exception-handler entry.** Validates the
     MSVC EH registration signature 0x19930520, distinguishes unwind from
     dispatch using the exception flags, and delegates eligible unwind to
     sub_00416A42. During dispatch it invokes the exception-owned language
     handler when the C++ throw metadata version is newer than 0x19930520;
     otherwise it calls sub_00416796 for generic catch search. The language
     handler receives eight native arguments, with the final value narrowed
     to a byte. This is now a readable HLE; tests cover both dispatch paths,
     unwind gating, invalid signatures, return values, and frame restoration.

## C++ exception-handler entry tests

The tests cover ordinary exception catch-search forwarding, the MSVC throw
signature boundary, exception-owned language-handler dispatch and byte
argument narrowing, unwind delegation, null-scope and nested-frame unwind
suppression, empty scope state, invalid EH signature handling, nonvolatile
register restoration, and cdecl stack balance.

132. **sub_00416796 — C++ exception-search routine.** Validates the
     MSVC exception record, resolves the active function's try-block table,
     and walks its 20-byte try-block records. For each eligible record it
     checks the 16-byte HandlerType entries against the thrown object's
     CatchableTypeArray through sub_004169E5. A match is forwarded with the
     original frame/context arguments to sub_00416AF6; unmatched records
     continue through the table. The zero-third-parameter active-exception
     form is resolved through the CRT exception globals, while non-C++
     records are delegated to sub_0041693D. This is now readable HLE.

## C++ exception-search tests

The tests cover try-level range filtering, multiple HandlerType and
CatchableType candidates, the exact 11-argument object-handler call,
no-match traversal, post-search exception cleanup, generic SEH fallback,
active-exception global lookup, nonvolatile register restoration, and
cdecl stack balance.

133. **sub_00416866 — catchable-type search continuation.** Advances through
     the function's handler metadata and catchable-type records, then either
     invokes a matching handler or resumes the search. It remains lifted as
     an entry into sub_00416796's active stack frame.

134. **sub_004168EF — exception-search continuation.** Completes the current
     candidate/handler branch and rejoins the outer search loop. It remains
     lifted because it uses the parent routine's EBP locals and saved
     registers.

135. **sub_0041693D — catchable-handler table search.** Gives the
     optional CRT exception callback a seven-argument precheck, then obtains
     the active try-block range through sub_00414A47. It walks 20-byte
     try-block records, filters by the active try level, and inspects the
     final 16-byte HandlerType entry. A missing TypeDescriptor or an empty
     decorated name dispatches through sub_00416AF6 with the native eleven
     arguments. It now has a readable HLE; tests cover precheck short-circuit,
     precheck fall-through, table bounds, level filtering, descriptor-name
     filtering, exact invoker arguments, register restoration, and stack
     balance.

136. **sub_004169E5 — catchable-type compatibility test.** Compares the
     thrown and requested TypeDescriptors, using the CRT type-name
     comparison helper when descriptor pointers differ. It then applies the
     catchable-type property and exception-attribute compatibility rules.
     This is now readable HLE, with tests for pointer identity, decorated-name
     comparison, mismatches, null descriptors, and flag combinations.

137. **sub_00416A42 — C++ exception-frame handler.** Installs an FS:[0]
     exception frame, walks catchable types, and dispatches matching
     handlers while maintaining the active exception state. It remains
     lifted because it owns an SEH frame and has exception cleanup paths.

138. **sub_00416A74 — catchable-type loop continuation.** Checks each
     catchable type against the current handler's type/attribute metadata
     and advances the active index. It remains lifted as a continuation of
     sub_00416A42's stack frame.

139. **sub_00416AA9 — exception-record check continuation.** Calls the
     exception-record discriminator using a pointer stored in the parent
     frame. It remains lifted because that local pointer and the SEH frame
     belong to sub_00416A42.

140. **sub_00416AB3 — exception-handler unwind continuation.** Restores
     the saved stack pointer, marks the handler state as failed, reloads
     the frame's object/type state, and resumes catchable-type lookup. It
     remains lifted as a parent-frame continuation.

141. **sub_00416AC3 — catchable-type advance continuation.** Loads the next
     catchable type from the metadata array and re-enters the shared search
     loop. It remains lifted because it uses the parent frame's local index.

142. **sub_00416ACE — exception-frame epilogue continuation.** Stores the
     selected handler state, restores FS:[0], and releases the saved
     registers and stack frame. It remains lifted because it is the shared
     handler's frame-dependent exit path.

143. **sub_00416AE0 — Microsoft exception-record discriminator.** Checks
     whether the exception code is 0xE06D7363 and tail-jumps to the common
     C++ exception handler on a match. It remains instruction-lifted because
     that tail target is a continuation in the same generated exception
     handler body and owns its SEH frame.

144. **sub_00416AF6 — exception-object handler invoker.** Handles an
     optional CatchableType through sub_00416CA7, selects the explicit handler
     context or establisher frame for sub_00414820, and invokes the C++ frame
     handler through sub_00416A42. It advances the establisher's try state,
     calls the protected object-copy wrapper with the HandlerType callback
     at +0x0C, and transfers a constructed object through sub_004147DE.
     This is now readable HLE; tests cover both optional-argument paths,
     helper argument order, try-state write-back, object/no-object results,
     register preservation, and cdecl stack balance.

145. **sub_00416B71 — protected exception-object copy wrapper.** Installs
     the native FS:[0] registration frame, saves the parent's try-state and
     the two C++ exception globals, then temporarily publishes the exception
     record and dispatch context. It invokes the five-argument native bridge
     at 0x004148A5, restores the try-state and globals, and checks the MSVC
     exception signature before consulting 0x00414B6E and conditionally
     invoking catch-object cleanup at 0x00416E6B. This is now readable HLE.
     Tests verify bridge argument order, live SEH/global/try-state values,
     restoration of the parent frame and globals, C++ signature filtering,
     conditional cleanup, nonvolatile registers, and cdecl stack balance.
     Asynchronous guest exceptions raised inside the bridge are still not
     dispatched by the portable host.

For this batch, three functions now have readable HLE replacements:
sub_004169E5, sub_00416AF6, and sub_00416B71. The other twelve remain
instruction-lifted, including the C++ exception search and frame-handler
paths, catchable-type loop continuations, and SEH frame continuations.

## C++ exception type-matching and protected-copy tests

The type-matching tests verify TypeDescriptor identity, decorated-name
comparison argument order, null-descriptor handling, catchable-property
requirements, exception-attribute conflicts, callee-saved registers, and
cdecl stack balance. The protected-copy tests verify all five bridge
arguments, SEH/global/try-state publication and restoration, MSVC exception
signature filtering, conditional catch-object cleanup, nonvolatile-register
preservation, and stack balance.


## Next CRT C++ exception and RTTI helpers: sub_00416BFE–sub_00416F00

146. **sub_00416BFE — exception-frame epilogue.** Its 15 bytes at
     VA/file offset 0x00416BFE/0x16BFE are
     `8B 4D F0 64 89 0D 00 00 00 00 5F 5E 5B C9 C3`. It restores FS:[0]
     from [EBP-0x10], pops EDI/ESI/EBX, and performs LEAVE/RET. This is
     already a readable HLE; the shared-epilogue regression test verifies
     the FS link, restored registers, preserved EAX, caller EBP, and ESP.

147. **sub_00416C0D — exception-record validation wrapper.** Its
     10-byte body at VA/file offset 0x00416C0D/0x16C0D pushes [EBP-0x14],
     calls sub_00416C7D, pops the argument into ECX, and returns. This is
     already a readable HLE using the same record validator. Tests cover a
     valid EXCEPTION_POINTERS record and a null pointer, including the
     boolean result, ECX, and cdecl stack balance.

148. **sub_00416C17 — exception-frame unwind continuation.** The
     23-byte sequence at VA/file offset 0x00416C17/0x16C17 restores ESP from
     [EBP-0x18], clears [EBP-0x2C], calls sub_00414B06 with
     (&[EBP-0x10], -1), zeros EAX, and tail-enters sub_00416BFE. This is now
     a readable HLE. Tests verify the unwind-helper arguments and inherited
     frame, local-state reset, zero result/flags, FS restoration, nonvolatile
     registers, caller EBP, and final ESP. Guest exceptions raised
     asynchronously by scope callbacks still cannot unwind through the
     portable host's guest SEH chain.

149. **sub_00416C2F — C++ exception dispatch continuation.** The 78-byte
     body at VA/file offset 0x00416C2F/0x16C2F clears EBX, loads the exception
     record/output pointers from the inherited EBP frame, publishes the
     object slot from [EBP-0x28] and the two metadata globals at 0x0091884C
     and 0x00918850, then checks exception code 0xE06D7363, parameter count
     3, and MSVC magic 0x19930520. It also gates on [EBP-0x24] == 0 and
     [EBP-0x2C] != 0 before calling the CRT filter at 0x00414B6E and the
     protected cleanup helper at 0x00416E6B. The filter result is passed as
     the cleanup helper's ignored second cdecl argument. This is now a
     readable HLE. Tests cover metadata publication, the accepted and
     rejected filter paths, cleanup-state and exception-code gates, compare
     flags, register results, and stack balance.

150. **sub_00416C37 — interior C++ exception-dispatch continuation.**
     Its 70-byte body at VA/file offset 0x00416C37/0x16C37 begins
     `8B 45 D8 89 46 FC 8B 45 E4 A3 4C 88 91 00 8B 45 E0 A3 50 88 91 00`.
     It is the first instruction after the three-register setup at
     0x00416C2F, not a separate native prologue: EBX is the inherited zero
     comparison value, ESI is the output slot, and EDI is the EXCEPTION_RECORD.
     The readable HLE implements the continuation using those inherited
     registers, publishes the object/type/catch metadata, validates the MSVC
     exception signature and parent-state gates, and conditionally runs the
     filter and protected cleanup helpers. It deliberately does not recreate
     the preceding XOR/MOV setup. Its regression tests exercise the accepted
     record, false filter result, both parent-state gates, register contract,
     comparison flags, and RET stack balance.

151. **sub_00416C7D — Microsoft C++ exception-record validator.** Accepts
     an EXCEPTION_POINTERS structure and validates its EXCEPTION_RECORD:
     exception code 0xE06D7363, three information parameters, compiler
     magic 0x19930520, and a zero third parameter. This is now readable HLE
     with tests for every validation field and null input.

152. **sub_00416CA7 — C++ catch-object construction/assignment handler.**
     Installs the native FS:[0] registration frame and resolves the
     HandlerType descriptor and catch-object displacement. It handles
     reference catches, simple pointer-sized catches, non-simple raw copies,
     and user-defined copy callbacks (including the array-count argument).
     It applies the CatchableType PMD through sub_00416ED2, validates source,
     destination, and callback pointers, and enters sub_00416FA2 on explicit
     validation failure before restoring the previous FS link. This is now
     readable HLE. Tests cover each copy form, PMD results, callback ECX and
     stack arguments, pointer-failure cleanup under the installed SEH link,
     descriptor fast paths, register restoration, and cdecl stack balance.
     Guest exception unwinding raised asynchronously by a copy callback is
     still not dispatched by the portable host.

153. **sub_00416E4C — catch-handler SEH epilogue.** Its 19-byte body at
     VA/file offset 0x00416E4C/0x16E4C is
     `83 4D FC FF 8B 4D F0 64 89 0D 00 00 00 00 5F 5E 5B C9 C3`.
     It marks [EBP-4] complete with OR -1, restores FS:[0] from [EBP-0x10],
     pops EDI/ESI/EBX, then performs LEAVE/RET. This is now readable HLE.
     Tests verify try-state completion, FS-chain restoration, all saved
     registers, EAX/EDX preservation, parent-frame restoration, and the
     final OR flags.

154. **sub_00416E5F — constant-success exception callback.** Returns one
     without inspecting arguments or changing state. This is now readable
     HLE with a return-value and stack-balance test.

155. **sub_00416E63 — CRT cleanup unwind continuation.** Its eight-byte
     body at VA/file offset 0x00416E63/0x16E63 is
     `8B 65 E8 E9 E1 00 00 00`: MOV ESP,[EBP-0x18], then JMP 0x00416F4C.
     This is a tail transfer, not a guest CALL; the saved ESP still points
     at the original caller's return address. The readable HLE restores that
     parent-frame ESP and directly enters the existing 0x00416F4C HLE, without
     adding a synthetic guest return address. Tests set the saved ESP
     different from the continuation's incoming ESP and verify that the
     common handler builds its SEH frame on the restored stack, completes the
     terminal state, restores FS:[0], and returns through the original stack.

156. **sub_00416E6B — protected catch-object cleanup helper.** The
     original 86-byte body at VA/file offset 0x00416E6B/0x16E6B was checked
     against the stored 159,744-byte SpinWin.exe (SHA-256
     67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2).
     It installs an SEH record using scope table 0x0041D568 and handler
     0x004196CC, then reads the object from descriptor +0x18 and the
     destructor address from *(descriptor +0x1C) + 4. A nonzero callback is
     invoked as a zero-argument thiscall with the object in ECX; the helper
     temporarily sets its local try-state to zero and marks it complete after
     the callback. It restores the prior FS:[0] link and preserves EBX/ESI/EDI.
     This is now a readable HLE. The second cdecl argument is ignored by the
     byte stream and remains caller-owned. Tests cover callback/ECX order,
     live SEH state, try-state visibility, null descriptor and callback paths,
     null object forwarding, register preservation, and stack balance.
     Asynchronous guest exceptions raised inside the destructor are still
     not unwound through the guest SEH chain by the portable host.

157. **sub_00416EC1 — exception-state comparison continuation.** Its
     nine-byte body at VA/file offset 0x00416EC1/0x16EC1 is
     `33 C0 38 45 0C 0F 95 C0 C3`: XOR EAX,EAX; CMP BYTE PTR
     [EBP+0x0C],AL; SETNE AL; RET. It reads one byte from the active parent
     frame, returns exactly zero or one in EAX, preserves the other registers,
     and consumes only the caller's return address. The readable HLE now
     records the final byte-compare flags as `FK_NARROW(FK_CMP,24)`; the
     regression test checks every byte value, including parity/sign flags and
     nonzero neighboring bytes to prove the operand width is one byte.

158. **sub_00416ECA — CRT cleanup unwind continuation.** Its eight-byte
     body at VA/file offset 0x00416ECA/0x16ECA is
     `8B 65 E8 E9 7A 00 00 00`: MOV ESP,[EBP-0x18], then JMP 0x00416F4C.
     This is a tail transfer, not a guest CALL; the saved ESP still points
     at the original caller's return address. The readable HLE restores that
     parent-frame ESP and directly enters the existing 0x00416F4C HLE, without
     adding a synthetic guest return address. Its independent regression test
     starts with a different incoming ESP and verifies the shared handler's
     terminal calls, parent-frame registers, FS:[0] restoration and return.

159. **sub_00416ED2 — RTTI PMD base-pointer adjuster.** Applies the PMD
     member displacement and, for nonnegative pdisp, resolves the virtual
     base through the object's vbtable and vdisp entry. Negative pdisp
     selects the non-virtual path. This is now readable HLE with tests for
     both non-virtual and virtual base adjustment, ESI preservation, and
     cdecl stack balance.

160. **sub_00416F00 — dynamic catch-handler invoker.** Resolves the handler
     entry using the runtime frame metadata helper at 0x00414B91, invokes
     the selected callback indirectly with (EDI, ESI, live_frame), and
     performs the follow-up metadata publication using the adjusted handler
     state. This is now readable HLE. It preserves the callback's adjusted
     EBP/ECX inputs, the two metadata publications at 0x00424CF4–0x00424CFC,
     the special 0x100-to-2 state mapping, the final CMP flags, and RET 0x0c
     stack balance.

For this exception-runtime subrange, readable HLE replacements now
include sub_00416C2F, sub_00416C37, sub_00416C7D, sub_00416CA7,
sub_00416EC1,
sub_00416E4C,
sub_00416E5F, sub_00416ED2, and sub_00416F00. The remaining lifted entries include exception unwind/stack continuations.

## C++ exception-record, catch-object, and RTTI PMD tests

The tests verify every field in the Microsoft C++ exception-record signature,
the sub_00416EC1 byte predicate across all 256 input values and its narrow CMP
flags, the separate sub_00416C37 inherited-register continuation, the dynamic
catch-handler invoker's three-argument callback ABI, metadata publication,
0x100-to-2 state mapping and final CMP flags, non-virtual PMD member
adjustment, virtual-base vbtable lookup and
displacement, and constant-success callback behavior. Catch-object tests
exercise reference and simple-pointer catches, PMD-adjusted raw copies,
scalar and array copy-callback ABI, source/destination/code-pointer
validation, SEH-link restoration, and cdecl stack balance.



## Next CRT exception cleanup and floating-point translation helpers: sub_00416F4C–sub_004170E3

161. **sub_00416F4C — SEH-protected CRT cleanup dispatcher.** Installs the
     FS:[0] registration record with handler 0x004196CC and scope table
     0x0041D578, invokes the optional cleanup callback stored at 0x00918858
     with try level 1, then marks the scope complete (-1) and enters the CRT
     error-reporting tail (category 10, errno 22, termination code 3). It now
     has readable HLE for the normal callback/reporting path. The portable
     host still does not implement guest SEH unwinding, so exceptions raised
     by the callback are not dispatched through this registration frame.

162. **sub_00416F89 — constant-success CRT callback.** Returns one without
     reading arguments or changing guest state. This is now readable HLE;
     tests verify the return value, no nested guest calls, and cdecl stack
     balance.

163. **sub_00416F8D — cleanup-frame stack restoration continuation.** Restores
     ESP from the parent frame's saved local at EBP-0x18, resets and completes
     the local unwind marker, then enters the shared CRT fatal-reporting tail.
     This is now readable HLE and deliberately inherits the active EBP frame.

164. **sub_00416F90 — cleanup-state reset continuation.** Clears the
     parent-frame unwind marker, marks it complete, and enters the shared
     CRT fatal-reporting tail. This is now readable HLE and inherits the
     active EBP frame.

165. **sub_00416F94 — cleanup-state completion continuation.** Sets the
     parent-frame unwind marker to -1 and enters the shared cleanup sequence
     at 0x0041AB74. This is now readable HLE and inherits the active EBP frame.

166. **sub_00416F9D — shared CRT cleanup tail.** Calls sub_004197DD with
     0x0A, sub_0041BF79 with 0x16, and sub_00415895 with 3, then returns
     zero with the final XOR-zero flags. This is now readable HLE; the
     continuation callers preserve their own parent-frame stack context.

167. **sub_00416FA2 — secondary SEH-protected callback dispatcher.** Installs
     its FS:[0] registration frame with scope table 0x0041D590, conditionally
     invokes the callback at 0x00424D64 with try level 1, marks the outer
     scope complete, then enters sub_00416F4C as a nested cleanup frame.
     The readable HLE preserves the outer-to-inner FS:[0] link and both
     scope-state transitions. Guest exception unwinding remains unsupported
     by the portable host.

168. **sub_00416FDF — constant-success CRT exception callback.** Returns one
     without inspecting its inputs. This is now readable HLE; tests verify
     the return value, no nested calls, and cdecl stack balance.

169. **sub_00416FE3 — secondary callback unwind continuation.** Restores
     ESP from EBP-0x18, clears the callback try-state, marks the scope complete,
     and enters the common cleanup tail. The HLE operates on the active parent
     frame rather than treating this address as an ordinary callable routine.

170. **sub_00416FE6 — callback-return state continuation.** Clears the
     local callback/unwind marker after the indirect callback returns, then
     proceeds to the common cleanup transfer. The HLE preserves the parent
     EBP frame and its linked FS:[0] registration.

171. **sub_00416FEA — secondary cleanup-state continuation.** Marks the
     unwind state complete and calls sub_00416FF3. The HLE sends that call
     through the common tail entry, then restores the prior FS:[0] head when
     the portable terminal shim returns.

172. **sub_00416FF3 — common-dispatch transfer.** Tail-jumps directly into
     sub_00416F4C without creating an independent frame. Its HLE calls the
     readable common cleanup implementation using the return address already
     present on the guest stack.

173. **sub_00416FF8 — CRT floating-point math-error bridge.** Checks the
     global mode at 0x004255F0. With reporting disabled it forwards the
     original operation and double arguments to sub_004175AD; with reporting
     enabled it publishes error code 0x21, updates the x87 control word, and
     leaves the input double in ST(0). This is now readable HLE with tests for
     both branches, exact callback arguments, control-word updates, and x87
     return state.

174. **sub_0041704B — floating-point operation/error wrapper.** Reserves its
     0x58-byte local context, calls sub_00417396 to prepare the result, and
     invokes sub_004170E3 when the translator requests exception handling.
     It maps the operation flags through sub_00417680, then chooses the
     registered matherr callback or the error-reporting/control-word path.
     This is now readable HLE; regression tests cover both branches, argument
     pointers and ordering, error-code publication, x87 control-word updates,
     ST(0), and caller-frame restoration.

175. **sub_004170E3 — x87/Win32 floating-point exception translator.**
     Initializes the floating-point context, maps the five exception-enable
     bits to Win32 status codes, translates the x87 status/control fields,
     copies both saved double values, and calls RaiseException through IAT
     slot 0x0041D0A0 with the original six-argument vector. This is now readable
     HLE. Tests cover the callback ABI, exception-code priority, context
     fields, x87 status reconstruction, register preservation, and stack balance.

The CRT SEH cluster now has readable HLE replacements for both parent-stack
cleanup unwind continuations (sub_00416E63 and sub_00416ECA), shared cleanup
dispatcher (sub_00416F4C), the F8D/F90/F94 cleanup continuations and the
F9D shared reporting tail,
secondary dispatcher (sub_00416FA2), constant-success callback
(sub_00416FDF), and the four secondary continuation entries (sub_00416FE3,
sub_00416FE6, sub_00416FEA, and sub_00416FF3). The continuations are
frame-dependent: tests construct the parent SEH frame and verify its stack
restoration, try-state transitions, nested registration link, and portable
terminal-shim behavior. The host still does not implement the guest SEH
unwinder or exception-dispatch selection.

## CRT cleanup callback, exception, and math-error tests

Regression tests cover both full cleanup dispatchers, the
0x00416E63 and 0x00416ECA parent-stack tail continuations, the F8D/F90/F94
cleanup continuations, the F9D common reporting tail, and each secondary
continuation. They verify the F8D saved-ESP restore, reporting-call order,
the parent-to-child FS:[0] chain, scope-state transitions, final XOR flags,
and the host terminal shim's captured stack depth. These tests do not imply that guest exceptions can
currently be raised and unwound end-to-end on the portable host.

The math-error wrapper tests cover sub_00416FF8 and sub_0041704B, including
both reporting modes, operation/exception translation routing, exact matherr
arguments, the CRT error-code global, x87 control-word updates, ST(0), and
caller stack/frame restoration.


## Next CRT math-error and floating-point environment helpers: sub_00417396–sub_00417843

176. **sub_00417396 — floating-point exception/result translator.** Examines
     the operation flags and exception mask, then handles integer-invalid,
     divide-by-zero, overflow, underflow, and precision-enable paths. Overflow
     writes the rounding-mode-specific signed infinity or DBL_MAX result.
     Underflow calls sub_00417742 for the normalized significand/exponent,
     rewrites the exponent field to one, and performs the original 64-bit
     right-shift loop; every discarded low bit contributes to the sticky
     inexact indicator. Values below the representable range take the native
     FLDZ-to-positive-zero path, while an input already equal to zero is left
     untouched. Status changes route through sub_00417843, and the shared
     frame tail restores EBX, EDI, EBP, and the caller's cdecl stack. This is
     now readable HLE. Regression tests cover all four overflow rounding
     modes and signs, exact minimum-subnormal output, inexact/tie underflow,
     signed zero, the below-range zero path, early exception branches,
     precision status, register restoration, and x87-stack balance.

177. **sub_0041758B — floating-point translator epilogue continuation.**
     Tests the remaining exception bits, optionally invokes the x87 constant
     helper, computes the translator's boolean result, and restores EBX, EDI,
     and the parent EBP frame. This is now readable HLE with parent-frame,
     helper-call, boolean-result, and register-restoration tests.

178. **sub_004175AD — CRT math-error callback bridge.** Looks up the
     registered handler for the category, updates the x87 control word, builds
     the CRT matherr record when a handler is present, and enters the internal
     dispatcher. It then publishes the mapped errno and returns the result
     double in ST(0). This is now readable HLE with handler-hit/miss,
     record-layout, control-word, errno, x87-result, and frame tests.

179. **sub_00417635 — CRT math-error code publisher.** Maps category 1 to
     global error code 0x21 and categories 2 or 3 to 0x22; other values leave
     the global unchanged. It returns the input category in EAX. This is now
     readable HLE with boundary, negative-value, global-write, and stack tests.

180. **sub_0041765B — math-error callback table lookup.** Searches 27
     eight-byte records beginning at 0x00424D68 for the requested category
     and returns the associated callback from the matching record. It returns
     zero when no key matches. This is now readable HLE with hit, miss, index,
     and stack-balance tests.

181. **sub_00417680 — floating-point exception flag mapper.** Converts the
     low-byte flags to CRT categories using the original priority order:
     0x20→5, 0x08→1, 0x04→2, 0x01→3, otherwise 0x02→4 or zero. This is now
     readable HLE with individual-bit and overlapping-bit tests.

182. **sub_004176AD — x87 FRNDINT wrapper.** Rounds its by-value double
     according to the active x87 control-word rounding mode and returns the
     rounded value on the shared x87 stack. This is now readable HLE with
     nearest, downward, upward, and toward-zero rounding tests.

183. **sub_004176BF — floating-point mantissa/exponent preparation helper.**
     Repackages the incoming double's exponent and sign metadata into its
     local conversion state and returns the packed value in ST(0). This is
     readable HLE with regression coverage for the overlapping unaligned
     stack word, exponent packing, sign metadata, and caller-frame restore.

184. **sub_004176E8 — IEEE-754 double classifier.** Returns 1 for positive
     infinity, 2 for negative infinity, 3 for quiet NaN, 4 for signaling NaN,
     and zero for finite values. This is now readable HLE with explicit tests
     for all five classes and cdecl stack cleanup.

185. **sub_00417742 — CRT floating-point conversion helper.** Normalizes a
     finite double into a signed significand in [0.5, 1), writes its binary
     exponent through the caller's output pointer, and leaves the normalized
     result in ST(0). The readable HLE uses exact binary scaling for finite
     values and preserves the original packed significand behavior for
     infinities and NaNs. Regression tests cover zero, normal, negative,
     subnormal, infinity, and NaN inputs.

186. **sub_004177F8 — floating-point conversion epilogue continuation.**
     Reloads the converted double, writes the exponent output, restores ESI,
     and leaves the parent conversion frame. This is now readable HLE with
     parent-frame, result, exponent-output, and register-restoration tests.

187. **sub_00417803 — x87 status-word reader.** Executes FWAIT/FNSTSW and
     returns the signed status word. Its lifted local comparison state yields
     0x4000. This is now readable HLE with status, x87-state, and stack tests.

188. **sub_00417811 — x87 status reader and exception clear.** Reads the
     status word before executing FNCLEX, then returns the pre-clear value.
     The current runtime does not model pending x87 exception flags, so the
     visible status remains 0x4000. This is now readable HLE with return and
     stack tests.

189. **sub_00417820 — x87 control-word updater.** Applies the lifted bit
     formula to the current control word, stores the updated word back into
     the second argument slot, installs its low WORD as the new x87 control
     word, and returns the previous control word in EAX. This is now readable
     HLE with old/new word, stack-slot writeback, and stack-balance tests.

190. **sub_00417843 — x87 constant/exception helper.** Executes the five
     CL-selected x87 paths: overflowing FISTP from the 80-bit 2^1041 constant,
     overflow/underflow stores from the 80-bit constants at 0x00424E68 and
     0x00424E74, the balanced 0/1 stack operation, and FLDPI/FSTP. The HLE
     preserves x87 stack depth, records IE/OE/UE/PE status bits, returns
     FNSTSW AX at the original branch, and leaves FNCLEX to 0x00417811.
     Unmasked #MF delivery through guest SEH remains unsupported.

The CRT floating-point cluster now has readable HLE replacements for
sub_0041758B, sub_004175AD, sub_00417742, and sub_00417843, alongside the
status readers, category mapper, callback-table lookup, FRNDINT wrapper,
double classifier, mantissa/exponent packer, and shared conversion epilogue.
The more complex multi-branch x87 result translator (sub_00417396) remains
instruction-lifted rather than being replaced with approximations.

## CRT math-error and floating-point environment tests

The tests cover the 0x00417843 CL-selected x87 operations, shared status
accumulation and FNCLEX behavior, category-to-error-code publication,
callback-table hits and misses, exception-flag priority, FRNDINT rounding,
IEEE-754 classes,
x87 status readers, and control-word replacement. New coverage exercises
the 0x41758B parent-frame epilogue, matherr handler-hit and handler-miss
routes, local-record offsets, errno publication, x87 result return, and
the 0x417742 converter's zero, normal, signed, subnormal, infinity, and NaN
cases.


## Next CRT stream-reading and memory utility entries: sub_00417899–sub_00417EA5

191. **sub_00417899 — buffered CRT character reader.** Validates the
     stream flags, initializes the buffer through sub_0041A25A when needed,
     refills through the still-lifted sub_00417972, updates the stream's
     cursor/count/error flags, and returns the next byte. This now has a
     readable HLE replacement with regression coverage for success, EOF,
     read failure, invalid modes, descriptor text-mode flags, buffer setup,
     and the 512-to-4096-byte growth rule.

192. **sub_0041796D — character-reader failure epilogue.** Sets EAX to
     0xFFFFFFFF and restores the saved ESI before returning. Its readable HLE
     and focused POP-ESI/RET tests are already in place.

193. **sub_00417972 — low-level CRT text-mode reader.** Resolves the
     descriptor's backing record, reads through the `ReadFile` import,
     maps access-denied, broken-pipe, and generic Win32 failures, and performs
     text-mode CR/LF and Ctrl-Z translation. It handles descriptor pushback
     and the one-byte trailing-CR look-ahead, including either the descriptor
     stash slot or a one-byte file-pointer rewind. This now has a readable
     HLE replacement with regression coverage for binary reads, text reads,
     EOF, pushback, CR/LF boundaries, and Win32 error mapping.

194. **sub_00417A79 — text-mode character translation loop.** Handles the
     current input byte, the CR/LF look-ahead, and the end-of-file marker,
     updating the destination and source cursors in the parent read frame.
     It remains lifted as a parent-frame continuation.

195. **sub_00417B08 — CR/LF translation continuation.** Continues the
     parent reader's newline handling and rejoins the common buffer/cursor
     update path. It remains lifted because its EBP locals and registers are
     initialized by sub_00417972.

196. **sub_00417B0D — alternate newline translation continuation.**
     Handles the alternate branch of the same text-mode translation loop.
     It shares the parent stack and callback state, so it remains lifted.

197. **sub_00417B22 — input conversion result continuation.** Rejoins the
     read loop's common completion logic after the descriptor callback path.
     It remains lifted as a frame-dependent target.

198. **sub_00417B25 — input conversion branch continuation.** Continues the
     same conversion state and transfers into the common read-loop completion.
     It remains lifted because its parent-frame locals are live.

199. **sub_00417B26 — reader cursor/count continuation.** Reloads the
     remaining-count local and selects the next text-mode conversion branch.
     It remains instruction-lifted as a parent-frame entry.

200. **sub_00417B34 — EOF/stream-flag continuation.** Updates the descriptor
     byte's EOF-related flag when the DOS end marker is detected and
     calculates the number of bytes returned by the reader. It remains
     lifted because it uses the parent stream and buffer state.

201. **sub_00417B44 — read-count calculation continuation.** Subtracts the
     remaining count from the original requested count and enters the common
     register-restoring epilogue. It remains lifted as a shared-frame block.

202. **sub_00417B60 — failed-read return continuation.** Sets EAX to
     0xFFFFFFFF and enters the reader's common epilogue. It remains lifted
     because the saved EBP/EBX/ESI/EDI state belongs to sub_00417972.

203. **sub_00417B63 — shared reader epilogue.** Restores EDI, ESI, EBX, and
     EBP before returning. It remains lifted because it consumes the active
     read routine's saved stack frame.

204. **sub_00417B70 — overlap-safe memory move.** Implements the CRT
     three-argument memmove operation: it copies forward for non-overlap or
     destination-before-source ranges, and backward when the destination
     overlaps above the source. It returns the original destination and
     preserves EBP, ESI, and EDI. This now has a readable HLE replacement
     reusing the runtime's established guarded guest-memory approach. Tests
     cover both overlap directions, a non-overlap copy, zero length,
     invalid guest ranges, saved registers, and cdecl stack balance.

205. **sub_00417EA5 — buffered CRT text-mode writer.** Reserves a 0x414-byte
     scratch frame, resolves the destination descriptor through the table
     at 0x00919C60, and writes binary data directly through the WriteFile
     callback. Text mode expands LF to CR/LF in 0x400-byte chunks (allowing
     the original 0x401-byte boundary case), handles short writes and
     descriptor flush flags, and reproduces the CRT ENOSPC/EBADF/errno paths.
     It now has a readable HLE replacement with regression coverage for
     binary writes, text translation, chunking, short writes, flush dispatch,
     zero-byte device Ctrl-Z, and Win32 error mapping.

For this batch, sub_00417972 joins the already implemented
sub_00417899, sub_0041796D, and sub_00417B70 as a readable HLE entry. The
buffered writer sub_00417EA5 is now also a readable HLE. The shared reader
text-translation continuations remain instruction-lifted because their
parent-frame state is initialized by sub_00417972.

## CRT stream memory-move tests

The new sub_00417B70 tests verify destination-above-source and
destination-below-source overlap, independent source/destination ranges,
zero-length behavior with otherwise invalid pointers, safe rejection of an
overflowing unmapped range, callee-saved register preservation, and
cdecl stack cleanup.


## CRT buffered character-reader tests

The sub_00417899 regression tests cover a successful refill and returned
byte, cursor/count updates, EOF versus read-error flags, invalid stream
modes, buffer-initialization dispatch, descriptor text-mode metadata, and
the 512-byte to 4096-byte buffer-size transition. They also verify the
callee-saved ESI and cdecl stack behavior.

## CRT descriptor text-mode reader tests

The sub_00417972 regression tests cover binary transfer, text-mode CR/LF
collapse, Ctrl-Z EOF and its ignore-EOF descriptor mode, descriptor pushback,
interior CR followed by non-LF, trailing-CR look-ahead at the start and after
prior output, LF/non-LF/EOF/error look-ahead results, non-device file rewind,
device pushback storage, access-denied and broken-pipe results, generic
Win32-to-errno mapping, inactive descriptors, and zero-length reads. They
also verify ReadFile's five-argument ABI, saved nonvolatile registers, and
cdecl stack cleanup. The byte-verified 0x00417A79 loop remains an interior
parent-frame continuation: sub_00417972's HLE covers its translation behavior
without entering the lifted continuation as a separate call.

## CRT descriptor text-mode writer tests

The sub_00417EA5 regression tests cover binary WriteFile forwarding, LF-to-CR/LF
expansion, the 0x401-byte boundary chunk, repeated chunk writes, the descriptor
0x20 flush callback, short-write source-count conversion, access-denied and
generic errno mapping, zero-byte ENOSPC, the device Ctrl-Z case, inactive
descriptors, callee-saved register restoration, and cdecl stack cleanup.

## CRT buffered stream-position tests

The sub_004180EC tests cover SEEK_CUR lookup, ordinary unread-byte subtraction,
negative-count clearing, text-mode LF accounting, the invalid special-buffer
mode, SEEK_END/EOF detection, CR/LF correction, SEEK_SET restoration, configured
buffer-size adjustment, descriptor flags, and the 18237 ADD/1823F frame tail.

## CRT process memory-manager initialization tests

The sub_0041825F and sub_0041829B tests cover the 4 KiB resource request,
its mode argument, HeapAlloc with the 0x140-byte bookkeeping size,
counter/global initialization, resource release after allocator failure,
success/failure return values, and cdecl stack cleanup.

## Next CRT allocator, memory, and process-startup helpers: sub_0041804A–sub_004192EA

206. **sub_0041804A — CRT descriptor-writer error epilogue.** Sets EAX
     to -1 and restores EDI, ESI, EBX, and the parent EBP frame before
     returning. It is already a readable HLE and is covered by the shared
     epilogue regression test.

207. **sub_0041804D — CRT descriptor-writer common epilogue.** Restores
     the nonvolatile registers and parent frame without changing EAX. It is
     already a readable HLE and is covered by the common-tail regression tests.

208. **sub_00418052 — CRT descriptor file-position seek.** Validates the
     descriptor index and active record, resolves its OS handle, then calls
     SetFilePointer with the low distance, a NULL high-distance pointer, and
     the requested origin. It checks GetLastError when SetFilePointer returns
     INVALID_SET_FILE_POINTER, accepts the -1 position when the error is zero,
     maps real Win32 errors through the CRT errno mapper, and clears the
     descriptor EOF bit after a successful seek. It is now a readable HLE.

## CRT descriptor seek regression tests

The sub_00418052 tests cover exact SetFilePointer argument order, successful
position returns, clearing the descriptor EOF bit, the special -1-position /
zero-GetLastError success case, Win32 error-to-errno mapping, inactive
descriptor rejection, nonvolatile register restoration, and cdecl stack
cleanup.

209. **sub_004180EC — CRT buffered stream-position calculator.** Queries
     the physical descriptor position, subtracts unread input, counts
     consumed LF bytes for text-mode streams, and handles EOF/non-EOF buffer
     correction by seeking to the end and restoring the original position
     when needed. This now has a readable HLE with regression coverage for
     plain buffers, negative counts, text-mode LF accounting, invalid modes,
     EOF correction, and buffer-size adjustment.

210. **sub_00418237 — stream-position result calculation.** Adds the buffered
     count and corrected file position, then enters the common register-
     restoring tail. Its readable HLE is covered by a direct continuation test.

211. **sub_0041823F — stream-position epilogue continuation.** Restores EDI,
     ESI, EBX, and EBP and returns the current result. Its readable HLE is
     shared by the stream-position calculator and its direct-entry tests.

212. **sub_00418244 — optional CRT callback predicate.** Invokes the callback
     stored at 0x00918860 through the guest-call bridge when present, restores
     the forwarded argument into ECX, and normalizes EAX to zero or one. Its
     readable HLE preserves the callback TEST state and plain-RET stack
     behavior. Regression tests cover absent, false, and nonzero callbacks,
     forwarded arguments, ECX restoration, and stack balance.

213. **sub_0041825F — process memory-manager initialization wrapper.**
     Requests the initial 0x1000-byte memory/section resource through the
     callback at 0x0041D08C, stores its handle at 0x00919D7C, then invokes
     sub_0041829B to initialize allocator bookkeeping. It calls the release
     callback at 0x0041D090 if initialization fails. This now has a readable
     HLE with regression coverage for both mode values, resource failure,
     allocator failure/handle release, and complete initialization.

214. **sub_0041829B — allocator bookkeeping initializer.** Allocates a
     0x140-byte structure through the runtime allocation callback, records
     its address and handle in the 0x00919D6C–0x00919D7C globals, and resets
     the active region and page counters. This now has a readable HLE with
     allocation success/failure coverage and exact HeapAlloc argument checks.

215. **sub_004182D9 — guest address-to-region lookup.** Searches the
     allocator's 20-byte records at the table in 0x00919D78. Each record's
     base is at offset 0x0C; the requested address matches when its unsigned
     offset from that base is less than 0x00100000. This now has readable
     HLE with bounded table access, multiplication-overflow protection,
     exact upper-bound tests, below-base rejection, empty-table handling,
     and cdecl stack tests.

216. **sub_00418304 — small-block free/coalescing and region teardown.**
     Validates the allocated block's boundary tag and segment index, unlinks
     free previous/following neighbours, coalesces their extents, and inserts
     the merged block into its size-class list when the segment remains active.
     When the segment's live-block count reaches zero it decommits the 32 KiB
     segment and restores its availability bit. When all 32 segments are free,
     it releases the 1 MiB backing range, frees the metadata through HeapFree,
     compacts the 20-byte region table, and repairs the active-region pointer.
     A readable HLE reuses the allocator's boundary-tag/list helpers; regression
     tests cover plain free, two-sided coalescing, segment decommit, full-region
     teardown, table compaction, preserved registers, and cdecl stack balance.

217. **sub_0041862F — region small-block allocator.** Rounds the request
     to a 16-byte boundary, searches region summary masks and per-segment
     free-list bitmaps, initializes a 32 KiB segment or grows the 1 MiB
     region table when needed, then removes and splits a free block from the
     selected size-class list. It now has readable HLE with regression
     coverage for same-bin remainder reuse, cross-bin splitting, exact-fit
     removal, summary bitmap/counter changes, register preservation, and
     cdecl stack balance.

218. **sub_00418933 — allocator page-map epilogue.** Restores EDI, ESI,
     EBX, and the caller's EBP frame, then returns without changing EAX.
     It now has readable HLE using the shared CRT frame-restoration helper;
     the shared epilogue tests cover its saved registers, parent frame,
     cdecl return stack, and preserved EAX.

219. **sub_00418938 — allocator region-table grower.** Expands the
     20-byte descriptor table in 16-entry increments through HeapReAlloc,
     allocates a 0x41C4-byte metadata block and reserves a 1 MiB backing
     range. It initializes the region descriptor and bitmap, increments
     the region count, and frees the metadata block if VirtualAlloc fails.
     It now has readable HLE and tests for table growth, exact allocation
     arguments, success initialization, and both allocation rollback paths.

220. **sub_004189E9 — allocator 32 KiB segment initializer.** Derives
     the size-class bucket from the descriptor, initializes its 64 circular
     free-list sentinels, reserves the bucket's 0x8000-byte segment, and
     creates eight 4 KiB page records. On success it links the segment to
     bucket 63, updates the class bitmaps and active-segment count, and
     clears the descriptor's class bit. It now has readable HLE with exact
     VirtualAlloc arguments, list/page initialization, bitmap/counter, and
     allocation-failure tests.

221. **sub_00418ADF — region bitmap constructor epilogue.** Restores EDI,
     ESI, EBX, and the caller's EBP frame, then returns with EAX unchanged.
     It now uses the shared CRT frame-restoration HLE and is included in the
     common epilogue register, frame, and cdecl-stack regression tests.

222. **sub_00418AE4 — in-place allocation resize.** Rounds the requested
     size to 16 bytes, checks the block's following boundary tag, and either
     shrinks the block (coalescing a free successor) or grows into a free
     successor when enough space is available. It removes consumed free
     nodes, reinserts any released tail into the proper size-class list,
     updates segment and region bitmaps/counts, and writes the new boundary
     tags. It now has readable HLE with shrink, exact adjacent-block growth,
     and failed-growth coverage across a nonzero segment group.

223. **sub_00418DD2 — allocator success epilogue.** Sets EAX to one, restores
     EDI, ESI, EBX, and EBP, then returns. Its readable HLE uses the shared
     CRT frame-restoration helper and is covered by saved-register, parent
     frame, and cdecl stack tests.

224. **sub_00418DD5 — allocator common epilogue.** Restores EDI, ESI, EBX,
     and the parent EBP frame. Its readable HLE uses the same shared
     restoration helper and preserves the incoming EAX value.

225. **sub_00418DE0 — CRT byte-range fill.** Fills the requested guest range
     with the low byte of the supplied value and returns the original
     destination. It now has readable HLE using guarded guest-memory access;
     tests cover unaligned ranges, word-sized spans and byte tails, short
     fills, zero length, invalid ranges, EDI preservation, and cdecl balance.

226. **sub_00418E38 — CRT standard-stream buffer initializer.** Queries the
     page record for the stream's handle and only initializes the two
     standard-stream objects at 0x00425220 and 0x00425240. It increments the
     stream-init counter, skips streams whose initialization flags are set,
     and reuses the cached buffer pointer when available. Otherwise it asks
     the CRT allocator for 0x1000 bytes; allocation failure selects the
     stream's embedded two-byte buffer. It sets the stream cursor, size, and
     mode flags. A readable HLE reuses the existing page-flag and buffer
     allocation helpers. Tests cover non-standard and page-managed streams,
     initialization guards, cached-buffer reuse, allocation success/failure,
     saved-register preservation, and cdecl stack balance.

227. **sub_00418EC5 — CRT stream close/clear helper.** Accepts a mode
     and stream object. If stream flag bit 0x10 is set, it dispatches
     sub_004163BA with the stream pointer. Mode zero leaves the stream object
     intact; nonzero mode additionally clears flag bits 0x00 and 0x10 and
     zeros the fields at offsets +0, +8, and +0x18 (the +4 size field is
     retained). A readable HLE preserves ESI and the original cdecl stack
     behavior. Tests cover both mode branches, close/no-close paths, exact
     helper arguments, field clearing, return values, and flags.

228. **sub_00418F02 — runtime record notification dispatcher.** Resolves
     the 12-byte record through sub_00419043 and branches on its callback
     state: missing/zero callbacks use the function pointer at 0x0041D07C;
     state 5 clears the callback slot and returns one; state 1 returns
     minus one; other states temporarily install the active notification
     pointer and dispatch the stored callback. Record type 8 drains the
     queued 12-byte records, maps the seven recognized NTSTATUS values to
     CRT error classes, invokes the two-argument callback, and restores both
     global context/error values. A readable HLE has tests for every state,
     fallback invocation, queue-range wrapping, exact callback arguments,
     all seven status mappings plus the unknown-status default, global
     restoration, register preservation, and cdecl stack balance.

229. **sub_00419040 — notification dispatcher epilogue.** Its readable
     HLE restores EBX and EBP from the saved parent frame, consumes the saved
     return address, and preserves EAX/ECX/EDX/ESI/EDI and the incoming flags.
     The shared-epilogue regression tests cover the exact stack layout.

230. **sub_00419043 — CRT/runtime record-key lookup.** Searches the
     12-byte records beginning at 0x00424E90, compares the first DWORD of
     each entry with the requested key, and returns the matching record
     address or zero. This now has readable HLE with bounded-table and
     count-overflow guards, first/middle/last hit tests, miss and empty-table
     coverage, ESI preservation, and cdecl stack tests.

231. **sub_00419086 — command-line executable-name parser.** Lazily
     initializes parser state through sub_0041AF94, then scans the string
     pointer at 0x00919D90. Unquoted names end at the first ASCII whitespace;
     quoted names stop at the matching quote and use sub_0041AB8E to skip
     DBCS trail bytes. The common tail consumes all whitespace bytes through
     0x20 and returns the pointer to the remaining command line (or NUL).
     Readable HLE tests cover lazy initialization, quoted/unquoted names,
     DBCS pairs, unterminated quotes, leading/all whitespace, null pointers,
     ESI preservation, and cdecl stack balance.

232. **sub_004190DE — environment assignment parser/setup.** Lazily
     initializes CRT parser state, counts environment strings while excluding
     hidden Windows drive-current-directory entries beginning with '=', then
     allocates a NULL-terminated pointer array and one NUL-terminated copy per
     visible assignment. It reports allocation failures with CRT error 9,
     releases the original environment block through sub_00415203, clears the
     source pointer, and sets the environment-ready flag. Bounded HLE tests
     cover copying, hidden entries, lazy initialization, per-string failure,
     vector-allocation failure, register preservation, and final cleanup.

233. **sub_00419197 — process argument/environment setup.** Lazily
     initializes CRT command-line state, fetches the executable filename
     through the GetModuleFileNameA IAT into 0x00918870, and chooses the
     command-line text or that module-name fallback. It runs sub_00419230
     once to measure argc/string bytes, allocates the combined pointer and
     string block, reports allocation failure with CRT error 8, then runs the
     tokenizer again to populate argv. The final globals are argv at
     0x00918820 and argc (excluding argv[0]) at 0x0091881C. Bounded HLE tests
     cover both input sources, initialization, allocation sizing/failure,
     two-pass tokenizer arguments, output layout, and register/stack restore.

234. **sub_00419230 — CRT command-line tokenizer.** Copies the executable
     token into argv[0], then parses the remaining arguments with the
     executable's exact space/tab, quote, and backslash-run branches. Even
     backslash runs are halved before a quote toggles quote state; odd runs
     preserve a literal quote, and the quoted doubled-quote path follows the
     original shared-frame transition. DBCS lead-byte flags make the parser
     copy the following byte as a pair. Each populated argument receives a
     pointer and NUL-terminated text; the argv vector ends with NULL and the
     count includes that slot. The native byte counter is reset after argv[0],
     so the sizing pass reports only the remaining argument strings. Focused
     tests cover count/population passes, pointer layout, empty quoted
     arguments, odd backslash runs, tabs, DBCS pairs, and register/stack state.

235. **sub_004192EA — command-line tokenizer continuation.** Continues the
     same whitespace, quote, and backslash parsing loop and updates the
     output pointer and argument counters before joining the tokenizer's
     common epilogue. It remains lifted as a shared-frame continuation.

This section now has fourteen readable HLE replacements:
sub_004182D9, sub_00418DD2, sub_00418DD5, sub_00418DE0, sub_00418E38,
sub_00418EC5, sub_00418F02, sub_00419040, sub_00419043, sub_00419086,
sub_004190DE, sub_00419197, sub_00419230, and sub_004193E4. The other sixteen remain instruction-lifted,
including allocator lifecycle and page-map operations, indirect
stream/descriptor callbacks, process-startup tokenization, and shared-frame
continuations.

## CRT allocator lookup, memory-fill, and record lookup tests

The new tests cover exact 1 MiB region boundaries and unsigned below-base
misses, safe handling of an empty or invalid region table, the low-byte fill
semantics across aligned and unaligned destinations, byte tails and zero
length, invalid guest ranges, bounded 12-byte record lookup, missing keys,
count overflow, callee-saved register preservation, and cdecl stack cleanup.


## Next CRT argument, exception, and bitmap helpers: sub_004192F3–sub_00419E35

236. **sub_004192F3 — command-line tokenizer character loop.** Continues
     whitespace, quote, and escape handling in the active tokenizer frame.
     This is a continuation of sub_00419230 rather than an independent
     routine, so it remains instruction-lifted.

237. **sub_0041931C — tokenizer argument-state continuation.** Updates the
     argument-state flag and rejoins the tokenizer's backslash/quote parser.
     It remains lifted as a shared-frame continuation.

238. **sub_00419325 — tokenizer escape-run continuation.** Counts backslashes
     and tests quotation-mark state while sharing the parent tokenizer's
     input/output pointers. It remains lifted.

239. **sub_0041934F — tokenizer quote-state continuation.** Handles the
     quoted/unquoted argument transition and falls through to the common
     tokenizer exit. It remains lifted.

240. **sub_004193BC — tokenizer final output continuation.** Completes the
     argument pointer/count update and reaches the tokenizer's shared
     register-restoring epilogue. It remains lifted.

241. **sub_004193E4 — process environment-block acquisition.** Reads the
     saved environment representation mode at 0x00918974. On first use it
     prefers GetEnvironmentStringsW and falls back to GetEnvironmentStringsA
     only when the wide acquisition fails, recording mode 1 or 2 respectively.
     The wide path scans through the complete double-NUL-terminated UTF-16
     block, queries WideCharToMultiByte for the required size, allocates one
     private buffer, performs the conversion, and frees that allocation if
     conversion fails. The ANSI path scans the complete multi-string block,
     allocates its exact byte length, and copies it with sub_00417B70. Both
     paths release the OS-owned source with the matching FreeEnvironmentStrings
     API. The original wide path also returns the converted WCHAR count in ECX.
     Focused tests cover wide success, first-use ANSI fallback, sticky ANSI
     mode, failed conversion cleanup, source release, and register/stack state.

242. **sub_004194C1 — environment setup secondary branch.** Continues the
     parent environment initializer when the second startup mode is active,
     converts the environment block to its CRT representation, and releases
     the source block through an indirect callback. It remains lifted as a
     shared-frame branch.

243. **sub_00419502 — environment source-release continuation.** Calls the
     environment-block release callback and joins the common initializer
     epilogue. It remains lifted.

244. **sub_0041950D — environment initialization failure continuation.**
     Sets EAX to zero and joins the shared restoration of EDI, ESI, EBP,
     EBX, and the two saved ECX values. It remains lifted.

245. **sub_0041950F — environment initializer common epilogue.** Restores
     the saved registers and returns to the startup caller. It remains
     lifted as a shared-frame exit.

246. **sub_00419516 — CRT descriptor-table and standard-handle initializer.**
     Allocates the initial 32 eight-byte descriptor records, obtains
     STARTUPINFOA, imports eligible inherited handles from Reserved2, and
     expands the table in 32-entry pages up to 0x800 descriptors. It validates
     inherited handles with GetFileType, fills missing standard descriptors
     with GetStdHandle(-10/-11/-12), applies the CRT text/pipe/device flags,
     and publishes the final capacity with SetHandleCount. The readable HLE
     preserves the nonvolatile registers and cdecl stack; tests cover first
     allocation, inherited-handle filtering, table growth, allocation failure,
     standard-handle setup, and API call ordering.

247. **sub_004196CC — Microsoft C++ exception catch-state matcher.**
     Reads the exception-record flags and the active registration record.
     For the ordinary path it publishes the exception-local pointer at
     [registration-4], walks the three-DWORD scope records (next state,
     filter callback, unwind callback), and invokes each filter with the
     original frame pointer and state index while EBP points to the
     establisher frame at registration+0x10. A zero result continues search;
     a negative result rejects the exception; a positive result calls the
     global unwind helper, local-unwinds to the selected state, registers
     the unwind callback context, publishes the next state and invokes the
     cleanup callback. Exception flags intersecting 6 take the direct
     local-unwind-to--1 path. The HLE restores EBX/ESI/EDI/EBP and cdecl
     stack state, with bounds checks for registration/scope records and a
     finite state-walk guard. Tests cover no-filter chains, zero/negative/
     positive filters, helper order and arguments, establisher-frame state,
     next-state publication, exception-flag handling and ABI restoration.

248. **sub_004197A4 — CRT invalid-parameter/termination dispatcher.**
     Reads the process error state at 0x009187EC. State 1 always enters the
     reporting path; state 0 enters only when the mode at 0x00424D14 is 1;
     every other nonzero state returns immediately. The active path calls
     sub_004197DD(0xFC), loads the optional no-argument callback at
     0x00918978 and invokes it when non-null, then calls
     sub_004197DD(0xFF). Its readable HLE preserves the category POP effects,
     lazy flags on both early-return branches, and cdecl stack cleanup.
     Regression tests cover both activation gates, callback ordering,
     category arguments, ECX, flags, and stack balance.

249. **sub_004197DD — CRT error-message and diagnostic formatter.**
     Resolves one of 18 message-table entries plus the final sentinel at
     0x00424FB0. Process state one, or state zero with mode one, writes the
     selected text to CRT descriptor -12 and passes the write result to the
     secondary CRT notifier. Other nonzero states suppress category 0xFC;
     remaining categories build a localized diagnostic from GetModuleFileNameA
     (with the executable-name fallback), apply the original 59-byte path-tail
     truncation with a three-dot prefix, concatenate the table message, and
     dispatch it through the existing MessageBox HLE. The readable HLE reuses
     the string-length/copy/append and bounded-copy helpers. Regression tests
     cover the fatal writer path, category suppression, full diagnostic text,
     long-path truncation, fallback-name handling, and frame/register balance.

250. **sub_00419930 — x87 control-word exception-mask wrapper.** Converts
     the current control word through sub_0041997B, merges the requested
     status bits under the caller's mask, converts the merged value back
     through sub_00419A0D, writes that control word through the second
     argument, and returns the merged Win32-style mask. The HLE retains the
     FNSTCW-overwritten ECX stack slot and the original POP register effects.
     Regression coverage checks masked updates, high-word ECX input,
     converted control-word storage, lazy flags, and stack/register effects.

251. **sub_00419965 — x87 exception-mask update wrapper.** Clears bit
     0x00080000 from the second argument, then calls sub_00419930 with the
     original first argument and the cleared mask. Its two cleanup pops leave
     the cleared mask in ECX. Regression tests cover the bit-clear boundary,
     nested converter call sequence, control-word update, result, flags,
     stack balance, and register effects.

252. **sub_0041997B — CRT-to-Win32 floating-point flag converter.** Maps the
     low exception bits and selected control/status groups into the
     executable's Win32-style exception mask. This now has readable HLE
     with per-bit and grouped-bit tests, callee-saved register checks, and
     cdecl stack verification.

253. **sub_00419A0D — Win32-to-CRT floating-point flag converter.** Performs
     the reverse mapping for the low exception flags and the 0x100/0x200,
     0x10000/0x20000, and 0x40000 groups. This now has readable HLE with
     individual and combined group tests, register preservation, and
     cdecl stack verification.

254. **sub_00419A96 — locale-dependent character-class lookup.**
     Reads the active 16-bit ctype entry at 0x00424FBC for byte values
     through 0xFF and applies the caller's classification mask. Larger
     codepoints use the table's high-byte marker to select a one- or
     two-byte source sequence, then delegate conversion to sub_0041B13E
     and mask the returned WORD. The HLE reproduces the saved EBP/ECX frame
     slots, the overlapping output word in the caller's argument area, and
     the one-byte fallback's untouched high byte. Tests cover the 0xFF
     fast-path boundary, both multibyte widths, exact forwarded arguments
     and source bytes, masked results, and conversion failure.

255. **sub_00419B0B — locale multibyte character converter.** This now
     has a readable HLE and focused regression tests. With locale conversion
     disabled it folds only ASCII uppercase letters. With an active locale,
     it checks the byte-class bit using the narrow table or sub_00419A96,
     selects a single-byte or DBCS source sequence from the lead-byte marker
     at 0x00424FBC, and delegates the locale-specific conversion to the
     existing sub_0041B287 routine. The HLE preserves the original
     one-/two-byte input layout in the caller's argument slot, returns the
     original character on classification/conversion failure, and combines
     the converter's two output bytes for a DBCS result. Tests cover the
     ASCII fast path, ctype rejection, single-byte conversion, two-byte
     conversion, failed conversion, wide-ctype lookup, and cdecl/register
     behavior.

256. **sub_00419BD1 — multibyte conversion epilogue.** Restores EDI, ESI,
     EBX, and EBP and returns the conversion result from the parent
     locale-conversion frame. It remains lifted.

257. **sub_00419BD6 — bitmap span/edge test.** Uses signed division by 32
     to select the bitmap DWORD and MSB-first bit position, tests the
     coordinate's lower-bit mask, then checks the following DWORDs for an
     empty three-cell run. Its readable HLE has direct regression coverage
     for empty runs, occupied masked bits, ignored out-of-mask bits,
     following-word occupancy, coordinate-to-cell indexing, saved ESI, and
     cdecl stack balance.

258. **sub_00419C1F — bitmap span update helper.** Uses signed division
     by 32 to select the word and constructs the coordinate's MSB-first bit.
     It adds that mask through sub_0041B4D6, then propagates unsigned carry
     toward preceding DWORDs by adding one while the carry remains set. The
     readable HLE preserves EBX/ESI/EDI, the original argument stack slots,
     ECX/EDX helper results, final flags, and cdecl stack balance. Tests cover
     a normal bit update, one-word carry, multiword carry, terminal carry,
     signed negative coordinates and the unmasked ECX shift count, helper
     arguments, and saved stack/register effects.

259. **sub_00419C75 — bitmap scan and range clear helper.** Uses signed
     division by 32 to select the bitmap word and the MSB-first coordinate
     bit. If that bit is clear, it probes the following span through
     sub_00419BD6 and, when the span is occupied, marks the preceding
     coordinate through sub_00419C1F. It then masks the selected word from
     the coordinate through its high-order suffix and zeroes subsequent
     DWORDs in the three-word window. The readable HLE preserves the
     overwritten second argument, saved EBP/EBX/ESI/EDI frame, helper-call
     stack cleanup, final ECX/EDX, and branch-specific lazy flags. Tests
     cover an already-set bit, free-span probe, occupied-span update path,
     final-word boundary, nested helper arguments, and cdecl stack balance.

260. **sub_00419D01 — fixed three-DWORD copy helper.** Copies exactly
     twelve bytes from the source argument to the destination argument in
     forward DWORD order, preserves ESI, and returns source plus twelve.
     This now has readable HLE with content, return-value, register, and
     cdecl stack tests.

261. **sub_00419D1C — fixed three-DWORD zero helper.** Clears exactly
     twelve bytes at the supplied address, preserves EDI, and returns zero.
     This now has readable HLE with surrounding-byte, return-value,
     register, and cdecl stack tests.

262. **sub_00419D28 — three-DWORD zero predicate.** Returns one only when
     all three DWORDs at the supplied address are zero. This now has readable
     HLE with zero, nonzero-middle, nonzero-final, invalid-range, and
     cdecl stack tests.

263. **sub_00419D43 — bitmap bit-range merge helper.** Applies a signed bit
     offset to a three-DWORD window: it shifts the bit range across adjacent
     words, stores the final carry in the caller's offset slot, then moves
     the three-DWORD window by the quotient. Whole-word copies retain the
     original descending in-place order (including overlap behavior for
     negative offsets); offsets greater than two words clear the window.
     The readable HLE preserves the return registers, final ECX/flags, and
     cdecl stack. Tests cover cross-DWORD carries, whole-word movement,
     negative-offset overlap, the clear branch, and nonvolatile registers.

264. **sub_00419DD0 — packed pixel/bitmap region converter.** Builds a
     three-DWORD working bitmap from the packed descriptor, decodes the
     signed coordinate and high-edge flag, and searches the active bitmap
     through the still-lifted sub_00419C75. It handles the zero-format empty
     and clear paths, the out-of-range path, and the leading/trailing region
     boundaries using the readable three-DWORD copy/clear/shift helpers.
     Returns status 0, 1, or 2 and writes either a 32-bit mask or a 64-bit
     pair according to the region descriptor. The readable HLE preserves
     the nonvolatile register and cdecl stack behavior; tests cover the
     zero-format paths, both output widths, boundary directions, and sign
     marker behavior.

265. **sub_00419E35 — bitmap row-mask status entry.** Sets EAX to status
     2 and jumps directly into the shared `sub_00419EFE` mask-builder tail,
     without changing the inherited ESP or EBP frame. The tail composes the
     shifted ESI mask with the high-edge marker and local bitmap bits, writes
     the selected 32-/64-bit output, and restores the parent's saved registers.
     Tests exercise the exact 64-bit status-entry path and inherited frame.

Readable HLE replacements in this group now include sub_0041997B,
sub_00419A0D, sub_00419A96, sub_00419B0B, sub_00419D01, sub_00419D1C,
sub_00419D28, sub_00419D43, sub_00419DD0, sub_00419E35, sub_00419E37,
sub_00419EFE, and sub_00419F37. The bitmap-mask entries share the parent
region-converter's EBP frame: the E35 entry seeds status 2 before entering
EFE, while E37 consumes an already-pushed status value. The remaining entries
retain their lifted bodies where behavior is coupled to exception continuations
or larger bitmap/descriptor operations.

## CRT floating-point flag and fixed-width memory helper tests

The new tests cover the CRT/Win32 floating-point mask mappings for each
relevant low bit and grouped field, fixed 12-byte forward copy behavior,
exact three-DWORD zeroing, the three-DWORD zero predicate, preserved
callee-saved registers, surrounding-byte integrity, and cdecl stack cleanup.


## CRT string, locale, and allocator-page helpers: sub_00419E37–sub_0041A756

266. **sub_00419E37 — packed bitmap-mask continuation.** Pops the
     inherited status value, shifts the active ESI mask by the descriptor's
     residual bit count, merges the saved high-edge marker and local bitmap
     bits, then writes either one DWORD or a two-DWORD pair according to the
     inherited 32-/64-bit width. Unsupported widths skip the output write
     while retaining the sign marker in ECX. The readable HLE preserves the
     inherited EBP frame, pops saved EDI/ESI/EBX, performs LEAVE/RET, and
     exposes the final width-comparison flags. Tests cover both supported
     widths, the unsupported-width path, mask composition, register restore,
     and stack/frame balance.

267. **sub_00419EFE — packed bitmap-mask builder continuation.** Completes
     the shifted edge mask using the inherited ESI value, descriptor residual
     count, high-edge marker, and local bitmap word. Writes a two-DWORD pair
     for 64-bit output or a single DWORD for 32-bit output; unsupported widths
     skip the write while preserving the sign marker in ECX. This entry starts
     after the status was popped, so its HLE uses the shared frame's saved
     EDI/ESI/EBX slots directly, preserves inherited EAX, writes EDX only for
     the 64-bit case, and performs the common LEAVE/RET restoration. Tests
     cover all width branches, mask composition, register restoration, flags,
     and stack/frame balance.

268. **sub_00419F37 — bitmap-mask common epilogue.** Restores EDI, ESI, EBX,
     and EBP, then returns through the parent descriptor frame. Its readable
     HLE and frame/register regression coverage are already in place.

269. **sub_00419F3C — fixed bitmap-descriptor wrapper.** Calls
     sub_00419DD0 with descriptor 0x004251C8 and forwards its two input
     pointers. The HLE retains the internal guest-call bridge, EAX result,
     cdecl stack cleanup and ADD flags; tests verify its exact arguments.

270. **sub_00419F52 — alternate bitmap-descriptor wrapper.** Uses
     descriptor 0x004251E0 with the same shared converter. Its HLE and
     tests cover the alternate constant, forwarded pointers, return value,
     flags and stack balance.

271. **sub_00419F68 — descriptor conversion/initialization wrapper.**
     Parses the source through sub_0041B677 into a temporary 12-byte
     extended record, then passes that record and the caller destination
     through sub_00419F3C. The HLE preserves the end-pointer write-back,
     temporary stack record and final cdecl return.

272. **sub_00419F95 — alternate descriptor conversion wrapper.** Uses
     the same parser and temporary record as B68, then calls sub_00419F52
     with descriptor 0x004251E0. Direct tests cover negative input,
     descriptor selection, output record and end-pointer publication.

273. **sub_00419FD0 — CRT strcpy helper.** Copies the source C string,
     including its terminating NUL, into the destination and returns the
     original destination pointer. This now has readable HLE with bounded
     guest-memory validation, unaligned-string, empty-string, invalid-source,
     terminator, register-preservation, and cdecl stack tests.

274. **sub_00419FE0 — CRT strcat helper.** Finds the destination terminator,
     appends the source C string including its NUL, and returns the original
     destination pointer. This now has readable HLE with bounded validation,
     append/empty-source, unterminated-destination, terminator, register, and
     cdecl stack tests.

275. **sub_0041A041 — shared string-copy alignment continuation.**
     Starts with saved EDI above the return address and the destination/source
     arguments. It copies leading bytes until the source is DWORD-aligned,
     then applies the executable's 0x7EFEFEFF/0x81010100 NUL detector and
     copies full DWORDs. The terminal path writes exactly one, two, three,
     or four bytes according to the NUL position, returns the destination
     in EAX, advances ECX past the scanned terminator, restores EDI, and
     consumes the saved EDI plus return address. Its readable HLE has
     regression coverage for the unaligned prefix, every DWORD terminator
     position, multi-DWORD loops, flags, registers, and stack cleanup.

276. **sub_0041A061 — aligned string-copy word continuation.**
     Begins with the pending source DWORD in EDX and the next aligned source
     address in ECX. It writes that DWORD to [EDI], advances the destination,
     scans the next DWORD with the 0x7EFEFEFF/0x81010100 detector, and repeats
     for complete words. When the detector reports a candidate terminator,
     it tests the four bytes in order and performs the original byte-, word-,
     three-byte-, or DWORD-sized terminal write. The continuation returns the
     original destination in EAX, leaves ECX past the scanned terminal DWORD,
     restores saved EDI, and consumes the saved-register/return stack slots.
     Direct tests cover all four NUL positions, multiple complete DWORDs,
     terminal flags, inherited EDX/ECX, register preservation, and stack cleanup.

277. **sub_0041A066 — initial word-at-a-time NUL-byte detector.**
     Starts with ECX on the first aligned source DWORD and EDI at the output.
     It runs the 0x7EFEFEFF/0x81010100 arithmetic candidate test before
     writing the first word. Candidate words are checked byte-by-byte; the
     matching terminal path writes exactly one, two, three, or four bytes.
     A detector false positive with no zero byte is copied as a full DWORD,
     then scanning continues through the shared word-copy behavior. The HLE
     returns the original destination from the stack argument, advances ECX
     past the terminal DWORD, retains that DWORD in EDX, restores EDI, and
     reproduces the terminal TEST flags and saved-register/RET stack effects.
     Regression tests cover all four NUL positions, repeated DWORDs, and a
     no-NUL detector false positive at 0x80010101.

278. **sub_0041A0C0 — decimal digit-copy and rounding helper.** Creates the
     guard-zero-prefixed text buffer, copies the requested decimal digits,
     rounds at the next digit, propagates carry through trailing nines, and
     increments the record's decimal scale when rounding overflows the
     leading digit. Its direct HLE tests cover ordinary rounding, all-nine
     carry and the below-five path.

279. **sub_0041A137 — runtime numeric-information initializer.** Converts
     the caller's eight-byte binary64 argument through sub_0041A19B, passes
     the normalized significand/exponent fields to sub_0041BB48, and
     publishes formatted numeric information at 0x009189A0–0x009189AC.
     Its HLE preserves ESI/EDI/EBP and cdecl stack cleanup; tests cover the
     returned information pointer, text record, derived fields and registers.

280. **sub_0041A19B — binary64 to CRT extended-record converter.** Reads the
     sign/exponent and 52-bit fraction from the eight-byte IEEE-754 input,
     creates the 64-bit normalized significand, handles zero and special
     exponent values, then writes the two significand DWORDs and exponent
     WORD into the ten-byte output record. Tests cover zero, positive and
     negative one, the smallest subnormal, saved registers and cdecl stack
     behavior.

281. **sub_0041A251 — CRT initialization selector.** Calls the shared
     initializer sub_0041535A with mode value 2, returns its EAX result,
     reproduces the argument pop into ECX, and performs the wrapper's RET.
     The HLE has direct argument, result, flags and stack tests.

282. **sub_0041A25A — CRT buffer/descriptor initializer.** Increments the
     stream allocation counter, requests a 0x1000-byte buffer, and selects
     either the allocated buffer or the descriptor's inline fallback area.
     It now has readable HLE with success/failure, descriptor flags, cursor,
     capacity, callback argument, register and cdecl stack tests.

283. **sub_0041A29E — allocator page-flag query.** Maps a page index through
     the 32-entry region table and returns the record's 0x40 flag, or zero
     when the index/table entry is unavailable. This now has readable HLE
     with region-boundary, out-of-range, invalid-table, and cdecl tests.

284. **sub_0041A2C4 — allocator region-table initializer.** Chooses
     the 0x200 default or 0x14 minimum capacity, calls the CRT table allocator,
     retries with the minimum on failure, and initializes all twenty region
     metadata pointers. It now has readable HLE and tests for default sizing,
     retry, total allocation failure, table contents, and page sentinels.

285. **sub_0041A369 — allocator cleanup dispatcher.** Calls the common
     cleanup entry and, when byte 0x00918840 is nonzero, tail-dispatches
     the page/region cleanup loop at 0x0041BDDB. It now has readable HLE
     with both paths, call order, flags, result and stack tests.

286. **sub_0041A37D — locale-aware UTF-16 character to ANSI conversion.**
     Uses a direct byte store when locale conversion is disabled and the
     character fits in one byte. Otherwise it calls WideCharToMultiByte
     with the active code page, flags, source character, output buffer,
     capacity and used-default-character pointer. Failed or lossy conversion
     publishes CRT error 0x2A. Tests cover the fast path, out-of-range
     character, exact API arguments, successful conversion and failure.

287. **sub_0041A3F0 — unsigned 64-bit quotient helper.** Divides the
     caller's 64-bit dividend by a 32-bit or full-width 64-bit divisor and
     returns the quotient in EDX:EAX. Its HLE preserves EBX/ESI and the
     native ret 16 stack cleanup. Tests cover both divisor widths.
     Divide-by-zero remains a fidelity limitation: the HLE safely returns
     zero rather than synthesizing the native x86 #DE exception.

288. **sub_0041A460 — unsigned 64-bit remainder helper.** Computes the
     dividend remainder for both 32-bit and full-width 64-bit divisors,
     returns the value in EDX:EAX, preserves EBX and uses native ret 16
     cleanup. Tests cover both divisor widths. Divide-by-zero returns
     zero in the HLE instead of raising the native x86 #DE exception.

289. **sub_0041A4D5 — CRT error-code mapper.** Searches the executable's
     45-entry, 8-byte translation table at 0x00425480 and writes the
     selected category to 0x00918800 while retaining the requested code
     at 0x00918804. It now has readable HLE and table-hit, final-entry,
     duplicate-key and fallback-range tests.

290. **sub_0041A53C — allocator region-record lookup/grower.** Scans
     all 32 records in each region, marks the first free record with -1, or
     allocates and initializes a 0x100-byte region when a region-table slot
     is empty. Its HLE tests reuse, region growth, record initialization,
     page-count changes, allocation failure, register preservation and stack.

291. **sub_0041A5D1 — allocator page-record update helper.** Validates the
     page index and requires the record's value to be -1 before storing the
     supplied value. When the allocator special-page gate is set, indices
     0–2 dispatch callbacks with IDs -10, -11 and -12. Its HLE tests free
     versus occupied records, boundary rejection and callback arguments.

292. **sub_0041A648 — allocator page-record release helper.** Requires an
     in-range record with its live flag set and a value other than -1,
     optionally dispatches the special-page callback for indices 0–2, and
     sets the record value to -1 without clearing its flags. Its HLE tests
     special and ordinary release paths plus invalid flag handling.

293. **sub_0041A6C2 — allocator page-backing lookup.** Resolves the page
     record and returns its backing address only when the record's
     allocation flag is set; otherwise it writes error category 9 and
     returns -1. This now has readable HLE with first/next-region lookups,
     missing-flag, out-of-range, invalid-table, error-state, and cdecl tests.

294. **sub_0041A6FF — allocator page allocation dispatcher.** Requires
     an in-range page with its allocated flag set, calls the primary
     registration callback with its backing value, and uses the secondary
     callback when the primary declines it. A nonzero secondary result is
     retained as error detail 0x00918804; its HLE tests both success routes,
     fallback errors and invalid page records.

295. **sub_0041A756 — CRT `_sopen` descriptor-opening worker.**
     Converts access, sharing and creation flags to `CreateFileA` arguments,
     reserves and registers a CRT descriptor, records device/pipe metadata,
     maps Win32 errors, and in text mode trims a trailing Ctrl-Z or rewinds
     the file. It now has readable HLE with flag, failure, metadata, text-mode,
     saved-register, and stack tests.

### Generated-code routing for existing CRT HLEs

The generated instruction bodies for five already-tested entries are now routed
through their readable HLE replacements: `sub_0041A251` (initialization
selector), `sub_0041A25A` (stream descriptor initializer), `sub_0041A369`
(allocator cleanup dispatcher), `sub_0041A4D5` (errno mapper), and
`sub_0041A756` (`_sopen` worker). The allocator cleanup HLE dispatches the
optional resource sweep through the existing `sub_0041BDDB` HLE. The separately
enterable `sub_0041A7B2` invalid-argument continuation remains in generated
form and retains its existing HLE implementation and tests. Existing focused
self-tests exercise the callback order, descriptor writes, errno table and
fallback categories, allocator-sweep branch, `_sopen` flag translations,
Win32 failure paths, descriptor metadata and text-mode handling.

Across manifest entries 731–760, twenty-six entries now have readable
HLE replacements: sub_00419F37, sub_00419F3C, sub_00419F52, sub_00419F68,
sub_00419F95, sub_00419FD0, sub_00419FE0, sub_0041A0C0, sub_0041A137,
sub_0041A19B, sub_0041A251, sub_0041A25A, sub_0041A29E, sub_0041A2C4,
sub_0041A369, sub_0041A37D, sub_0041A3F0, sub_0041A460, sub_0041A4D5,
sub_0041A53C, sub_0041A5D1, sub_0041A648, sub_0041A6C2, sub_0041A6FF,
sub_0041A756 and sub_0041A7B2. All entries in the 746–760 manifest window
now have readable HLE replacements.

## CRT string and allocator page-helper tests

The new tests cover forward string copy and append, unaligned buffers,
empty strings, NUL terminators, invalid unterminated source/destination
ranges, unchanged guard bytes, callee-saved register preservation, and cdecl
stack cleanup. Allocator tests cover page indices on both sides of a
32-record region boundary, the 0x40 metadata flag, backing-address lookup,
missing allocation flags, invalid region pointers, out-of-range indices,
error-category updates, and cdecl stack behavior.

The extended allocator-entry tests also cover A2C4's default/minimum sizing,
retry and failure callback; A53C's reusable-slot search and 32-record region
growth; A5D1's special-page update callbacks; A648's live-page release; and
A6FF's two registration callbacks and error-detail propagation.


## CRT file opening, strings, locale, error-map, and exception helpers: sub_0041A756–sub_0041B397

### CRT allocator and error-code helpers — manifest entries 746–760

The next 15 manifest entries were checked against the Library `SpinWin.exe`:

- **746 — `sub_0041A25A`:** now has readable HLE for its 0x1000-byte buffer request, descriptor initialization, allocation-success flags, inline-buffer fallback, counter and cursor updates.
- **747 — `sub_0041A29E`:** existing readable page-flag query; its 32-entry region lookup remains covered by boundary and invalid-table tests.
- **748 — `sub_0041A2C4`:** now has readable HLE for region-table allocation, default/minimum capacity normalization, retry, failure reporting and initial metadata sentinels.
- **749 — `sub_0041A369`:** now has readable HLE for the shared allocator cleanup call and conditional dispatch to `0x0041BDDB`.
- **750 — `sub_0041A37D`:** locale-aware UTF-16 character to ANSI conversion; now has readable HLE for direct-byte and WideCharToMultiByte paths, with tests for the exact API arguments, used-default-character pointer, success and failure.
- **751–752 — `sub_0041A3F0` / `sub_0041A460`:** unsigned 64-bit quotient and remainder HLEs. Both cover 64/32 and full-width 64/64 operands, EDX:EAX results, saved-register preservation and ret 16 cleanup. The HLEs return zero on divide-by-zero; they do not synthesize the native x86 #DE exception.
- **753 — `sub_0041A4D5`:** now has readable HLE for the exact 45-record error translation table, including the original range fallbacks and result/register behavior.
- **754–756 — `sub_0041A53C`, `sub_0041A5D1`, and `sub_0041A648`:** now have readable HLE for free-record lookup, 32-page region growth, page-record registration, special-page callbacks, and live-page release. Tests cover every record in a new region, callback arguments, register preservation, and stack behavior.
- **757 — `sub_0041A6C2`:** existing readable page-backing lookup, with valid/invalid record and error-state tests.
- **758 — `sub_0041A6FF`:** now has readable HLE for primary page activation, fallback callback handling, and error-detail propagation.
- **759–760 — `sub_0041A756` / `sub_0041A7B2`:** now have readable HLE for the CRT `_sopen` descriptor opener and its invalid-argument continuation. A756 maps access/share/disposition flags to `CreateFileA`, allocates and registers a descriptor, classifies character devices and pipes, and handles text-mode Ctrl-Z EOF markers. A7B2 sets `errno=0x16` and preserves the incoming error context before unwinding the inherited frame. Tests cover argument translation, invalid flags, descriptor exhaustion, Win32 failures, device metadata, Ctrl-Z trimming, saved registers and stack restoration.

All 15 manifest entries in the 746–760 range now have readable HLE replacements, including the region allocator, page-record operations, CRT file opener, locale conversion, arithmetic helpers, and error translation.

The focused tests cover buffer allocation success and fallback, descriptor fields and counter changes, cleanup dispatch with and without the global flag, and error-map hits plus both fallback ranges and the default category. The `_sopen` tests also cover access/share/disposition translation, descriptor exhaustion, Win32 error mapping and handle cleanup, character-device/pipe metadata, append handling, text-mode Ctrl-Z trimming and rewind, and inherited-frame restoration. The mapping tests seed the exact 45 key/category pairs from the Library executable, including the duplicate key whose first occurrence wins.

296. **sub_0041A7B2 — `_sopen` invalid-argument continuation.**
     Stores error category 0x16 and the incoming OS-error context, then
     joins the shared failure epilogue. It now has readable HLE and a focused
     test for the error globals, saved registers, inherited EBP frame, and
     final stack position.

297. **sub_0041A9EC — shared CRT failure continuation.** Sets EAX to
     -1, reproduces the original OR/test flag state, restores the saved
     caller registers and returns through the shared frame. It now has
     readable HLE with exact register, stack and flag tests.

298. **sub_0041AA0A — shared CRT register/frame epilogue.** Restores EDI, ESI,
     EBX and EBP, then returns while preserving EAX and flags. It now has
     readable HLE and shared-frame restoration tests.

299. **sub_0041AA2F — C++ exception filter.** Recognizes the Microsoft C++
     exception record signature and version marker, routes recognized
     records to the existing SEH-protected cleanup dispatcher, and otherwise
     validates and invokes the registered user filter stored at 0x009189B8.
     It now has readable HLE for filter validation and callback dispatch.
     Its nested 0x00416F4C path now uses readable HLE for the normal callback
     and CRT error-reporting path; guest exception unwinding remains
     unsupported by the portable host.

300. **sub_0041AA75 — install the C++ exception filter.** Calls
     SetUnhandledExceptionFilter through IAT slot 0x0041D048 with
     sub_0041AA2F and stores the previous filter at 0x009189B8. It now
     has readable HLE and import-call argument/result tests.

Generated routing for manifest entries 296–300 is now complete in
`recomp_0000_part17.c`: `sub_0041A7B2`, `sub_0041A9EC`,
`sub_0041AA0A`, `sub_0041AA2F`, and `sub_0041AA75` now use their
existing readable HLE replacements instead of duplicated lifted bodies.
Their focused regression coverage remains in
`spinwin_runtime_helpers_entry_selftest.c`, including inherited-frame
restoration, error-global updates, exception-signature dispatch, registered
filter validation, and the SetUnhandledExceptionFilter import arguments and
saved-filter result.


301. **sub_0041AA86 — remove the registered exception filter.** Passes the
     saved filter value at 0x009189B8 to SetUnhandledExceptionFilter
     through IAT slot 0x0041D048. It now has readable HLE and callback
     argument/return tests.

302. **sub_0041AA93 — IsBadReadPtr wrapper.** Calls the import through
     IAT slot 0x0041D044 with the original pointer and size, then inverts
     the Win32 result so a readable range returns one. It now has readable
     HLE with argument forwarding and result-inversion tests.

303. **sub_0041AAAF — IsBadWritePtr wrapper.** Calls the import through
     IAT slot 0x0041D080 with the original pointer and size, then inverts
     the Win32 result. It now has readable HLE and pointer-result tests.

304. **sub_0041AACB — IsBadCodePtr wrapper.** Calls the import through
     IAT slot 0x0041D040 with the supplied function pointer and inverts
     the result. It now has readable HLE and argument/result tests.

305. **sub_0041AAF0 — CRT strcmp helper.** Compares two NUL-terminated
     byte strings using unsigned-byte ordering, returning -1, 0 or 1.
     This now has readable HLE and tests for equal strings, both mismatch
     directions, high-bit bytes, prefix ordering, unaligned addresses,
     invalid guest ranges, register preservation and cdecl stack balance.

Generated routing for manifest entries 301–305 is complete in
`recomp_0000_part17.c`. The unregister-filter routine and all three
pointer-validity wrappers now use their existing readable HLE replacements;
the `strcmp` entry was already routed and is retained as the fifth target.
The regression suite covers saved-filter forwarding, IsBadReadPtr /
IsBadWritePtr / IsBadCodePtr argument forwarding and result inversion, plus
the unsigned-byte comparison, invalid guest ranges, register preservation
and cdecl stack behavior of `sub_0041AAF0`.


306. **sub_0041AB74 — CRT exception-reporting path.** Calls
     sub_004197DD(0x0A), sub_0041BF79(0x16), and sub_00415895(3) in
     original order, then returns zero. It now has readable HLE and
     nested-call ordering/argument tests.

307. **sub_0041AB8B — report-path return continuation.** Returns zero
     with the original cdecl RET stack behavior. It now has readable HLE
     and zero-result/stack-balance tests.

308. **sub_0041AB8E — character-class mask wrapper.** Invokes
     sub_0041AB9F for the supplied character with byte mask 4 and no
     locale-word fallback mask. It now has readable HLE with classifier
     forwarding, result preservation and ADD ESP flag tests.

309. **sub_0041AB9F — CRT locale character-class predicate.** Tests the
     byte classification table at 0x00918B21 and, when the caller requests
     fallback, the corresponding WORD table at 0x00424FC6. It returns
     one for a matching mask and zero otherwise. This now has readable
     HLE and tests for byte-table matches, locale fallback, misses and
     disabled fallback.

310. **sub_0041ABD0 — CRT locale/codepage initializer.** Resolves the
     requested codepage through sub_0041AD69, checks the eight precomputed
     0x30-byte codepage records, and falls back to GetCPInfo for unlisted
     values. It builds lead-byte classification flags, updates the codepage
     and locale globals, and invokes the existing locale case-map builder.
     This now has readable HLE and focused selector, CPINFO, and fallback tests.

Generated routing for manifest entries 306–310 is now complete in
`recomp_0000_part17.c`. The CRT exception-reporting sequence
(`sub_0041AB74`), zero-return continuation (`sub_0041AB8B`), fixed
character-class wrapper (`sub_0041AB8E`), and locale/codepage initializer
(`sub_0041ABD0`) now use their readable HLE replacements. The
character-class predicate `sub_0041AB9F` was already routed and remains
unchanged. Existing regression tests exercise nested report-call order and
arguments, stack cleanup, classifier forwarding and flags, byte/locale table
matches, codepage selectors, CPINFO records, fallback handling, and locale
global updates.


311. **sub_0041AD69 — CRT codepage selector.** Resolves selector -2 through
     GetOEMCP, -3 through GetACP, and -4 through the cached default-codepage
     global. Explicit codepage values pass through unchanged. This now has
     readable HLE and selector/global/import tests.

312. **sub_0041ADB3 — CRT internal error-code mapper.** Maps input codes
     0x3A4, 0x3A8, 0x3B5 and 0x3B6 to 0x411, 0x804, 0x412 and 0x404,
     respectively, and returns zero for other inputs. This now has
     readable HLE and tests for all four mappings and unmatched values.

313. **sub_0041ADE6 — CRT locale/exception-state reset.** Clears 0x101
     bytes beginning at 0x00918B20, resets state words at 0x00918A0C,
     0x00918A10–0x00918A1C and 0x00918C24, and preserves EDI. This now
     has readable HLE with exact-range, state-reset, register and stack
     tests.

314. **sub_0041AE0F — CRT locale case-map table initializer.** Calls
     GetCPInfo for the active codepage, builds a 256-byte identity source
     table, replaces NUL and each inclusive CPINFO lead-byte range with
     spaces, then calls sub_0041B13E for CT_CTYPE1 classification and
     sub_0041B287 for the lower (0x100) and upper (0x200) maps. It writes
     the resulting case map to 0x00918A20 and ORs uppercase/lowercase bits
     0x10/0x20 into 0x00918B21. If GetCPInfo does not return TRUE, it
     installs the native ASCII-only A-Z/a-z fallback. This now has readable
     HLE and focused tests for CPINFO range handling, both mapping calls,
     ctype flags, ASCII fallback, EAX=256, register preservation and cdecl
     stack cleanup.

315. **sub_0041AF94 — one-time CRT cleanup initializer.** When the global
     flag at 0x00919D84 is clear, calls sub_0041ABD0 with status -3,
     captures the callee's EAX/flags and marks initialization complete.
     The initialized fast path preserves EAX/ECX and the CMP flags. It
     now has readable HLE and first-call/repeated-call tests.

Generated routing for manifest entries 311–315 is complete in
`recomp_0000_part17.c`. The codepage selector (`sub_0041AD69`), locale
case-map initializer (`sub_0041AE0F`), and one-time cleanup initializer
(`sub_0041AF94`) now use their readable HLE replacements. The internal
error mapper (`sub_0041ADB3`) and classification-state reset
(`sub_0041ADE6`) were already routed. Existing tests cover OEM/ANSI/default
codepage selection, exact error-code translations, reset boundaries and
state globals, CPINFO lead-byte handling, locale map construction and ASCII
fallback, and first-call versus initialized-fast-path behavior.


316. **sub_0041AFB0 — lazy user32 dialog loader and owner-window selector.**
     Loads user32.dll on first use, resolves and caches MessageBoxA,
     GetActiveWindow and GetLastActivePopup, then invokes MessageBoxA with
     the last active popup as owner when available (otherwise the active
     window or NULL). It now has readable HLE and focused tests for lazy
     loading, export resolution, the cached path, window selection, missing
     exports, load failure, callee-saved registers and cdecl stack balance.

317. **sub_0041B040 — CRT strncpy helper.** Copies at most the supplied
     count of bytes from the source; after encountering NUL, fills the
     remainder of the destination count with zero bytes. It returns the
     original destination pointer. This now has readable HLE and tests
     for padding, exact-count copies, zero-count handling, invalid source
     bounds, callee-saved registers and cdecl stack cleanup.

318. **sub_0041B13E — CRT locale character-type query helper.**
     This now has a readable HLE. It probes and caches GetStringTypeW
     availability (state 1), falling back to GetStringTypeA (state 2) at
     0x009189CC. ANSI mode forwards the requested or cached-default LCID,
     type, byte source, count and WORD output table. Wide mode selects the
     explicit or cached codepage, performs a sizing MultiByteToWideChar
     query with flags 1 or 9, reserves the same four-byte-aligned temporary
     UTF-16 buffer below the guest frame, zero-fills it, converts with
     flags 1, and calls GetStringTypeW. Tests cover both API probes, ANSI
     fallback and explicit LCIDs, wide-mode caching, exact conversion
     arguments and buffer contents, sizing failure, register preservation
     and cdecl stack cleanup.

319. **sub_0041B237 — exception-handler success return block.** Implements
     the isolated PUSH 1 / POP EAX / RET sequence. It now has readable HLE
     with return-stack, register and flag-preservation tests.

320. **sub_0041B23B — exception-frame unwind continuation.** This now
     has a readable HLE and focused parent-frame tests. It restores the
     saved temporary ESP, clears EBX and ESI, marks the cleanup local,
     and takes the guaranteed equality/zero-result branch. The common tail
     restores FS:[0], pops saved EDI/ESI/EBX, performs LEAVE and returns
     through the owning SEH frame. It makes no helper calls.

Generated routing for manifest entries 316–320 is now complete where the
split source emits a lifted body. `sub_0041B13E`, `sub_0041B237`, and
`sub_0041B23B` now use their readable HLE replacements;
`sub_0041B040` was already routed. `sub_0041AFB0` remains its standalone
runtime HLE with lazy module/export caching and focused invocation tests;
no corresponding lifted function body is emitted in the generated split
files, so no duplicate generated stub was introduced. Existing tests cover
the AFB0 first-use and cached paths, B040 bounded copy/padding, B13E ANSI
and wide character classification, B237 success-leaf register/flag/stack
preservation, and B23B inherited SEH-frame and FS-chain restoration.


321. **sub_0041B242 — locale character-type conversion tail.** This now
     has a readable HLE. It marks the local cleanup word, compares ESI with
     EBX, and for a nonzero UTF-16 buffer calls MultiByteToWideChar using the
     saved codepage, source/count, buffer and saved capacity. A successful
     conversion passes the resulting character count and buffer to
     GetStringTypeW. Empty-buffer and conversion-failure paths return zero.
     All exits unlink FS:[0], restore EDI/ESI/EBX and the owning EBP frame.
     Tests cover successful conversion/classification, exact arguments,
     output, zero-buffer and conversion-failure paths, and frame cleanup.

322. **sub_0041B273 — exception cleanup failure return.** This now
     has a readable HLE. It executes the zero-result XOR branch, then uses
     the shared locale SEH epilogue to unlink FS:[0], restore EDI/ESI/EBX
     and the parent EBP frame, and return. It preserves the cleanup local
     because execution enters after B242 has already marked it.

323. **sub_0041B275 — shared SEH frame epilogue.** Now has a readable
     HLE for the exact `LEA ESP,[EBP-34h]; MOV ECX,[EBP-10h];
     MOV FS:[0],ECX; POP EDI; POP ESI; POP EBX; LEAVE; RET` sequence.
     It restores the prior FS chain link and nonvolatile registers/frame,
     preserves EAX, EDX, incoming flags and the cleanup local, and returns
     with ESP at EBP+8. Direct-entry regression tests cover each effect.

324. **sub_0041B287 — locale case/character mapping backend.** Probes
     LCMapStringW and then LCMapStringA to select and cache wide mode (1) or
     ANSI fallback mode (2) at 0x009189D0. It bounds positive source lengths
     with sub_0041B4AB. ANSI mode forwards the six mapping arguments to
     LCMapStringA; wide mode performs MultiByteToWideChar, LCMapStringW and
     WideCharToMultiByte conversions, including the LCMAP_SORTKEY sizing and
     direct-output paths. This now has readable HLE and focused tests for
     initialization, ANSI forwarding, failed probes, UTF-16 conversion,
     output conversion and sort-key queries. Temporary wide buffers use the
     same aligned sizes below the guest stack frame as the native stack-probe
     path. The current Win32 shim's unimplemented LCMapStringW probe selects
     ANSI mode (2) in normal runtime use.

325. **sub_0041B397 — exception cleanup success return block.** Implements
     the isolated PUSH 1 / POP EAX / RET sequence. It now has readable HLE
     with return-stack, register and flag-preservation tests.

Generated routing for manifest entries 321–325 is complete in
`recomp_0000_part17.c` for the standalone generated functions:
`sub_0041B242`, `sub_0041B273`, `sub_0041B287`, and
`sub_0041B397` now use their readable HLE replacements.
`sub_0041B275` is an interior continuation of the original B13E locale
routine rather than a separate generated function; its standalone HLE and
direct-entry inherited-frame test remain available and unchanged. The
existing regression coverage includes the successful/failing wide conversion
paths, zero-result flags, FS-chain and saved-register restoration, direct
B275 frame epilogue behavior, locale-map ANSI/wide paths and sort-key
queries, and success-leaf register/flag/stack preservation.


Across the CRT helper entries documented here, 29 functions now have readable
HLE replacements: sub_0041A9EC, sub_0041AA0A, sub_0041AA2F, sub_0041AA75,
sub_0041AA86, sub_0041AA93, sub_0041AAAF, sub_0041AACB, sub_0041AAF0,
sub_0041AB74, sub_0041AB8B, sub_0041AB8E, sub_0041AB9F, sub_0041ABD0,
sub_0041AD69, sub_0041ADB3, sub_0041ADE6, sub_0041AE0F, sub_0041AF94,
sub_0041AFB0, sub_0041B040, sub_0041B13E, sub_0041B237, sub_0041B23B,
sub_0041B242, sub_0041B273, sub_0041B275, sub_0041B287 and sub_0041B397.
The runtime callback teardown routine retains its generated body because
it depends on runtime-provided callbacks. Both 0x00416F4C and the secondary
0x00416FA2 dispatcher now have readable HLE for their normal callback and
CRT error-reporting paths, preserving their linked guest FS:[0] records.
Full guest SEH unwinding remains unsupported by the portable host.

## CRT string, locale and state-helper tests

The new tests cover unsigned-byte string ordering, equal strings, prefix
ordering, unaligned inputs and invalid bounds; primary and fallback locale
classification masks; known internal error-code translations; exact
classification-table reset boundaries and exception-state globals; and
bounded strncpy behavior with NUL padding, exact-count copies, zero
count, invalid source ranges, callee-saved registers and cdecl stack
balance; one-time cleanup initialization, cached fast-path behavior, and
the two success leaves' EAX, register, flag and stack effects.


## CRT SEH continuations, bounded strings, and 96-bit arithmetic helpers: sub_0041B39B–sub_0041B80C

326. **sub_0041B39B — initialized exception-filter cleanup entry.** It
     restores the temporary ESP from EBP-0x18, clears the search local at
     EBP-0x24, marks the cleanup local at EBP-4, and loads the saved cleanup
     state. Because the search local is initialized to zero, the following
     comparison always takes the zero-result branch at 0x0041B415. The
     readable HLE therefore returns EAX=0 without invoking the filter or
     cleanup callbacks, then unlinks FS:[0], restores EDI/ESI/EBX and the
     parent EBP frame, and returns with ESP=EBP+8. Six focused checks cover
     the local writes, zero branch, absence of callbacks, SEH-chain unlink,
     saved registers, flags and final stack state. The overlapping entry
     sub_0041B3AA starts after this initialization and is reconstructed as
     a separate callback-driven conversion continuation.

327. **sub_0041B3AA — shared exception-filter conversion continuation.**
     Reconstructs the inherited handler path: MultiByteToWideChar fills the
     caller's UTF-16 buffer; LCMapStringW first queries the mapped size, then
     either maps directly into the caller's output or allocates an aligned
     temporary wide buffer and converts the mapped text back with
     WideCharToMultiByte. The HLE retains signed capacity checks, the
     zero-capacity size-query return, the cleanup marker and temporary-stack
     locals, and the common FS:[0]/saved-register epilogue. Thirteen direct
     checks cover NULL-buffer and import failures, direct query/write/capacity
     paths, temporary allocation, conversion arguments and frame restoration.

328. **sub_0041B415 — exception-handler failure return.** Sets EAX to
     zero, publishes XOR-zero flags and runs the shared SEH restoration
     sequence. The HLE reuses the B39B/B3AA frame-restoration helper to
     unlink FS:[0], restore EDI/ESI/EBX and return through the caller frame.
     Six direct checks cover the result, flags, exception-chain link,
     preserved registers, stack balance and absence of callbacks.

329. **sub_0041B417 — common SEH epilogue.** Reuses the shared frame
     validator to restore the previous FS:[0] link, EDI, ESI, EBX and EBP,
     then returns through the caller frame while preserving EAX and flags.
     Six direct checks cover its return value, lazy flags, exception-chain
     unlink, saved registers, caller stack and absence of callbacks.

330. **sub_0041B429 — temporary-wide-buffer cleanup path.** Allocates an
     aligned UTF-16 destination on the guest stack, maps the inherited wide
     source with LCMapStringW, and converts the result with
     WideCharToMultiByte. The HLE preserves the stack allocation, cleanup
     marker, callback arguments and shared SEH return. Regression checks
     cover the temporary buffer, both imports, success and failure exits.

331. **sub_0041B44B — exception cleanup success leaf.** Its generated
     PUSH 1 / POP EAX / RET body is now routed to the readable HLE. The HLE
     returns one while preserving the incoming flags and all other
     registers; the focused test checks the result, preserved state and
     caller stack.

332. **sub_0041B44F — alternate cleanup failure continuation.** Restores
     the saved temporary ESP, clears EDI and EBX, loads the inherited ESI
     local, and follows the equal-register branch to B415. The readable
     direct-entry HLE marks cleanup complete, returns zero, and restores the
     shared SEH frame. Tests cover the marker, zero flags, FS chain, saved
     registers and caller stack. This address is an interior continuation,
     not a separate generated split-file function.

333. **sub_0041B45D — shared wide-map and output conversion continuation.**
     Compares the inherited wide destination with EDI, calls LCMapStringW
     with the parent frame's source and count, then calls
     WideCharToMultiByte with the optional output buffer and capacity. The
     readable direct-entry HLE covers the equality fast-fail, import failure
     and success returns. This address is an interior continuation with no
     standalone generated function body.

334. **sub_0041B48A — final conversion call continuation.** Consumes the
     four output/default arguments already placed on the guest stack and
     invokes WideCharToMultiByte with the inherited code page, flags,
     temporary wide buffer and count. The readable direct-entry HLE
     preserves the native argument order and shares the success/failure
     SEH epilogue. This address is an interior continuation without a
     standalone generated function body.

335. **sub_0041B4A4 — exception cleanup common success continuation.**
     Moves the inherited ESI result to EAX and enters the B417 frame
     epilogue. The readable direct-entry HLE preserves the incoming lazy
     flags and restores FS:[0], saved registers, caller EBP and ESP. Direct
     checks cover the result and complete frame restoration. This address
     also has no standalone generated split-file function body.

336. **sub_0041B4AB — bounded string-length helper.** Its generated
     body is now routed to the readable HLE. It scans no more than the
     supplied count and returns the first NUL offset, or the count when
     no NUL occurs within that bound. Regression tests cover early NUL,
     exhausted and zero bounds, invalid guest memory, ESI preservation
     and cdecl stack cleanup.

337. **sub_0041B4D6 — checked unsigned DWORD addition.** The generated
     body is now routed to HLE. It adds the first two arguments, stores
     the wrapped result through the third argument, and returns one when
     the addition overflows. Tests cover both overflow and ordinary sums.

338. **sub_0041B4F7 — three-DWORD (96-bit) addition.** The generated body
     is now routed to HLE. It adds the little-endian low, middle and high
     words, propagates carry between words, and returns the final
     carry-out. Tests cover inter-word propagation and full-width overflow.

339. **sub_0041B555 — three-DWORD left shift.** The generated body is now
     routed to HLE. It shifts a little-endian 96-bit value left by one bit,
     forwarding each word's top bit into the next word. Tests cover
     cross-word carry and preserved ESI/EDI.

340. **sub_0041B583 — three-DWORD right shift.** The generated body is now
     routed to HLE. It shifts a little-endian 96-bit value right by one bit,
     forwarding each word's low bit into the preceding word's top bit.
     Tests cover cross-word carry and preserved ESI/EDI.

341. **sub_0041B5B0 — multiword decimal-to-extended conversion core.**
     Its generated body is now routed to the readable HLE. It consumes up
     to 24 unpacked decimal bytes, accumulates value = value × 10 + digit
     in a 96-bit little-endian integer, then normalizes the significand
     into the 80-bit extended-format result with the exponent at output+0x0A.
     Tests cover 123, the 32768 normalization boundary, the maximum
     24-digit input, and the rounded carry digit 10, including register,
     flag and cdecl stack effects.

342. **sub_0041B677 — locale-aware numeric-text parser.** Its generated
     body is now routed to the direct parser HLE. The HLE owns the native
     0x5C-byte EBP frame, parses sign, locale decimal separator and D/d or
     E/e exponent markers, collects and rounds up to 25 digits, and writes
     the extended result record and end pointer. Tests cover integer,
     fractional, exponent, locale-digit, whitespace, malformed-input,
     rounding and range cases.

343. **sub_0041B6CE — parser character-fetch continuation.** Loads the
     next byte through EDI, advances the active source cursor and enters
     the parser's shared state dispatch. It depends on the live B677 frame
     and has no independent argument layout or return contract, so its
     generated instructions remain lifted.

344. **sub_0041B6EB — nonzero decimal-digit branch.** Recognizes ASCII
     '1' through '9' and routes the active parser state to digit
     collection. It shares B677's EBP locals, cursor and status-dispatch
     path, and therefore remains instruction-lifted rather than receiving
     an independent HLE ABI.

345. **sub_0041B6FA — configured decimal-separator branch.** Compares the
     current byte with the locale separator at 0x00424FB4 and selects the
     separator status. It is part of the B677 jump-table state machine
     and remains instruction-lifted with the parent parser frame.

346. **sub_0041B758 — syntax-state classifier.** Classifies the
     current byte as sign, leading zero, exponent marker or another
     syntax case; the selected path reuses the parent's digit count and
     scale locals.

347. **sub_0041B77F — sign/exponent cursor continuation.** Rewinds
     EDI so the owning parser can reprocess the current sign byte, then
     transfers status 0x0B through the shared status block.

348. **sub_0041B787 — second digit-state classifier.** Rechecks
     digit and locale-separator cases after a prior parser-state
     transition, reusing the active EDI/EBX cursor state.

349. **sub_0041B7AA — zero-digit state continuation.** Copies EDX
     into EAX and returns to the common character-fetch state without
     creating a new call frame.

350. **sub_0041B7B1 — locale digit-scan entry.** Saves the active
     state local and selects either the narrow-character classifier or
     the locale WORD-table lookup.

351. **sub_0041B7B4 — locale digit-classification selector.**
     Chooses sub_00419A96 when the narrow classifier is active,
     otherwise reads the character's locale table entry at 0x00424FBC.

352. **sub_0041B7DB — classified digit decision.** Tests the
     classifier result, enforces the 25-byte digit-buffer limit, stores
     the unpacked digit (ASCII byte minus '0'), and updates the frame's
     digit count.

353. **sub_0041B7F8 — digit-scan loop tail.** Loads the next
     source byte, advances EDI and returns to the same locale
     digit-classification selector using the active frame.

354. **sub_0041B805 — classification-mask continuation.** Copies
     ESI into EAX and jumps back to the parser's shared state dispatcher.

355. **sub_0041B80C — leading-zero state setup.** Resets the
     active scale/status locals and enters the leading-zero scan when
     the digit buffer is still empty. It remains in the owning parser
     frame.

For manifest entries 791–805 (documentation entries 327–341), seven
entries now have readable HLE replacements: sub_0041B44B, sub_0041B4AB,
sub_0041B4D6, sub_0041B4F7, sub_0041B555, sub_0041B583 and
sub_0041B5B0. The other eight remain instruction-lifted because they are
shared SEH continuations or depend on parent-frame callback state.

Across the full 30-entry section (documentation entries 326–355), seven
functions now have readable HLE replacements and twenty-three remain
instruction-lifted.

## Bounded string and 96-bit arithmetic helper tests

The new tests cover bounded scans with and without a NUL terminator,
zero-length bounds and invalid guest memory; checked 32-bit addition
with and without carry-out; three-word addition with low-to-middle and
middle-to-high carry propagation; full 96-bit overflow; and left/right
one-bit shifts with inter-word bit propagation, nonvolatile-register
preservation and cdecl stack cleanup. The new conversion cases verify
the normalized 80-bit representation and exponent for 123, the exact
16-bit shift boundary at 32768, and a 24-digit all-nines value; the
success leaf is also checked for exact RET and flag preservation.


## Locale-aware numeric parser continuations: sub_0041B818–sub_0041BA28

The 45 manifest entries 806–850 (documentation entries 342–386) comprise
the owning parser **sub_0041B677** and its 44 shared control-flow
continuations. The parser now has a direct HLE with the same 0x5C-byte
EBP-local frame, cursor and end-pointer contract, locale-aware digit
classification, decimal/exponent handling, and conversion handoffs. The
remaining labels branch into that live frame: they do not establish
independent argument layouts or common return epilogues. In particular,
the leading-zero scan at 0x0041B818 and decimal-buffer cleanup at
0x0041BA28 read and update the parent's locals and advance its EDI
cursor. They remain documented as continuations, not standalone HLE
functions; replacing them individually would create an invalid ABI.

The ten entries 346–355 are retained as instruction-lifted
continuations. Each generated address entry resumes the parser's shared
state machine with the existing EBP frame, EDI source cursor, EBX current
byte, and the live digit/classification locals. They do not define separate
cdecl argument lists, allocate their own parser frames, or own independent
return contracts. The generated split keeps their native instruction paths
available; the standalone high-level implementation remains at
sub_0041B677 rather than introducing ten partial HLEs that would need to
reconstruct an inherited mid-parse state.

The existing `test_crt_locale_numeric_parser` exercises the owning B677 HLE
end-to-end: signed and unsigned integers, fractional values, exponent forms,
the configured decimal separator, leading-zero and zero-only input,
malformed exponents, locale-table digit classification, whitespace and
end-pointer behavior, overflow/underflow, and 25-digit rounding. These are
parent-entry tests, not direct-entry unit tests for each address 346–355;
the continuation instructions therefore remain lifted pending a separately
validated entry-state contract.

356. **sub_0041B818 — leading-zero scan.** While the digit count
     is zero, consumes ASCII '0' bytes, decrements the parser's scale
     local, reloads BL from the EDI cursor and repeats. It then rejoins
     the locale-aware digit classifier at 0x0041B825. It is a shared
     continuation, not an independent function.

Manifest entries 821–835 (documentation entries 357–371) cover the
middle of the owning parser's locale-digit and sign-state machine. The
branches below reuse the live EBP frame and its EDI input cursor; in
particular, the status values are fed back into the parent's character
loop rather than returned to an independent caller.

357. **sub_0041B825 — locale-aware digit classification and capture.**
     Compares the global locale-mode value at 0x00424FB0 with EDX. The
     narrow-character path calls sub_00419A96 with the current BL byte
     and ESI classification mask; the alternate path reads the
     two-byte-stride classification table at 0x00424FBC and masks its
     byte with ESI. Both paths converge at 0x0041B84C. A matching byte
     is normalized by subtracting ASCII '0'. If the digit count at
     [EBP-4] is below 25, it is appended through the digit-buffer
     pointer at [EBP-0x0C], and the count, pointer and decimal scale
     [EBP-8] are updated. Once the 25-byte limit is reached, further
     classified digits are still consumed but are not appended and do
     not change those counters. The loop fetches the next byte from EDI.

358. **sub_0041B84C — classified-character decision.** Tests the
     classification result in EAX. A nonzero result enters the bounded
     append path and then loops to 0x0041B825. A zero result checks BL
     for '+' or '-'; either sign branches to the earlier sign-state
     continuation at 0x0041B77F. Other bytes return to the parser's
     syntax-state classifier at 0x0041B758. This is a decision block
     consuming the preceding lookup result, not an independent
     predicate.

359. **sub_0041B883 — alternate locale classification entry.** Repeats
     the narrow-character versus locale-table lookup for the current
     BL byte. It first saves EDX in the owning frame's [EBP-0x24] local.
     The narrow path calls sub_00419A96; the table path reads
     [0x00424FBC + 2*BL] and applies ESI. Both converge at 0x0041B8AD.

360. **sub_0041B8AD — alternate classification result.** A failed
     classification restores the saved input cursor from [EBP+0x10]
     through 0x0041B95F and enters shared parse completion at
     0x0041B9EF. A successful classification copies ESI to EAX and
     rejoins the parser loop through 0x0041B910, which backs EDI up by
     one byte before the common character-fetch continuation. The
     result therefore preserves the parser's selected classification
     state and cursor position.

361. **sub_0041B8B9 — digit/sign/zero selector.** Saves EDI-2 in the
     shared cursor local [EBP+0x10]. Bytes '1' through '9' branch
     directly to the accepted-digit status path at 0x0041B90D.
     Otherwise it maps '+' to the positive-sign status path at
     0x0041B945, '-' to the negative-sign update at 0x0041B939, and
     '0' to status 8 at 0x0041B8DE. Unrecognized bytes restore the
     saved cursor through 0x0041B9ED. The selector depends on BL and
     the parent's cursor; it is not a general-purpose character parser.

362. **sub_0041B8DE — status-8 continuation.** Pushes status value 8
     for the shared transfer block at 0x0041B947. That block places the
     value in EAX and resumes the owning parser's character loop at
     0x0041B6CE.

363. **sub_0041B8E2 — zero-prefix state setup.** Saves EDX in the
     parser-local state slot [EBP-0x20] and enters the zero-prefix
     scanner. The saved value remains part of the same parser frame;
     this label does not establish a new stack frame.

364. **sub_0041B8E5 — zero-prefix scanner.** While BL is ASCII '0',
     fetches the next input byte from [EDI] and advances EDI. When
     the first nonzero byte is found, it checks for ASCII '1' through
     '9'. A valid nonzero digit joins the status-9 path at 0x0041B90D;
     any other byte backs up into the shared cursor-rewind/completion
     flow at 0x0041B9EA.

365. **sub_0041B903 — nonzero-digit range test.** Checks BL against
     the inclusive ASCII range '1'–'9'. A value in range falls through
     to 0x0041B90D; a value outside the range branches to
     0x0041B916, which distinguishes another zero from a delimiter.

**Binary review confirmation for entries 356–365.** Checked against the Library copy of `SpinWin.exe` (159,744 bytes; PE32/i386; image base `0x00400000`; COFF timestamp 2004-12-14 08:39:18 UTC; SHA-256 `67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2`). Disassembly across `0x0041B818`–`0x0041B916` confirms that these ten labels enter the owning `sub_0041B677` parser mid-stream and consume its existing EBP locals, EDI cursor, EBX current byte, and classification state. They do not define independent frames, argument layouts, or return contracts. The parent `sub_0041B677` HLE and `test_crt_locale_numeric_parser` remain the appropriate semantic implementation and test boundary; all ten continuation bodies stay instruction-lifted, with no partial HLE stubs or invalid direct-entry tests added.

366. **sub_0041B90D — accepted-digit status setup.** Pushes status
     value 9 and falls through to the transfer at 0x0041B90F. The
     status marks the accepted nonzero-digit case for the owning
     parser loop.

367. **sub_0041B90F — parser status transfer.** Pops the pending value
     into EAX and falls through to 0x0041B910. It is paired with the
     preceding push and is not an independently callable operation.

368. **sub_0041B910 — input-cursor rewind and loop transfer.** Decrements
     EDI by one byte, then resumes the shared character-fetch loop at
     0x0041B6CE. This makes the just-classified byte available to the
     owning loop rather than losing it during the state transition.

369. **sub_0041B916 — zero check after range failure.** Tests BL against
     ASCII '0'. A zero branches to status 8 at 0x0041B8DE. A nonzero
     byte restores the previously saved cursor at 0x0041B95F and
     proceeds to shared completion at 0x0041B9EF.

370. **sub_0041B91D — optional sign/status selector.** Checks the
     caller option at [EBP+0x20]. If disabled, it selects status 10,
     rewinds EDI by one and enters the common status-10 check at
     0x0041B951. If enabled, it saves EDI-1 in [EBP+0x10] and
     distinguishes '+' from '-': plus selects status 7 without
     changing the sign local, while minus branches to the negative
     sign update at 0x0041B939. Other bytes use the saved-cursor
     restoration/completion path at 0x0041B9ED.

371. **sub_0041B939 — negative-sign state update.** ORs -1 into the
     parser's sign local at [EBP-0x18], places status value 7 in EAX,
     and resumes the owner's character loop at 0x0041B6CE. The sign
     local is consumed later by the shared decimal conversion path;
     this branch is not a standalone signed-number routine.

372. **sub_0041B945 — positive-sign status setup.** Pushes status
     value 7 and falls through to 0x0041B947. The same transfer sequence
     is also reached from the optional-sign classifier when BL is '+';
     it does not establish a new frame or return to a separate caller.

373. **sub_0041B947 — status pop and parser-loop transfer.** Pops the
     pending status value into EAX and jumps to the main character-fetch
     loop at 0x0041B6CE. Its inputs are prepared by preceding push sites,
     including the status-7 path at 0x0041B945 and the status-5 path at
     0x0041B6FA. It is a shared control-flow continuation.

374. **sub_0041B94D — status-10 setup and cursor rewind.** Pushes status
     value 10, decrements EDI to leave the current character unconsumed,
     and pops the status into EAX before falling through to
     0x0041B951. This path is also selected when the caller's optional
     sign handling is disabled.

375. **sub_0041B951 — status-10 dispatch.** Compares EAX with 10. A
     matching value enters shared completion at 0x0041B9EF; other
     parser statuses resume character processing at 0x0041B6CE. The
     owning loop can also arrive here when its status exceeds 11, so
     this comparison is not merely a redundant check of the preceding
     immediate value.

376. **sub_0041B95F — saved-cursor restoration.** Reloads EDI from the
     saved input cursor at [EBP+0x10] and jumps to 0x0041B9EF. This
     preserves the caller-visible end position when a sign or other
     syntax byte must not be consumed.

377. **sub_0041B967 — conversion-mode initialization.** Sets the
     parser-local mode flag at [EBP-0x20] to 1 and clears ESI, which is
     the decimal accumulator used by the following scan. It then enters
     locale-aware digit classification at 0x0041B970.

378. **sub_0041B970 — bounded decimal digit accumulator.** Selects the
     narrow-character classifier sub_00419A96 or the locale table at
     0x00424FBC, testing the digit-class bit 0x04. Each matching byte
     updates ESI as ESI*10 + (signed BL - '0'). Values above 0x1450
     saturate to 0x1451; otherwise the next byte is fetched from EDI
     and the loop repeats. The final value is stored by 0x0041B9B7.

379. **sub_0041B997 — digit-match and accumulator continuation.**
     Tests the classification result from the preceding lookup. A
     non-digit branches to 0x0041B9B7 to save the accumulator in
     [EBP-0x1C]. A digit performs the multiply-by-ten-plus-digit update;
     if the new value exceeds 0x1450 it is replaced with 0x1451,
     otherwise the scan consumes the next byte and returns to
     0x0041B970.

380. **sub_0041B9BA — second locale digit scan.** After storing the
     bounded accumulator, performs another digit-class lookup using
     the same narrow-character/locale-table selection and bit 0x04.
     Matching bytes are consumed by advancing EDI and fetching the
     next byte; the loop continues until a non-digit is found.

381. **sub_0041B9E1 — second-scan classification decision.** Tests the
     digit-class bit returned by the lookup at 0x0041B9BA. A match
     fetches and consumes the next character and repeats the scan. A
     miss transfers to 0x0041B9EA so the first non-digit remains
     available to the parser's completion path.

382. **sub_0041B9EA — one-byte cursor rewind.** Decrements EDI after
     the second digit scan encounters a non-digit, then joins the
     common end-pointer/result path at 0x0041B9EF.

383. **sub_0041B9ED — alternate cursor restoration.** Copies the
     previously saved cursor in ECX into EDI and enters the same
     completion block. This is the alternate path for preserving the
     caller-selected input end position.

384. **sub_0041B9EF — shared parse completion and end-pointer store.**
     Writes the final EDI cursor through the caller's end-pointer at
     [EBP+0x0C]. If the parser-state local at [EBP-0x10] is clear,
     it selects the zero-result path at 0x0041BAD7. Otherwise, if the
     digit count exceeds 24, it checks byte [EBP-0x45] against 5,
     increments that byte when the threshold is met, clamps the count
     to 24, and adjusts the tail pointer and decimal scale before
     dispatching to normalization at 0x0041BA1E. It remains inside the
     owning parser frame.

385. **sub_0041BA1E — digit-count check and normalization dispatch.**
     Checks the local digit count [EBP-4]. An empty digit buffer goes
     to the zero-result setup at 0x0041BACD. A nonempty buffer enters
     the tail scan at 0x0041BA28, which removes trailing zero digits
     while decrementing the count and increasing the decimal scale.
     The remaining digits are passed to sub_0041B5B0; the parser then
     applies sign and caller-supplied scale adjustments, checks the
     exponent against the positive and negative 0x1450 bounds, and
     selects the normal conversion, overflow, or underflow result path.

386. **sub_0041BA28 — trailing-zero scan and conversion handoff.**
     Starts from the end of the digit buffer and moves backward over
     zero bytes. Each removed zero decrements [EBP-4] and increments
     the decimal scale [EBP-8]. At the first nonzero digit it calls
     sub_0041B5B0 with the remaining digit count and the parser's local
     96-bit/extended-result storage. Subsequent instructions in the
     same parent frame apply the sign and caller scale arguments, call
     sub_0041C33F for an in-range conversion, and select explicit
     overflow/underflow records when the adjusted exponent is outside
     the supported range. This label is not a separate callable helper.

A direct HLE and focused regression tests cover the owning parser
entry. The suite verifies integer conversion, negative sign propagation,
fractional and trailing-zero normalization, positive E and negative D
exponents, locale decimal separators and table-mode digit recognition,
leading/trailing whitespace and end-pointer behavior, zero-only input,
malformed exponent rollback, 25-to-24-digit rounding (including the carry
digit of ten), no-conversion, and positive-overflow/negative-underflow
result records. Exponent and fractional tests verify the decimal power-table
handoff; the 80-bit multiply target remains instruction-lifted. The 44
continuation labels remain generated because they depend on the parser's
live parent frame.


### Parser exit and subsequent runtime formatter, table-management, and conversion entries: sub_0041BA76–sub_0041C538

387. **sub_0041BA76 — parser conversion-state continuation.** Reloads the
     saved conversion argument into working registers and branches on
     the parent's conversion-state local. It does not establish a new
     frame; the values it reads belong to the earlier numeric parser.

388. **sub_0041BA82 — conversion range branch.** Checks the parser's
     saved range/status local and selects the ordinary normalization or
     overflow path. Its local accesses are still relative to the
     sub_0041B677 frame.

389. **sub_0041BAFD — parser result-record exit.** Performs the final
     record-field combination, restores the parser's saved registers,
     executes the owner's `leave`, and returns the parser status.
     This is an epilogue fragment, not a standalone function.

390. **sub_0041BB48 — floating-point decimal record formatter.** This
     now has readable HLE for the native 0x1C-byte local frame and its
     six-argument contract: the three DWORDs of an 80-bit extended value,
     precision, format flags, and output-record pointer. It estimates the
     decimal exponent with the executable's fixed-point constants, scales
     through sub_0041C33F, applies the native 0.1 normalization multiply,
     and extracts decimal digits with the shared 96-bit shift/add helpers.
     It preserves the sign, decimal exponent, special-value spellings
     (INF, IND, QNAN, and SNAN), rounding/carry behavior, trimmed output
     length, saved registers, and cdecl stack return. Focused tests cover
     negative zero, 1.0, 0.5, infinity, and quiet NaN.

391. **sub_0041BBBF — zero/special-value output branch.** Clears the
     formatter's record fields, writes the space/sign and mode bytes,
     stores a single ASCII zero, and enters the common formatter
     completion path. It shares sub_0041BB48's locals and epilogue.

392. **sub_0041BBD4 — significand conversion continuation.** Constructs
     an intermediate multiword value from the incoming exponent and
     significand, invokes the decimal exponent converter, and shifts or
     adds the 96-bit value while preparing output digits. It is not
     callable independently because it relies on the formatter frame.

393. **sub_0041BD9C — decimal output digit writer.** Converts the
     current digit value to an ASCII digit, stores it in the output
     buffer, clears the corresponding scratch byte, and continues into
     the formatter's shared completion sequence.

394. **sub_0041BDAB — formatter return-value load.** Loads the
     formatter's saved result local and falls through the register
     restoration and `leave` sequence. It is only meaningful inside
     the sub_0041BB48 frame.

395. **sub_0041BDAE — formatter epilogue.** Restores EDI, ESI, and EBX,
     tears down the owning EBP frame, and returns. It has no independent
     argument or local-frame contract.


**Binary review confirmation for entries 366–395.** Reviewed the native x86 disassembly from `0x0041B90D` through `0x0041BDB2` in the Library `SpinWin.exe` (159,744-byte PE32/i386 image, base `0x00400000`, SHA-256 `67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2`). Entries 366–389 (`0x0041B90D`–`0x0041BAFD`) are parser-state labels: they use the caller's existing EBP locals and EDI cursor, route status values back to `0x0041B6CE`, publish the end pointer, normalize the digit buffer, and finish through the owning parser's saved-register/LEAVE/RET sequence at `0x0041BB17`. Only entry 390, `sub_0041BB48`, begins a new callable routine: the binary starts with `PUSH EBP; MOV EBP,ESP; SUB ESP,1Ch`, saves EBX/ESI/EDI, and reads six arguments. Its existing HLE models the 80-bit input, zero and special-value records, decimal exponent scaling, digit extraction, precision handling, rounding, register restoration, and cdecl return. Entries 391–395 (`0x0041BBBF`, `0x0041BBD4`, `0x0041BD9C`, `0x0041BDAB`, `0x0041BDAE`) branch within that formatter frame and share its local storage/epilogue; they are not separate callable routines. The existing `test_crt_locale_numeric_parser` and `test_crt_decimal_record_formatter` are the correct test boundaries. Formatter tests cover negative zero, 1.0, 0.5, infinity, quiet NaN, output-record fields, saved registers, and stack balance. No duplicate HLEs or direct-entry tests were added for inherited-frame continuations.
396. **sub_0041BDB3 — leading-zero digit normalization.** Walks
     backward through the digit buffer while bytes equal ASCII '0'.
     It then either updates the output length and digit metadata or
     selects the formatter's zero-result branch.

397. **sub_0041BDD2 — formatter completion flag reset.** Clears the
     remaining format-status byte, produces the success value, and
     jumps to the common register restoration path.

398. **sub_0041BDDB — runtime resource-table sweep.** This now has
     a readable HLE and focused regression tests. It scans the pointer
     array at 0x00918C28 from index 3 up to the signed count at
     0x00919C40. A populated record is passed to sub_00414755 only when
     its byte flag at +0x0C intersects mask 0x83; the success counter
     increments unless that helper returns 0xFFFFFFFF. Starting at
     index 20, each slot is also passed to sub_00415203 (including null
     entries), then cleared. The HLE preserves ESI/EDI and the final
     compare flags, and validates the global table span before walking
     guest memory. Tests cover the reserved prefix, flag filtering,
     failure-sentinel handling, the index-20 transition, null releases,
     slot clearing, and cdecl register/stack behavior.

399. **sub_0041BE33 — paged resource backing manager.** This now has
     a readable HLE and focused regression tests. It reserves a 4 KiB
     stack buffer through sub_0041C0F0, checks the page-count boundary
     and allocator record's live bit, then queries the current file
     pointer and backing extent through sub_00418052. Growth zero-fills
     the transfer buffer and writes the missing range in chunks no
     larger than 4096 bytes through sub_00417EA5, temporarily clearing
     and then restoring the page's high-bit state through sub_0041C3BB.
     Shrink seeks to the requested size and calls SetEndOfFile through
     the IAT; failures set status 13 and preserve GetLastError. Invalid
     pages set status 9, and transfer errors apply the original
     request-code 5 status rule. Tests cover count/live-bit rejection,
     size-query failure, multi-chunk growth, transfer failure, equal
     sizes, truncation success/failure, page-mode restoration, and
     callee-saved register/stack behavior.

400. **sub_0041BF79 — CRT locale/runtime-state dispatcher.** This now has
     a readable HLE and focused regression tests. Selectors 2, 15, 21,
     and 22 resolve fixed callback slots at 0x009189F8, 0x00918A04,
     0x009189FC, and 0x00918A00. Selectors 4, 8, and 11 look up their
     callback slot in the 12-byte record table through sub_0041C0A6.
     A callback value of 1 is an early success; a null callback invokes
     the original stream-error wrapper before the HLE safely returns
     failure rather than jumping through address zero. Normal dispatch
     clears the callback slot before invoking it. Selectors 4, 8, and
     11 temporarily clear and restore 0x0091886C. Selector 8 also clears
     the seven callback fields starting at record index 3, passes
     arguments (8, 0x8C), and temporarily sets 0x00424F14 to 0x8C
     before restoring its previous value. Invalid selectors return
     0xFFFFFFFF. Tests cover all seven selectors, callback arguments,
     slot clearing, the selector-8 drain, sentinel and null callbacks,
     shared-global restoration, and unsupported selectors.

401. **sub_0041C0A2 — dispatcher epilogue.** Restores EDI, ESI, and
     EBP for sub_0041BF79 and returns. It is a tail fragment of that
     function rather than a separately callable cleanup helper.

**Manifest batch 851–865 review (documentation entries 387–401).** The
original PE disassembly was checked across 0x0041BA76–0x0041C0A5. Entries
851–853 (0x0041BA76, 0x0041BA82, and 0x0041BAFD) still execute inside
the numeric parser's live EBP frame; the last label writes the final
multiword result record and performs the parser's register/frame epilogue.
Entries 854–861 (0x0041BB48 through 0x0041BDD2) are one formatter and
its internal continuations: the zero/special-value branch, significand
conversion, digit emission, rounding/carry propagation, leading-zero
normalization, and shared completion all consume the same local frame.
They are not separate ABI entries.

Entry 862 (0x0041BDDB) is an independent table sweep, but its contract
includes the global table at 0x00918C28, the live count at 0x00919C40,
per-record flag checks, calls to 0x00414755, and the secondary cleanup
at 0x00415203 for indices from 20 onward. Entry 863 (0x0041BE33) is a
paged-resource operation that depends on the page-vector metadata at
0x00919C60, global bounds/status, temporary 0x1000-byte buffers, and
multiple mapping/read/release helpers. Entry 864 (0x0041BF79) dispatches
runtime-state selectors through global locale/state fields and a
callback selected from the 0x00424E90 record table; entry 865
(0x0041C0A2) is only that dispatcher's shared epilogue.

The owning formatter entry 854 (0x0041BB48) now has a readable HLE
replacement and focused regression tests. Entries 855–861 remain generated
continuations because they share the formatter's live EBP frame and do not
have independent call contracts. Entries 851–853 also remain parser-frame
continuations. The resource sweep (entry 862, 0x0041BDDB), paged-resource
manager (entry 863, 0x0041BE33), and locale/runtime-state selector
dispatcher (entry 864, 0x0041BF79) now have readable HLE replacements
and focused regression tests. The shared selector epilogue (entry 865,
0x0041C0A2) remains a tail fragment owned by the dispatcher, rather
than an independently callable routine. The runtime record-key lookup
at 0x0041C0A6 is manifest entry 866 and is also implemented separately.

402. **sub_0041C0A6 — runtime record-key lookup.** Reads the record count
     at 0x00424F10 and scans 12-byte records beginning at 0x00424E90.
     The key is the DWORD at record offset +4; the function returns the
     matching record address in EAX, or zero when no key matches or the
     table is empty. A standalone HLE implementation was added with
     bounds/overflow checks and tests for first, middle, last, missing,
     empty, and invalid-count cases.

403. **sub_0041C0F0 — stack-page probe.** Reproduces the compiler's
     page-probing sequence with volatile guest-memory reads at each
     0x1000-byte boundary and at the final stack address. For a range
     inside a live guest reservation, it restores ECX, resumes through
     the saved return address in EAX, sets ESP to entry_ESP + 4 minus
     the requested allocation, and preserves the final TEST operands.
     Bounds checks reject wrapping or unreserved ranges before any
     guest read; host-specific guard-page growth is not emulated.

404. **sub_0041C11F — 80-bit extended-precision multiply.** Owns a
     0x24-byte local frame and multiplies two 80-bit significands using
     the native 5+4+3+2+1 partial-product schedule in a 96-bit accumulator.
     It handles zero/denormal operands, validates exponent bounds,
     normalizes with left or right shifts, tracks discarded bits in a
     sticky bit, rounds the retained 80-bit significand to nearest with
     ties to even, and emits a signed extended-infinity record on exponent
     overflow. The HLE preserves writes to both caller argument slots and
     the cdecl frame/return behavior. Tests cover multi-limb multiplication,
     sign XOR, right normalization, overflow saturation, and zero operands.

405. **sub_0041C319 — low-word output continuation.** Stores AX at
     destination offset +0x0A, then enters the shared wide-converter
     epilogue. Its HLE preserves EAX and the incoming flags while restoring
     the parent's saved registers and frame; tests cover both effects.

406. **sub_0041C33A — wide-converter epilogue.** Performs the original
     `POP EDI; POP ESI; POP EBX; LEAVE; RET` sequence through the shared
     CRT-frame restoration helper. Its direct HLE is tested for register,
     frame, EAX, and lazy-flag preservation.

407. **sub_0041C33F — exponent/scale conversion helper.** Decomposes a
     signed decimal exponent into base-eight digits, selects the matching
     positive or reciprocal 12-byte power-of-ten records from the tables
     around 0x004256F0 and 0x00425850, and repeatedly delegates the
     multiword multiply to sub_0041C11F. High-bit constants
     are copied to its 12-byte local and adjusted before multiplication.
     The direct HLE preserves the optional output-word initialization,
     helper call order, saved registers, and cdecl return behavior. Tests
     cover zero, positive multi-chunk, negative, copied-constant, and
     output-initialization paths.

408. **sub_0041C3BB — locale-table byte transform.** Checks the
     unsigned index against the entry count at 0x00919D60, selects a
     32-entry page through the pointer vector at 0x00919C60, and
     addresses the selected 8-byte record's flag byte at record offset
     +4. Bit zero must be set. Mode 0x8000 clears bit seven; mode
     0x4000 sets bit seven. The return value reports the original
     bit-seven class: 0x4000 when it was set, otherwise 0x8000.
     Out-of-range or unclassified entries set status 9 at 0x00918800;
     an unsupported mode sets status 0x16. This now has a direct HLE
     implementation and regression coverage for both modes and
     rejection paths.

409. **sub_0041C440 — RtlUnwind import thunk.** Executes an indirect
     tail jump through the IAT slot at 0x0041D10C, which resolves to
     Kernel32 RtlUnwind. It remains a guest tail transfer because RtlUnwind
     performs a nonlocal stack/control transfer, not a normal returning call.

410. **sub_0041C450 — locale-aware case-insensitive string compare.**
     Compares the two NUL-terminated arguments as unsigned bytes and
     returns zero, -1, or +1. The selector at 0x009189DC chooses the
     comparison path. When zero, the routine folds only ASCII 'A'–'Z'
     to lowercase inline. When nonzero, it first skips identical byte
     pairs, then calls sub_00419B0B once for each byte of a differing
     pair and compares the returned low bytes. It preserves EBX/ESI/EDI
     and uses ordinary cdecl stack cleanup. This now has a direct HLE
     implementation and tests for ASCII folding, ordering, prefix
     strings, high-bit bytes, locale-helper call order, and bounds.

411. **sub_0041C4DC — CRT string duplication wrapper.** For a non-null
     source, obtains its byte length through sub_00416680, requests
     `length + 1` bytes from the CRT allocator at sub_00414FF2, and copies
     the NUL-terminated text with sub_00419FD0. It returns the destination,
     or zero for a null source or failed allocation; ESI is preserved and
     the wrapper uses cdecl stack cleanup. The HLE tests cover allocation
     sizing, copy arguments, null input, and allocation failure.

412. **sub_0041C510 — exception-frame vtable continuation.** Loads the
     object pointer from the active parent's EBP-0x10 local, then tail-jumps
     to the leaf at 0x0040B4C0. The leaf writes vtable 0x0041D434 through
     ECX and returns directly to the SEH owner. The direct HLE preserves
     the parent's other registers and lazy flags; tests cover the pointer,
     memory write, and continuation return.

413. **sub_0041C518 — static CRT object initializer wrapper.** Uses
     object address 0x0041D9D8 and forwards the caller's four arguments,
     that object pointer, and three zero DWORDs to sub_004166FB. It
     writes the helper result over the fourth caller argument, returns
     that result in EAX, and restores EBX/ESI/EDI and the caller frame.
     The direct HLE has tests for argument order, the stack write-back,
     saved registers, and flags.

414. **sub_0041C530 — second exception-frame vtable continuation.**
     Uses the same exact tail-continuation HLE as sub_0041C510. It loads
     EBP-0x10, installs vtable 0x0041D434, and returns to its SEH owner
     without changing the parent's lazy flags.

415. **sub_0041C538 — second static CRT object initializer wrapper.**
     Uses the same shared HLE and call contract as sub_0041C518, but
     supplies object address 0x0041DA00. It also has focused tests for
     the distinct object pointer and identical caller-stack effects.


**Binary review confirmation for entries 396–415.** Reviewed the native x86 instructions from `0x0041BDB3` through `0x0041C53D` in the Library copy of `SpinWin.exe` (159,744-byte PE32/i386 image, base `0x00400000`, SHA-256 `67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2`). The code confirms four entries that must remain non-standalone: `sub_0041BDB3` and `sub_0041BDD2` branch within the `sub_0041BB48` decimal formatter's live state; `sub_0041C0A2` is the runtime-dispatcher's `POP EDI; POP ESI; POP EBP; RET` tail; and `sub_0041C440` is the one-instruction indirect jump through the `RtlUnwind` IAT slot at `0x0041D10C`, preserving nonlocal unwind control flow. No independent HLE frames were added for these four. The other sixteen entries already have corresponding HLEs or continuation wrappers: resource-table sweep (`BDDB`), paged resource manager (`BE33`), selector dispatcher (`BF79`), runtime-record lookup (`C0A6`), stack-page probe (`C0F0`), 80-bit multiply (`C11F`), wide-converter store/epilogue (`C319`, `C33A`), exponent/scale conversion (`C33F`), locale-table transform (`C3BB`), locale-aware string compare (`C450`), CRT string duplication (`C4DC`), SEH vtable continuations (`C510`, `C530`), and static CRT initializer wrappers (`C518`, `C538`). Existing focused tests cover their state transitions, helper dispatch order, memory writes, register/flag behavior, and stack effects; the runner calls the related self-tests. No source or test changes were needed for this batch.
For the final manifest tail, entries 866–879 (the remaining 14
entries in the 879-entry function manifest), twelve routines now have direct
HLE implementations and focused tests:

- sub_0041C0A6 — 12-byte runtime record lookup.
- sub_0041C0F0 — guarded stack-page probe.
- sub_0041C11F — 80-bit extended-precision multiply.
- sub_0041C3BB — locale-table byte transform.
- sub_0041C319 and sub_0041C33A — wide-converter output and epilogue continuations.
- sub_0041C33F — exponent/scale conversion using the wide-multiply HLE.
- sub_0041C450 — locale-aware case-insensitive string comparison.
- sub_0041C4DC — CRT string duplication.
- sub_0041C510 and sub_0041C530 — SEH vtable continuations.
- sub_0041C518 and sub_0041C538 — static CRT initializer thunks.

The stack-page probe at sub_0041C0F0 now has a direct HLE for ranges
inside live guest reservations. It performs the volatile page touches,
restores ECX and the return flow, and updates ESP exactly for that valid
range; unreserved or wrapping ranges are rejected safely rather than
attempting a host fault. Host-specific guard-page growth is not emulated.
The wide multiply at sub_0041C11F now has a direct HLE with regression
coverage for multi-limb accumulation, normalization in both directions,
sticky-bit handling, exponent saturation, sign propagation, and zero
operands. Exact halfway rounding vectors cover both ties-to-even outcomes:
an even retained low bit remains unchanged, while an odd retained low bit
rounds upward. The odd case also exercises the normalization shift before
rounding. sub_0041C319 and sub_0041C33A remain separately tested continuation
HLEs. The sub_0041C440 thunk is confirmed as the Kernel32 RtlUnwind import
and keeps its nonlocal guest tail-jump behavior. The manifest ends at entry
879 (sub_0041C538); entry 880 does not exist.


## Additional shared return tails — 28 December 2026

Three small entries from the CRT/runtime helper region are now explicit HLEs:

- **sub_00418DD2** performs the observed `PUSH 1; POP EAX`, then restores the parent frame's saved EDI, ESI, and EBX and executes the equivalent of `LEAVE; RET`. Its result is exactly 1.
- **sub_00418DD5** enters at the first saved-register pop and performs the same EDI/ESI/EBX and parent-frame restoration while preserving the incoming EAX.
- **sub_00419040** is the shorter parent-frame tail: `POP EBX; POP EBP; RET`. It preserves EAX, ECX, EDX, ESI, and EDI.

The focused self-tests cover the saved-register values, caller EBP, final ESP, EAX behavior, untouched registers, and absence of unintended helper calls. The adjacent **sub_00418DE0** (byte-range fill) and **sub_00419043** (12-byte CRT record lookup) were already implemented as HLEs and remain in place.

The larger routines in this manifest window—including the allocator/object initializer, object-release wrapper, resource-state dispatcher, and string/parser helpers—remain in the instruction-level reconstruction. Their global-state and callback contracts were not replaced as part of this batch.


## CRT cleanup tail after the file callback — 28 December 2026

Two more safe entry points in manifest entries 701–715 are now explicit HLEs:

- **sub_0041950D** executes the observed XOR EAX,EAX, then restores EDI, ESI, EBP, and EBX, discards the two stack-argument slots through ECX, and returns. EAX is zero.
- **sub_0041950F** begins directly at that shared cleanup sequence. It preserves EAX and the incoming flags while restoring the same registers and consuming the same 28-byte stack frame including RET.

Focused tests verify the saved-register values, final ECX and ESP, EAX behavior, flag behavior, preservation of EDX, and that the HLEs do not call unrelated helpers.

The nearby parser continuation labels **sub_0041931C**, **sub_00419325**, **sub_0041934F**, and **sub_004193BC** remain in the generated instruction stream because they are overlapping entries inside the parser rather than independent high-level routines. The file-enumeration/open flow (**sub_004193E4** and **sub_004194C1**), file-state initializer (**sub_00419516**), and callback/resource-state routines (**sub_004196CC**, **sub_004197A4**, and **sub_004197DD**) remain instruction-reconstructed. The floating-point wrappers **sub_00419930** and **sub_00419965** now have readable HLEs for masked x87 control-word updates, including the wrapper's bit-19 clear and cleanup-register behavior.


## FPU flag conversion and small bitmap helpers — 28 December 2026

The next consecutive runtime-helper window (manifest entries 716–730) was checked against the Library-stored **SpinWin.exe**. Six standalone entries are now explicit HLEs:

- **sub_0041997B** converts the CRT FPU status-mask layout to the corresponding control-mask layout.
- **sub_00419A0D** performs the inverse conversion. The tests exercise the low-word combinations and the extra high control bits used by this entry.
- **sub_00419BD6** checks the requested bit range in a three-cell, 32-bit bitmap and rejects occupied following cells.
- **sub_00419D01** copies exactly three DWORDs in the original forward order, including the original overlap behavior.
- **sub_00419D1C** clears three consecutive DWORDs while preserving EDI.
- **sub_00419D28** returns whether all three DWORDs are zero.

The focused suite covers the converter mappings, register and stack effects, final flag state, bit-range collision cases, forward overlapping-copy order, three-DWORD zeroing, and zero-record detection.

The readable **sub_00419A96** HLE handles the configured single-byte ctype table and the one-/two-byte conversion fallback through sub_0041B13E. **sub_00419B0B** has a readable locale-conversion HLE and tests for the ASCII path, ctype gate, single-byte and DBCS output, conversion failure, and wide-ctype lookup; its backend, **sub_0041B287**, is now also a readable HLE covering locale initialization, ANSI and UTF-16 mapping, and sort-key handling. **sub_00419BD1** is an overlapping cleanup tail inside the preceding routine, not a separately callable function. **sub_00419C1F** now has a readable HLE for MSB-first bitmap updates and carry propagation through sub_0041B4D6. **sub_00419C75** now has a readable HLE for coordinate-based suffix clearing, using **sub_00419BD6** to probe the following span and **sub_00419C1F** to mark the preceding coordinate when required; **sub_00419D43** remains part of the larger bitmap shift algorithm; and **sub_00419DD0** plus the 0x419E35/0x419E37 continuation labels retain their wider floating-point state contract.


### CRT descriptor-mask continuations and initialization selector — manifest entries 731–745

The next 15 entries were checked against the Library `SpinWin.exe` disassembly:

- **731 — `sub_00419EFE`:** completes the shifted edge mask and writes one or two DWORDs according to the active bit width. It remains a continuation of the parent descriptor frame.
- **732 — `sub_00419F37`:** shared descriptor-mask epilogue. It now has readable HLE reproducing the exact `POP EDI`, `POP ESI`, `POP EBX`, `LEAVE`, `RET` sequence. The HLE restores the saved registers and caller frame while preserving EAX, ECX, EDX, and flags.
- **733–734 — `sub_00419F3C` / `sub_00419F52`:** descriptor wrappers for constants `0x004251C8` and `0x004251E0`. Both now have readable HLEs and exact guest-call, result, flag and stack tests; the shared `sub_00419DD0` converter remains instruction-lifted.
- **735–736 — `sub_00419F68` / `sub_00419F95`:** parser-backed temporary-record wrappers. Both now have readable HLEs that call `sub_0041B677`, preserve the parser end-pointer write-back, and pass the generated 12-byte record through their descriptor-specific wrapper.
- **737–738 — `sub_00419FD0` / `sub_00419FE0`:** the existing readable `strcpy` and `strcat` HLEs. Their bounded guest-memory, terminator, register, and cdecl-stack tests remain in place; no duplicate definitions were added.
- **739 — `sub_0041A041`:** now has a readable HLE for the saved-EDI string-copy entry. It handles the unaligned byte prefix, DWORD scan/copy loop, arithmetic NUL detector, and exact byte/word/DWORD terminator store. The independently enterable following blocks remain available in generated form.
- **740 — `sub_0041A061`:** now has a readable HLE for the pending-DWORD copy and aligned scan continuation, including the arithmetic NUL detector and exact terminal store widths.
- **741 — `sub_0041A066`:** now has a readable HLE for the initial aligned DWORD scan, arithmetic candidate detector, false-positive full-word copy, and byte/word/DWORD terminator dispatch.
- **742 — `sub_0041A0C0`:** decimal digit copy and rounding helper. It now has readable HLE reproducing guard-zero removal, rounding at five, carry propagation through nines, decimal-scale increment, and cdecl register/stack effects. Tests cover ordinary rounding, scale carry, and the below-five path.
- **743 — `sub_0041A137`:** now has readable HLE for numeric-information initialization. It converts the caller's 8-byte floating-point record into a temporary 80-bit extended record through `sub_0041A19B`, passes that record to the shared decimal formatter `sub_0041BB48`, and publishes the formatted text pointer and numeric fields in the CRT globals at `0x00918980`–`0x009189AC`.
- **744 — `sub_0041A19B`:** now has readable HLE for converting the 8-byte binary64-style record into the CRT's 80-bit extended representation. It preserves the explicit integer bit, exponent bias adjustment, sign, denormal normalization loop, zero and special-exponent cases, and native cdecl/register effects. Regression coverage now includes signed zero and the pre-shift EDX value from a subnormal normalization pass.
- **745 — `sub_0041A251`:** CRT initialization selector. It now has readable HLE that calls `sub_0041535A(2)`, returns the initializer's EAX value, reproduces the argument pop into ECX, and performs the wrapper's RET.

The focused self-test covers the `0x419F37` saved-register/frame restoration and flag preservation, the `0x41A251` callback target and ABI, and the numeric-information initializer/converter paths. The converter vectors check positive and negative zero, positive and negative one, the smallest subnormal, a top-bit subnormal requiring one normalization shift, and infinity; the focused checks also verify the output record, EAX/ECX/EDX results, preserved nonvolatile registers, flags, and caller stack. The split-function set routes `sub_0041A137` and `sub_0041A19B` to their readable implementations in `spinwin_runtime_helpers_entry.c`; shared-frame continuations remain instruction-lifted where they have no independent call contract.

### CRT exception filters and pointer-validation wrappers — manifest entries 761–775

The next 15 manifest entries were checked against the Library `SpinWin.exe` disassembly:

- **761 — `sub_0041A9EC`:** shared CRT failure continuation. It now has readable HLE that sets EAX to `0xFFFFFFFF`, publishes the original OR flags, restores EDI/ESI/EBX and the parent EBP frame, then returns.
- **762 — `sub_0041AA0A`:** shared CRT register/frame epilogue. It now has readable HLE for the exact saved-register and `LEAVE; RET` behavior while preserving EAX and incoming flags.
- **763 — `sub_0041AA2F`:** now has readable HLE for MSVC exception-signature recognition, registered-filter validation, callback dispatch, register preservation, and RET 4 stack cleanup. The nested SEH cleanup dispatcher remains instruction-lifted.
- **764–765 — `sub_0041AA75` / `sub_0041AA86`:** now have readable HLE for installing and removing the unhandled-exception filter through the relocated `SetUnhandledExceptionFilter` IAT slot at `0x0041D048`. The install path stores the returned previous filter at `0x009189B8`.
- **766–768 — `sub_0041AA93`, `sub_0041AAAF`, and `sub_0041AACB`:** now have readable HLE wrappers for `IsBadReadPtr`, `IsBadWritePtr`, and `IsBadCodePtr`, respectively. Each preserves the original arguments and converts the API's bad-pointer result into the executable's valid-pointer boolean.
- **769 — `sub_0041AAF0`:** existing readable unsigned-byte `strcmp` HLE; its equality, mismatch, prefix, high-byte and invalid-range tests remain in place.
- **770–771 — `sub_0041AB74` / `sub_0041AB8B`:** now have readable HLE for the ordered CRT error-report calls (category `0x0A`, runtime error `0x16`, follow-up callback value `3`) and the zero-return continuation.
- **772 — `sub_0041AB8E`:** now has readable HLE for the fixed character-class wrapper, forwarding byte mask `4` and no locale-word fallback to `sub_0041AB9F`.
- **773 — `sub_0041AB9F`:** existing readable byte/locale character-class predicate, with primary table, fallback table, miss, and disabled-fallback tests.
- **774–775 — `sub_0041ABD0` / `sub_0041AD69`:** now have readable HLE for locale/codepage initialization and OEM/ANSI/default codepage selection.

Thirteen HLEs are now covered in this window: `sub_0041A9EC`, `sub_0041AA0A`, `sub_0041AA2F`, `sub_0041AA75`, `sub_0041AA86`, `sub_0041AA93`, `sub_0041AAAF`, `sub_0041AACB`, `sub_0041AB74`, `sub_0041AB8B`, `sub_0041AB8E`, `sub_0041ABD0`, and `sub_0041AD69`. Together with the existing `sub_0041AAF0` and `sub_0041AB9F`, all fifteen entries in this range now have readable HLE replacements. The 0x416F4C dispatcher now has readable HLE for normal callback execution
and CRT error reporting. The portable host still does not dispatch guest
exceptions through the FS:[0] registration chain.

The focused tests verify shared-frame restoration, preserved registers and flags, filter IAT target/argument and registration storage, both pointer-and-length validators, the single-pointer code validator, exception-report callback ordering, and the character-class wrapper's arguments and stack-add flags. The full runtime-helper HLE suite passed **684 tests with zero failures**; the complete CI workflow passed **36/36 steps**.

### Executable-derived FPU conversion edge cases

The legacy vector tests for sub_0041997B and sub_00419A0D now follow the exact branch behavior in the Library executable. For sub_0041997B, the 0x300 subfield contributes 0x20000 only when zero, 0x10000 only when equal to 0x200, and no bits for 0x100 or 0x300. For sub_00419A0D, the 0x30000 field contributes 0x300 when zero, 0x200 when equal to 0x10000, and nothing for 0x20000 or 0x30000. These cases are covered by the updated vector tests and exhaustive HLE tests.

### Post-manifest executable text-gap audit

The 879-entry pcrecomp catalog was compared with the executable `.text` section in the Library `SpinWin.exe` (SHA-256 `67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2`). The section spans `0x00401000` through `0x0041C541` (exclusive end `0x0041C542`), and the final catalogued range at `sub_0041C538` ends exactly at that boundary. There is no additional executable tail after the last catalogued entry.

A byte-level review of the gaps found two additional code-shaped islands that are not in `functions.json`:

- **Uncatalogued `0x00419789` — 27 bytes, 11 instructions, one straight-line block.** It saves EBP, obtains a context pointer from its single stack argument, loads EBP from context offset `+0x00`, pushes the DWORDs at offsets `+0x1C` and `+0x18`, calls the existing `sub_00414B06` scope-unwind dispatcher, cleans those two arguments, restores EBP, and returns with `RET 4`. This is consistent with a small frame/context wrapper around the dispatcher, but its exact higher-level role is not yet established.
- **Uncatalogued `0x0041AA10` — 31 bytes, 15 instructions, five basic blocks.** This is an MSVC-style 64-bit left-shift helper operating on EDX:EAX with the count in CL. Counts below 32 use `SHLD EDX,EAX,CL` followed by `SHL EAX,CL`; counts from 32 through 63 move the original EAX into EDX, zero EAX, mask CL to five bits, and shift EDX; counts of 64 or more zero both result registers. The preceding byte at `0x0041AA0F` is an `INT3` boundary marker. The code shape strongly resembles the compiler helper commonly named `_allshl`, but the executable provides no symbol name.

Neither island has a direct CALL/JMP reference or a literal absolute pointer to its entry address in the executable. That does not rule out dynamically computed or externally supplied entry, but reachability is unproven. The larger non-catalogued gaps at `0x00403143`, `0x0040D6CA`, `0x0040E5BC`, `0x0040F875`, `0x00410275`, `0x00410832`, and `0x0041BB18` decode as pointer/selector/metadata tables rather than additional routines; the remaining short gaps are predominantly alignment traps or NOP padding; one inspected gap at `0x004196C1` contains three `INT3` bytes followed by the inline ASCII string `VC20XC00`.

The `0x0041AA10` island now has a readable stand-alone HLE in `spinwin_runtime_helpers_entry.c`. Its focused self-test exercises all 256 possible CL values and checks EDX:EAX, the low-byte-only ECX mutation, the plain RET's four-byte ESP advance, nonvolatile-register preservation, and the final arithmetic flags. The HLE publishes an explicit EFLAGS word so the zero-count CMP path, the 32-count AND path, and nonzero shift paths retain their distinct carry/zero/parity/sign/overflow behavior. AF and multi-bit-shift OF are undefined by x86; the portable model deterministically reports those undefined bits as zero.

The new HLE is deliberately **not** inserted into the generated `functions.json` or `recomp_dispatch.c`: the original island has no direct caller or static pointer reference, and its dynamic reachability is not yet established. It is therefore a separately tested helper implementation, not a claim that the generated guest dispatcher now routes calls at `0x0041AA10` to it. The `0x00419789` wrapper now also has a readable stand-alone HLE in `spinwin_runtime_helpers_entry.c`. It reads the context pointer from the entry argument at `[ESP+4]`, copies context `+0x00` into EBP, loads the two `sub_00414B06` arguments from `+0x18` and `+0x1C` in push order, and enters the already-catalogued scope-unwind dispatcher. It preserves the dispatcher's EAX result, restores the wrapper's incoming EBP, models the `ADD ESP,8` flag result, and applies the final `RET 4` stack cleanup. The focused test checks dispatcher target/arguments, pre-call ECX and EBP, EAX propagation, restored EBP, stack balance, final arithmetic flags, and a guarded invalid-context path. Like `0x0041AA10`, this wrapper remains a separately tested HLE and is not added to generated `functions.json` or `recomp_dispatch.c`: the binary has no direct branch or literal absolute pointer reference to `0x00419789`, so guest-dispatch reachability is still unproven.


### Standalone x87 multiply-back tolerance check

`sub_004153B5` now has a readable HLE in `spinwin_runtime_helpers_entry.c`, and its generated split-function body in `recomp_0000_part10.c` is routed to that replacement. The `sub_004153F3` failure tail-jump now uses `RECOMP_TAIL_CALL(sub_004153B5)` too, so its fallback path no longer carries a duplicate lifted copy of the check. The catalogued dispatcher entry already existed, so no dispatch-table edit was needed.

The routine loads the executable's three binary64 constants: numerator `3,145,727.0`, denominator `4,195,835.0`, and tolerance `1.0`. It computes the multiply-back residual `numerator - (numerator / denominator) * denominator`, then uses `FCOMP` / `FNSTSW` / `SAHF` and `JBE` to return one only when the residual is strictly greater than the tolerance. The stock constants produce a zero residual and return `EAX = 0`.

The HLE reads the constants from guest memory and checks the return slot and data ranges before access. Its volatile `double` intermediates retain the default `0x027F` x87 control word's 53-bit rounding at the divide and multiply steps. It leaves the caller's x87 stack untouched, restores EBP, preserves the other general registers, and applies the original cdecl `RET` stack advance. The zero/unordered path models the `XOR EAX,EAX` flags; the greater-than path retains the comparison flags.

The focused test covers the stock executable constants and a synthetic input whose positive residual exceeds one. It checks both return paths, EBP and nonvolatile-register preservation, x87-stack preservation, final flags, no helper dispatch, and stack balance.


### CRT processor precision-errata probe

`sub_004153F3` now has a readable HLE in `spinwin_runtime_helpers_entry.c`, and its generated split body is routed to the replacement. The executable first calls `GetModuleHandleA("KERNEL32")`, resolves `IsProcessorFeaturePresent` by name, then calls that export with feature index zero (`PF_FLOATING_POINT_PRECISION_ERRATA`). If the module or export lookup fails, it tail-jumps to `sub_004153B5`, the numeric x87 fallback described above.

The portable HLE collapses the module/procedure lookup pair to `hle_resolve("IsProcessorFeaturePresent")`, which checks the registered kernel32 shims. When found, the HLE calls it with feature index zero and returns its BOOL unchanged. When absent, it calls the existing x87 fallback through the guest dispatcher and preserves that helper's return flags. The focused test covers an available export returning both zero and one, an absent export taking the x87 fallback, invalid caller-stack rejection, register preservation, return flags, and cdecl stack balance.



### CRT locale decimal-separator insertion

`sub_0041541C` now has a readable HLE in `spinwin_runtime_helpers_entry.c`, and its generated split-function body is routed to the replacement. The routine case-folds the first byte through `sub_00419B0B`. If that result is `'e'`, insertion starts at the beginning; otherwise it skips byte zero and scans the following characters for the first byte that is not classified as a digit (ctype mask `4`). Single-byte code pages use the active ctype table directly, while multibyte code pages delegate classification to `sub_00419A96`.

At the selected boundary, the HLE inserts the byte stored at `0x00424FB4` and shifts the remaining suffix, including its NUL terminator, one byte to the right. The extra writable byte after the old terminator is part of the native routine's in-place buffer contract. The HLE checks guest-memory ranges before scanning or modifying the buffer.

The focused self-test covers a digit run followed by an exponent suffix, the initial uppercase `E` path, the multibyte-code-page classification route, terminal flags/register preservation, and an inaccessible input pointer.


### CRT scientific numeric formatter

`sub_0041551A` now has a readable HLE in `spinwin_runtime_helpers_entry.c`, and the generated split-function body is routed to it. With the recursion flag `0x009187F4` clear, the routine converts the by-value binary64 argument through `sub_0041A137`, rounds `precision + 1` significant digits with `sub_0041A0C0`, and inserts the configured decimal separator. The all-nines carry case updates the decimal record scale before exponent output.

When the recursion flag is set, the formatter reuses the decimal record at `0x009187F0`, shifts the existing digit string when a fractional part is requested, and inserts the separator after the leading digit. Both paths append the executable's `e+000` template, select lowercase or uppercase E from the fourth argument, and write the signed three-digit exponent from record scale minus one. A zero digit record leaves the exponent template at `+000`.

The focused tests cover ordinary formatting, negative values and negative exponents, uppercase E, all-nines rounding and exponent carry, zero, zero precision, the recursive digit-string path, buffer validation, helper argument order, callee-saved registers, and cdecl stack balance.

## CRT floating-point rounding entry: `sub_00414BB2`

`sub_00414BB2` is now a readable HLE wrapper, with its machine-code control flow checked against the supplied PE at `0x00414BB2–0x00414C80`. It reuses the existing CRT helpers rather than duplicating their implementation:

- The process CRT control word at `0x00424D00` is installed while preserving the caller's original x87 control word.
- Finite inputs go through `sub_004176AD` (`FRNDINT`). Equal results, or an input whose previous precision mask (`0x20`) was set, return the rounded value after restoring the old control word.
- An inexact result with precision unmasked is sent to `sub_0041704B` with exception flag `0x10`, CRT operation code `0x0B`, the original double, the rounded double, and the old control word.
- Positive and negative infinity return unchanged. Quiet NaNs are classified by `sub_004176E8` and routed to `sub_00416FF8`; the remaining all-ones-exponent cases use `sub_0041704B` with flag `0x08` and the original value plus the executable's `1.0` constant at `0x0041D448`.

The new entry tests cover integral and fractional values, masked versus unmasked precision, both infinity signs, quiet NaN, signalling NaN, helper argument order, x87 ST0 result depth, caller stack cleanup, and preserved registers.

This does **not** implement general guest `#MF` delivery or the Windows SEH chain. `kernel32_crt.c` still has explicit `RaiseException`/`RtlUnwind` stubs; those remain a separate host-runtime limitation.


See [SPINWIN_GUEST_SEH.md](SPINWIN_GUEST_SEH.md) for the byte-verified guest FS:[0] registration-record layouts, the executable's distinct translator/C++/scope-filter handlers, and the control-transfer work required before RaiseException and RtlUnwind can be implemented safely.
