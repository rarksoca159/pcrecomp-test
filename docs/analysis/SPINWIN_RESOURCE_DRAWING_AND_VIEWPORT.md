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


# Next resource-manager and lifecycle batch

This batch continues immediately after \`sub_004136B0\` and reconstructs 15 callable entries:

| Entry | Recovered behavior |
|---|---|
| \`sub_004136D0\` | Reset the 512-entry resource status vector, optionally refreshing manager/cache state. |
| \`sub_00413700\` | Apply a viewport position, clamp negative coordinates, and update integer and floating origins. |
| \`sub_00413810\` | Reset the resource pool and rebuild the manager cache. |
| \`sub_00413830\` | Convert timer elapsed time into a bounded simulation-tick count and update the baseline. |
| \`sub_004138A0\` | Poll resource groups, detect newly available resources, advance pending ticks, update descriptor transforms, and run the active viewport pass. |
| \`sub_00413DE0\` | Reinitialize resource-manager state and clear manager mode flags. |
| \`sub_00413E00\` | One-time manager initialization guarded by \`0x00424C98\`. |
| \`sub_00413E30\` | Reload the selected package from the resource map and rebuild manager state. |
| \`sub_00413E80\` | Alternate entry into the shared resource-refresh routine. |
| \`sub_00413E90\` | Register global-object construction and shutdown. |
| \`sub_00413EA0\` | Construct the global resource-manager object. |
| \`sub_00413EB0\` | Register its destructor through the executable's atexit helper. |
| \`sub_00413EC0\` | Invoke destruction on the fixed global object. |
| \`sub_00413ED0\` | Install the base-destructor vtable. |
| \`sub_00413EE0\` | Call the base constructor and install the manager vtable. |

## Fidelity and guards

The viewport conversion follows the executable's FISTP-QWORD truncation behavior. The resource refresh preserves the two resource-group polling paths, availability masks, fixed-tick loop, descriptor scale calls, viewport restoration, timer bookkeeping, and render/update call order. The two list walks are bounded to protect the host from corrupt guest counts; valid game state is expected to remain well below those guards.

The one-time constructor/destructor wrappers preserve the observed global object address and vtable values. The generated translated bodies remain available for comparison in history, while the runtime helper entrypoints use readable C.

## Verification coverage

New tests exercise the 512-word status reset, coordinate clamping and origin calculation, timer rollback and tick pacing, both resource-refresh entrypoints, manager initialization/reset paths, package reload flow, and global object constructor/destructor registration.


The follow-up fidelity pass also pins down the two FCOM boundary branches: the viewport shifts back only when its far edge meets or crosses the resource extent, and a zero-tick sample raises the scheduling interval to one without advancing the measured timer baseline. The descriptor-table traversal treats a negative guest count as empty, matching the source's signed `jle` guard.


# Resource run-loop, CRT and memory utilities

The next fifteen callable entries after \`sub_00413EE0\` have readable runtime replacements:

| Entry | Recovered role |
|---|---|
| \`sub_00413F00\` | Alternate entry to the shared resource-update tick. |
| \`sub_00413F10\` | High-resolution frame-time sampling and frame setup. |
| \`sub_00413F50\` | Sixteen-entry colour palette conversion, resource-map setup and screen-manager construction. |
| \`sub_00414190\` | Resource package shutdown and draining of resource maps A–D. |
| \`sub_004141E0\` | Frame-boundary timer bookkeeping, resource reload and maintenance. |
| \`sub_0041429A\` | CRT floating-point callback setup and exception-state initialization. |
| \`sub_004142B2\` | Installation of six floating-point callback addresses. |
| \`sub_004142EC\` | QWORD FISTP helper using the original truncate control-word mode. |
| \`sub_00414320\` | Overlap-safe guest-memory move. |
| \`sub_00414655\` | Growable CRT exit-callback vector append. |
| \`sub_004146C2\` | Exit-callback registration status wrapper. |
| \`sub_004146D4\` | Initial allocation of the CRT exit-callback vector. |
| \`sub_00414703\` | Bounded CRT string-conversion wrapper with its 0x42-byte descriptor. |
| \`sub_00414755\` | Stream/object release and buffer cleanup. |
| \`sub_004147AB\` | Stream acquisition and transfer dispatch. |

## Address classification

The address range \`0x00414240–0x00414294\` contains import jump thunks (indirect jumps through the image's import table). They were not counted as separate game routines or rewritten as native helpers. The large block at \`0x00414320\` was treated as one overlap-safe memory-move routine; its internal jump-table labels remain implementation details, not extra functions.

## Fidelity notes and tests

The graphics initializer preserves the sixteen observed RGB tuples, uses the active pixel depth for conversion, initializes the two named map roots, and constructs the root viewport object. The shutdown helper drains the four 0x18-byte map control blocks using their stored count/record pointers. The QWORD conversion helper preserves the caller's x87 control word and pops exactly one x87 value. Guest-memory move delegates to host \`memmove\` after validating both guest ranges, preserving overlap semantics.

Tests cover the alias/timer call sequence, every palette entry, four-map shutdown, frame-boundary timing, CRT floating-point callback addresses, positive and negative truncating FISTP, overlapping memory moves in both directions, callback-vector growth/fallback allocation, string conversion scratch arguments, stream cleanup and stream transfer.


# Manifest continuation: entries 416–430

In the repository's ordered `functions.json` manifest, entries 416–430 span
`0x00412D50–0x004134DD`. This is not a set of fifteen independent C
routines: the disassembler also records several branch destinations and
interior continuation points as separate entries. The runtime HLE implements
the enclosing callable routines once, rather than duplicating those shared
blocks.

| Entry | Address | Recovered role |
|---:|---|---|
| 416 | `sub_00412D50` | Reorder adjacent records in the selected active-resource group when their timestamps are out of order. |
| 417 | `sub_00412D5F` | Entry after the reorder routine's saved-register prologue; begins the active-list scan. |
| 418 | `sub_00412D6D` | Internal group-key scan loop. |
| 419 | `sub_00412D9D` | Internal next-record validation and timestamp comparison block. |
| 420 | `sub_00412DF0` | Shared saved-register epilogue for the reorder routine. |
| 421 | `sub_00412E00` | Draw an interpolated resource frame, selecting the affine or basic sprite backend. |
| 422 | `sub_00412FA6` | Interior fallback block that forwards the prepared frame to the basic sprite renderer. |
| 423 | `sub_00412FC0` | Draw through the legacy affine tile backend. |
| 424 | `sub_00413120` | Draw through the masked tile backend when its optional texture is present; otherwise use the ordinary tile backend. |
| 425 | `sub_004132E0` | Draw an indexed frame at the supplied origin. |
| 426 | `sub_00413320` | Draw an indexed frame after adding caller-provided x/y offsets. |
| 427 | `sub_00413370` | Walk the active-resource list, apply each record's viewport bounds, render eligible frames, and call the record callback. |
| 428 | `sub_004133B8` | Interior active-record iteration entry after the viewport routine's prologue and initial state capture. |
| 429 | `sub_004134D7` | Internal final-edge clamp in the viewport-bound calculation. |
| 430 | `sub_004134DD` | Internal draw-eligibility checks and selection between interpolated and tile rendering. |

## Reorder comparison correction

The original instructions at `0x00412DB4–0x00412DC8` load the candidate
record's float at `+0x78` and compare it with the predecessor's float at
`+0x78`. The carry/status test is a strict less-than test: equal timestamps
do not trigger a reorder. The HLE implementation now uses that same field
instead of the unrelated `+0xA0` field. When the next record is earlier, it
is unlinked and reinserted through the existing timestamp-aware ordered-list
helper; the scan then restarts from the head.

The viewport integration test now drives a populated active list through the
masked tile path, checks the record's draw coordinates, and verifies that the
prior clipping rectangle is restored. Together with the reorder regression
test, this covers the active paths that the earlier no-active-key and
empty-viewport tests did not exercise.


# Manifest continuation: entries 431–445

The next fifteen rows in `functions.json` span
`0x00413549–0x00413BBB`. They do not represent fifteen independent callable
functions. The disassembler retained several overlapping entries that begin
inside the viewport routine or the resource-update loop. The runtime uses
one HLE implementation for each enclosing routine; it does not create
standalone HLE wrappers for interior basic-block aliases.

| Entry | Address | Recovered role |
|---:|---|---|
| 431 | `sub_00413549` | Viewport-render continuation: dispatches the active-record callback, restores the saved clipping values, and resumes the list walk. It shares the live register/stack frame of `sub_00413370`. |
| 432 | `sub_004135A0` | Viewport clipping-bound writeback and the shared saved-register/stack epilogue. It has no direct call references and is not a separate API. |
| 433 | `sub_004135D0` | Clear resource registration counters and reset all 512 active-pool records and links. |
| 434 | `sub_00413620` | Initialize viewport offsets and dimensions, then call the viewport-position routine. |
| 435 | `sub_00413670` | Remove a pending resource-map entry, load its package, rebuild manager state, and clear the pending pointer. |
| 436 | `sub_004136B0` | Look up the supplied name in resource-map C and store/return the found entry. |
| 437 | `sub_004136D0` | Optionally reset manager/cache state, then clear the 512-DWORD resource-load status vector. |
| 438 | `sub_00413700` | Apply a viewport position, perform manager-boundary adjustment when requested, clamp negative/NaN coordinates, and update integer and floating origins. |
| 439 | `sub_00413810` | Reset the active-resource tick and pool, then rebuild the resource-manager cache. |
| 440 | `sub_00413830` | Convert elapsed high-resolution timer units into simulation ticks, with rollback and long-frame handling. |
| 441 | `sub_004138A0` | Poll both resource groups, accumulate newly available flags, execute pending simulation ticks, update descriptor transforms, restore viewport state, reorder active records, and draw the viewport. |
| 442 | `sub_004138BA` | Interior group-scan block that compares the current resource-group state and records it before polling individual resource handles. |
| 443 | `sub_004139DC` | Shared join that stores the current group-state bits after the resource-state query. |
| 444 | `sub_004139E3` | Interior branch block comparing the current group state with the selected group and entering per-resource availability checks. |
| 445 | `sub_00413BBB` | Interior availability-mask update that sets the group’s 0x40 pending bit before the loop commits the current group state. |

## Entry classification and test coverage

Entries 431–432 are continuations of `sub_00413370`, not independent
callable APIs; the HLE viewport pass already owns the callback dispatch and
restores all four prior clipping globals. Entries 442–445 are branches and
join points inside `sub_004138A0`; the HLE resource-refresh routine owns the
two-group loop and its 1/2/4/8/16/32/64 availability mask.

The callable entries in this range already have readable HLE implementations
and tests in `spinwin_runtime_helpers_entry.c` and
`spinwin_runtime_helpers_entry_selftest.c`. This continuation adds a
regression case for the signed descriptor-table count: the original uses a
signed `JLE` guard, so a negative count must skip the descriptor walk rather
than becoming a very large unsigned iteration count.

The viewport integration test checks the final integer backend position after
frame-size and glyph-anchor compensation (50, 59 for its seeded 16×12 frame).


# Manifest continuation: entries 446–460

The ordered manifest window `0x00413BCB–0x00413F50` contains thirteen callable HLE entries and two interior control-flow entries.

- `sub_00413BCB` and `sub_00413CAC` are interior blocks of the resource-update routine. The first resumes the resource-group state/tick loop using live register and stack state; the second enters the shared frame-tail sequence for viewport bounds, descriptor transforms, viewport restoration, reordering, and rendering. Neither should be given a duplicate standalone HLE body: `sub_004138A0` already reconstructs the complete owning path.
- `sub_00413DE0` resets manager/cache state and clears the two mode flags.
- `sub_00413E00` is the one-time initializer guarded by `0x00424C98`.
- `sub_00413E30` reloads the selected package: it first queries the map, falls back to the cached map entry when the query misses, removes the selected entry, loads its package, and resets the manager.
- `sub_00413E80` and `sub_00413F00` are alternate wrappers into the shared resource-update tick at `sub_004138A0`.
- `sub_00413E90` joins global-object construction and destructor registration. `sub_00413EA0` constructs the fixed manager object; `sub_00413EB0` registers `sub_00413EC0` with the executable's atexit helper; `sub_00413EC0` runs the destructor; `sub_00413ED0` installs the base-destructor vtable; and `sub_00413EE0` invokes the base constructor before installing the manager vtable.
- `sub_00413F10` samples the timer, passes its QWORD double representation to the elapsed-time converter, then runs frame setup.
- `sub_00413F50` resets resource registrations, converts the sixteen fixed RGB palette entries using the active pixel depth, registers both resource-map roots, creates the root viewport using the screen dimensions, and reloads the selected package.

## Verification

The existing HLE suite covers the shared resource tick, both alternate tick wrappers, the one-time manager guard, manager reset, global object construction/destruction, the QWORD timer-converter argument, all sixteen palette values, and root viewport dimensions. Additional regression checks now exercise both successful selected-map lookup and cached-entry fallback during package reload, including the remove/load call arguments. Palette checks also assert the active pixel depth passed to each conversion and the order of the two resource-map roots.

These entries reuse the runtime replacements already present in `spinwin_runtime_helpers_entry.c`; no duplicate wrappers were added for the two interior blocks.


# Manifest continuation: entries 461–475

This manifest window contains two ordinary resource-lifecycle routines followed by thirteen import jump thunks. The two C routines already have readable HLE replacements; the import thunks preserve the original six-byte indirect tail-jump behavior and must not be rewritten as standalone function logic.

## Resource shutdown and frame boundary

- `sub_00414190` shuts down the package/font-side state, then drains resource maps A–D. Each map releases its record payloads and backing array, then clears its count and pointers.
- `sub_004141E0` samples the frame timer, applies the bounded tick calculation in `sub_00413830`, optionally restores and recreates the display when `0x008ED550` is nonzero, reloads a pending package through `sub_00413670`, runs frame maintenance, and updates the two elapsed-time globals.

The strengthened self-test now checks all four map control blocks are cleared, validates the package-close/font-release/manager-reset ordering, and pins down both frame-boundary paths: the normal idle path and the display-change restore/recreate path. It checks exact helper-call order and caller stack balance.

## Import jump thunks

Each thunk executes `jmp dword ptr [IAT slot]`; the executable's import-stub table names the resolved import associated with that slot.

| Manifest entry | IAT slot | Imported target |
|---|---:|---|
| `sub_00414240` | `0x0041D000` | `DDRAW.dll::DirectDrawCreate` |
| `sub_00414246` | `0x0041D1C0` | `fmod.dll::_FSOUND_SetSFXMasterVolume@4` |
| `sub_0041424C` | `0x0041D1C4` | `fmod.dll::_FSOUND_PlaySound@8` |
| `sub_00414252` | `0x0041D1C8` | `fmod.dll::_FSOUND_SetPaused@8` |
| `sub_00414258` | `0x0041D1CC` | `fmod.dll::_FSOUND_SetPan@8` |
| `sub_0041425E` | `0x0041D1D0` | `fmod.dll::_FSOUND_SetVolume@8` |
| `sub_00414264` | `0x0041D1D4` | `fmod.dll::_FSOUND_SetFrequency@8` |
| `sub_0041426A` | `0x0041D1D8` | `fmod.dll::_FSOUND_PlaySoundEx@16` |
| `sub_00414270` | `0x0041D1F4` | `fmod.dll::_FSOUND_StopSound@4` |
| `sub_00414276` | `0x0041D1F0` | `fmod.dll::_FSOUND_Sample_Load@20` |
| `sub_0041427C` | `0x0041D1EC` | `fmod.dll::_FSOUND_Init@12` |
| `sub_00414282` | `0x0041D1E8` | `fmod.dll::_FSOUND_SetMemorySystem@20` |
| `sub_00414288` | `0x0041D1E4` | `fmod.dll::_FSOUND_GetVersion@0` |

The jump destinations are resolved through the IAT at runtime. These entries do not own state or perform argument conversion themselves, so the existing import bridge remains the correct implementation boundary. The next manifest entries continue the import-thunk sequence.


# Manifest continuation: entries 476–490

This range contains two import thunks, eleven entries with existing HLE replacements, one one-byte return epilogue, and one exception-frame transfer preserved in its lifted instruction-level body.

## FMOD import thunks

| Manifest entry | IAT slot | Imported target |
|---|---:|---|
| `sub_0041428E` | `0x0041D1E0` | `fmod.dll::_FSOUND_Close@0` |
| `sub_00414294` | `0x0041D1DC` | `fmod.dll::_FSOUND_Sample_Free@4` |

Both are six-byte indirect tail jumps. They are import dispatchers, not FMOD implementations, and continue to use the import bridge.

## CRT floating-point and memory helpers

- `sub_0041429A` initializes the CRT floating-point state: installs six callback addresses, runs the FP setup helper, records its result, and clears the pending FP exception state.
- `sub_004142B1` is a one-byte `ret` immediately following the initializer body. It is an epilogue entry, not a separate operation.
- `sub_004142B2` writes the six fixed CRT callback function pointers.
- `sub_004142EC` performs an x87 `FISTP QWORD` using truncate-toward-zero mode, pops one x87 value, and restores the original control word. Non-finite and out-of-range values produce the x87 integer-indefinite value.
- `sub_00414320` implements the overlap-safe CRT memory move and returns the destination.

## CRT callback and stream helpers

- `sub_00414655` appends a callback pointer to the growable CRT exit-callback vector, growing it by 0x10 bytes when required.
- `sub_004146C2` wraps callback registration with the CRT's zero/-1 status convention.
- `sub_004146D4` initializes the callback vector with an 0x80-byte allocation and a 0x18-byte fallback.
- `sub_00414703` calls the secure string-conversion helper with its 0x42-byte descriptor and output-pointer scratch cell.
- `sub_00414755` releases a stream's associated resources, closes its handle, and frees the buffer only when the close status succeeds.
- `sub_004147AB` acquires a stream and forwards the three caller arguments plus the stream handle to the transfer helper.
- `sub_004147CB` is the fixed-size wrapper that forwards two caller arguments and a transfer length of 0x40.

## Exception-frame tail transfer

`sub_004147DE` remains in the generated instruction-level body rather than being rewritten as a normal HLE call. Its observed sequence establishes a frame, removes the current registration from `FS:[0]`, restores ESP from the saved-context structure at `[context - 4]`, restores EBP from `context + 0x0C`, and performs an indirect tail jump through the target at `[frame + 8]`. Keeping the final transfer as a tail jump preserves the resumed frame and caller return path.

## Verification

Existing tests cover callback-table installation, signed and unsigned x87 conversions, overlapping memory moves, callback-vector growth and fallback allocation, secure string conversion, stream cleanup, stream acquisition, and the fixed-size 0x40 transfer wrapper. Additional regressions now check x87 integer-indefinite results for NaN and positive overflow, failed callback-vector reallocation without corrupting the original vector, and failed stream close without freeing the still-owned buffer.

The frame-boundary test from the preceding batch also now verifies the required restore → recreate → maintenance ordering and the three post-maintenance timer samples without assuming that no additional helper calls can occur in that path.


# Manifest continuation: entries 491–505

This window covers MSVC C++ exception dispatch, exception-range lookup, and
structured-exception (SEH) frame setup. Several manifest entries are alternate
entry points into shared frame bodies; they are documented as continuations
rather than treated as unrelated C routines.

## Frame and dispatch paths

- `sub_00414812` and `sub_00414819` are short context-transfer stubs. Each
  pops EAX and ECX, exchanges EAX with the next stack DWORD, and tail-jumps
  through the exchanged EAX value. Their indirect tail transfer is significant
  to the resumed stack state, so both remain instruction-level code.
- `sub_00414820` establishes an SEH registration frame, records the previous
  `FS:[0]` chain head, and calls `sub_0041C440` with the caller's two
  arguments and the `sub_00414848` continuation. The continuation at
  `sub_00414848` clears bit `0x02` in the metadata DWORD at
  `[argument + 4]`, unlinks the temporary frame from `FS:[0]`, restores the
  saved registers, and returns with the original eight-byte argument cleanup.
- `sub_0041486F` is the readable HLE bridge to `sub_004166FB`. It forwards
  four stack arguments, the incoming EAX value, and three trailing zero
  arguments as the original eight-DWORD dispatch frame; it stores the result
  into the fourth stack argument slot and preserves EBX, ESI, and EDI.
- `sub_004148A5` installs a temporary SEH frame whose handler continuation
  is `sub_004148F9`, invokes `sub_00416F00` with three caller values, restores
  the previous `FS:[0]` link, and returns. `sub_004148F9` builds the
  eight-DWORD dispatch frame from the two caller arguments and descriptor
  fields at offsets `+0x08`, `+0x0C`, and `+0x10`, then calls
  `sub_004166FB`.
- `sub_0041491E` creates a 0x34-byte local frame, installs a temporary
  `FS:[0]` registration, initializes its saved state and callback arguments,
  and invokes the indirect callback stored at `0x00918854`. Entries
  `sub_004149A4` and `sub_004149CA` are exception-cleanup and epilogue
  continuations inside that same frame; neither owns an independent prologue.
- `sub_004149D2` is the unwind/dispatch continuation. It checks the frame
  metadata mask `0x66`; on the flagged path it marks `[frame + 0x24]` and
  returns disposition 1. Otherwise it dispatches through
  `sub_004166FB`; when that leaves the frame unhandled, it enters
  `sub_00414820`, restores ESP and EBP from the saved frame fields, and
  tail-jumps through the saved target at `[frame + 0x18]`.

## Exception metadata and cleanup

- `sub_00414A47` is the readable exception-range lookup. The object supplies
  a signed record count at `+0x0C` and a 0x14-byte-stride record array at
  `+0x10`. It searches records from the end, tests the signed interval
  `low < key <= high`, uses the signed match count to select an interval,
  and writes the resulting index and boundary through the two output pointers.
  A negative record count, invalid record array, or invalid computed record
  address is routed to the runtime's invalid-parameter helper
  `sub_00416FA2`.
- `sub_00414AC4` sets up another SEH registration through
  `sub_0041C440`, passing `sub_00414ADC` as its cleanup continuation.
  `sub_00414ADC` is the matching register/stack epilogue entry, not a
  separate high-level operation.
- `sub_00414AE4` is the readable exception-filter helper. It tests
  `record[+4] & 0x06`: a clear mask returns disposition 1; either unwind bit
  returns disposition 3 and publishes the second argument through the fourth
  argument's output pointer.

## Verification

The exception-helper regression suite now also checks that the dispatch bridge
rejects a wrapping stack frame without calling the dispatcher, that exception
range lookup uses signed comparisons across overlapping intervals, and that
negative record counts or a missing record array fail without modifying the
output cells. Filter tests cover each unwind bit, both bits together, and
unrelated flag bits. Existing tests continue to cover successful dispatch,
callee-saved register preservation, interval lookup, and the output value
published during unwind.

Entries `sub_00414848`, `sub_004149A4`, `sub_004149CA`, and
`sub_00414ADC` remain continuation/epilogue entry points in their owning
frame paths. The instruction-level implementations for frame setup,
callback invocation, and final tail transfers remain intact.


# Manifest continuation: entries 506–520

This window continues the CRT exception runtime, then covers numeric
conversion, buffered stream I/O, stream-buffer configuration, and a dynamic
CRT table lookup. The small SEH state helpers now have readable HLE bodies;
the larger numeric and stream routines remain in their lifted instruction
sequences so their x87 state, callback ordering, and partial-I/O behavior stay
visible.

## Exception handling and context save

- `sub_00414B06` walks a three-DWORD callback/handler table supplied through
  the exception state. It installs a temporary `FS:[0]` registration using
  `sub_00414AE4`, advances the table's current callback index, skips entries
  already marked complete, initializes the pending callback context through
  `sub_00414B9A`, then invokes the function pointer in the record. It removes
  its temporary registration on the normal exit path.
- `sub_00414B6E` is now a readable HLE predicate. It returns one only when
  the active `FS:[0]` frame uses handler `0x00414AE4` and its saved stack
  marker matches the marker stored in the referenced context.
- `sub_00414B91` saves the live EAX, ECX, and EBP values to the fixed context
  record at `0x00424CF0`; its original `ret 4` argument cleanup is retained.
- `sub_00414B9A` saves the same record, but sources the ECX field from
  `[EBP + 8]`. Both save helpers preserve EBX and the caller's ECX.
  `sub_00414BA4` is their shared store/epilogue continuation and remains in
  generated code rather than becoming a separate HLE API.

## Floating-point and integer arithmetic

- `sub_00414BB2` is the CRT's floating-value formatting path. It reads the
  input double from the stack, obtains the active formatting state through
  `sub_00417820`, branches on the IEEE-754 exponent field, and routes normal
  and exceptional formatting cases through the CRT conversion helpers
  `sub_004176E8`, `sub_004176AD`, `sub_00416FF8`, and
  `sub_0041704B`. The routine's x87 loads, comparisons, and stack pops are
  kept in the lifted body.
- `sub_00414C90` is the signed 64-bit division helper. It normalizes the signs
  of the dividend and divisor, uses a two-stage DWORD divide when the divisor
  high word is zero, and otherwise uses a shift-and-subtract quotient path.
  The result is returned in EDX:EAX.
- `sub_00414D40` is the readable 64-bit multiply HLE. It multiplies the two
  stack-supplied QWORD operands and returns the low 64 product bits in
  EDX:EAX. Tests now cover the low-DWORD fast path, cross-product carry,
  full-width operands, register preservation, ret-16 cleanup, and invalid
  wrapped stack input.

## Buffered stream input/output

- `sub_00414D74` is an fread-style transfer routine. It computes
  `size * count`, consumes buffered bytes first when the stream has a usable
  read buffer, and falls back to the stream's block/single-byte callbacks.
  It updates the stream buffer pointer and remaining-byte count as bytes are
  consumed, sets EOF/error state flags on the corresponding callback results,
  and returns the number of complete items transferred.
- `sub_00414E41` is the shared register/frame epilogue for that input path.
- `sub_00414E5C` is the corresponding fwrite-style path. It consumes the
  requested byte range in bounded chunks, uses the stream's block callback
  when buffering permits, and falls back to byte-at-a-time output when the
  stream mode requires it. Its completion and error paths converge on
  `sub_00414F4D`.
- `sub_00414F4D` is the output path's common epilogue; it is not an
  independent operation.

## Stream configuration and table growth

- `sub_00414F66` configures a stream's buffering mode. It accepts the three
  CRT modes (0, 1, and 2), clears the prior buffering flag, flushes a stream
  when switching to the unbuffered mode, refreshes the stream state, installs
  the default 0x200-byte buffer size where needed, and passes the final buffer
  arguments to `sub_00418052`. Unsupported modes set the CRT invalid-argument
  value `0x16` and return failure.
- `sub_00414FF2` is a wrapper that passes the caller's key and the global
  table pointer at `0x0091885C` into `sub_00415004`.
- `sub_00415004` searches the current table for the requested entry by
  repeatedly resolving its candidate through `sub_00415030`. If the
  candidate does not match, it advances/resizes through `sub_00418244`;
  it returns the matching table value or zero when the search reaches the
  table's terminal boundary.

## Verification

New HLE tests cover the exception-frame predicate's positive, wrong-handler,
and mismatched-marker cases, plus both fixed-record context-save entry points
and their register/stack contracts. The 64-bit multiply test now additionally
checks full-width QWORD operands and a wrapping argument frame. The larger
floating-point, division, stream read/write, and stream-buffer routines remain
instruction-level implementations in the generated source.


# Manifest continuation: entries 521–535

This window contains CRT heap allocation, reallocation/free support, configuration
string acquisition, application startup, and small parsing/conversion helpers.
Only the bounded allocation wrapper is replaced with a new HLE entry in this
batch; the more stateful reallocation, stream, initialization, and parsing
paths remain lifted so their original helper calls and frame layout stay
explicit.

## Heap allocation and cleanup

- `sub_00415030` allocates a CRT block. For requests up to
  `0xFFFFFFE0`, it first probes the internal block cache through
  `sub_0041862F`. A cache hit is returned directly. On a miss, zero bytes
  are promoted to one and the request is rounded upward to a 16-byte boundary
  before calling `HeapAlloc(heap, 0, aligned_size)` through IAT slot
  `0x0041D108`. Requests above the unsigned guard skip the cache probe.
  The new HLE test covers a cache hit, cache miss, alignment, zero-size
  minimum, overflow guard, register preservation, and stack balance.
- `sub_00415066` is the zero-initializing allocation path. It multiplies
  count by element size, normalizes the aligned allocation size, checks the
  internal block cache, and otherwise uses `HeapAlloc` with the zero-memory
  flag. It can retry after expanding the allocator's internal capacity; the
  retry and cleanup branches remain instruction-level code.
- `sub_004150E3` is the realloc-style wrapper. A null pointer delegates to
  the table-backed allocator wrapper; a zero new size releases the old block.
  Otherwise it looks up the block descriptor and chooses between its
  descriptor-resize path, the internal allocator, and a newly allocated
  process-heap block with bounded copying of the old contents.
- `sub_0041510D` and `sub_004151FE` are shared zero-result and register/frame
  epilogue entry points inside the realloc path, not independent routines.
- `sub_00415203` already has a readable HLE implementation: it frees a
  registered block through its descriptor, or falls back to
  `HeapFree(heap, 0, pointer)` for unregistered blocks.

## Configuration and startup

- `sub_00415232` is a string/configuration conversion wrapper. It obtains
  the source string state, invokes the secure conversion helper with the
  caller's destination and size, then releases the temporary string state.
- `sub_00415264` is the large application initialization routine. It installs
  an SEH frame, calls `KERNEL32!GetVersion` through IAT slot
  `0x0041D0E8`, and unpacks the major, minor, and build fields into the
  game's version globals. It then queries command-line/startup information,
  initializes the resource and window-side subsystems, runs the startup
  callback, and initializes the first frame's rendering state. Its large call
  sequence remains in lifted C.
- `sub_0041534F`, `sub_0041535A`, and `sub_0041537F` are cleanup continuations
  reached from startup's exception/exit paths. They close the current startup
  resource, perform the conditional CRT cleanup callback, and release the
  associated stream/resource handle. They share caller frame state and are
  retained as lifted continuations.
- `sub_004153A3` already has a readable HLE wrapper that forwards the fixed
  startup arguments `0x10000` and `0x30000` to `sub_00419965`; existing
  tests verify the values and return propagation.

## Numeric and text helpers

- `sub_004153B5` performs an x87 floating-point remainder/tolerance check
  using the fixed constants at `0x0041D478`, `0x0041D480`, and
  `0x0041D448`. It compares the computed remainder with the tolerance value
  and returns a Boolean result. The exact x87 sequence remains lifted.
- `sub_004153F3` resolves an optional runtime entry point through the
  executable's import slots and calls the resolved function when available;
  otherwise it falls back to the floating-point check at
  `sub_004153B5`.
- `sub_0041541C` scans a string using the game's character classification
  helper/table, locates the run boundary, and rotates the bytes around the
  configured separator byte. Its byte-level loop remains instruction-level
  code to preserve the original table-driven classification behavior.

## Verification

New HLE regression cases assert the exact cache-lookup and HeapAlloc calls,
including the process heap handle, flags, aligned sizes, zero-size behavior,
and the high-size cache-bypass branch. Existing tests continue to cover the
registered-block and HeapFree paths in `sub_00415203`, and the fixed-argument
startup wrapper at `sub_004153A3`.


# Manifest continuation: entries 536–550

This range covers CRT decimal normalization and floating-point text
conversion, conversion dispatch, string-prefix adjustment, stream-character
wrappers, and callback-table finalization. The scientific, fixed, and general
formatting bodies remain lifted because they depend on several CRT conversion
helpers and shared formatting state. The small dispatcher, bridge, and
callback helpers have readable HLE implementations.

## Decimal and floating-point formatting

- `sub_00415476` normalizes a decimal result in place. It finds the configured
  separator byte at `0x00424FB4`, removes insignificant trailing fractional
  zeroes, removes the separator if the fractional part becomes empty, and
  preserves an `e`/`E` exponent suffix. Tests cover a retained exponent,
  an all-zero fraction, and unchanged significant digits.
- `sub_004154C4` tests a stack-supplied double against the threshold
  `8589934592.0` (`2^33`). Values at or above the threshold return one;
  values below it and unordered NaN comparisons return zero.
- `sub_004154DC` is a lifted eight-byte floating-value adapter. It selects
  either the pointed-to source value or the fallback value passed by the
  caller, uses the matching CRT helper (`sub_00419F68` or
  `sub_00419F95`), and writes the resulting QWORD to the output pointer.
- `sub_0041551A` is the scientific-notation formatter. It uses the CRT's
  digit-conversion helper, accounts for sign and precision, emits the
  decimal separator and exponent form, and delegates string positioning to
  the local buffer helpers. Its x87 and character-generation sequence remains
  instruction-level code.
- `sub_0041561E` is the fixed-point formatter. It shares the digit-conversion
  state with the scientific path, builds the requested integral/fractional
  digits, and handles zero-padding and sign placement. Its detailed conversion
  loop remains lifted.
- `sub_004156FC` is the general-format path. It obtains the decimal exponent
  and selects the fixed or scientific route according to the requested
  precision and exponent range. Its conversion body remains lifted.
- `sub_00415797` and `sub_004157BE` are HLE bridges for the scientific and
  fixed formatters. Each sets the recursion guard at `0x009187F4`, forwards
  the original arguments, propagates the result, then clears the guard.
- `sub_004157E1` is the format-letter dispatcher: `e`/`E` selects
  scientific output, `f` selects fixed output, and other format letters
  select general output. Its dispatch tests verify argument order and return
  propagation.

## String and stream helpers

- `sub_00415832` shifts a NUL-terminated string right by the requested
  prefix length. It obtains the length through `sub_00416680` and performs
  an overlap-safe move through `sub_00414320`, including the terminator.
  A zero shift is a no-op that leaves EAX unchanged.
- `sub_00415857` now has a readable HLE replacement. It first invokes the
  optional callback stored at `0x00424CDC`, then drains the callback-table
  ranges `[0x0041F034, 0x0041F048)` and
  `[0x0041F000, 0x0041F030)` in that order. Regression tests pin down both
  the optional-callback and null-callback paths, table bounds, ordering, and
  caller stack balance.
- `sub_00415884` and `sub_00415895` are fixed-mode wrappers around
  `sub_004158A6`. They forward `(stream, 0, 0)` and `(stream, 1, 0)`
  respectively, preserving the shared routine's result.
- `sub_004158A6` is the shared CRT stream-character/buffer-state routine.
  It updates stream mode and cursor state, drains pending callbacks when
  required, and routes buffer refill/flush work through the CRT helpers.
  Its stateful branches remain in lifted code.
- `sub_0041593F` walks a half-open DWORD callback range, skips null entries,
  and invokes each non-null function pointer with no arguments. Its HLE
  implementation preserves ESI and the cdecl stack contract.

## Verification

The existing formatter tests cover decimal normalization, the (2^33)
threshold (including NaN), scientific/fixed/general wrapper argument order,
the format dispatcher, string shifting, and both stream-mode wrappers. The
new callback-finalizer test confirms that the optional callback runs before
the two fixed callback ranges and that the ranges are still drained when the
optional callback is null. The conversion-heavy formatter bodies and shared
stream state machine remain instruction-level implementations rather than
speculative rewrites.



# Manifest continuation: entries 551–565

## CRT stream and allocator helpers

- `sub_00415959` is the CRT allocation-size query. It first asks the private
  allocation-descriptor lookup at `sub_004182D9`; when the pointer belongs to
  the private allocator, it reads the stored DWORD immediately before the
  buffer and subtracts the nine-byte allocator header. Otherwise it forwards
  `HeapSize(process_heap, 0, buffer)` through the import slot
  `0x0041D0AC`. The readable HLE and both-path regression coverage were
  already present.
- `sub_00415982` writes one character to a CRT stream. It validates the
  stream's write-state flags, resets the write count and buffer cursor when
  switching into output mode, performs the standard-stream helper check,
  then either writes the character directly or flushes pending buffered bytes
  through `sub_00417EA5` before placing the new byte at the start of the
  buffer. A short write sets the stream error bit `0x20` and returns
  `0xFFFFFFFF`. This entry now has a readable HLE replacement.
- New tests cover invalid stream flags, the one-byte unbuffered write,
  short-write error propagation, buffered flush argument order and cursor
  reset, and the empty-buffer fast path. Callee-saved registers and cdecl
  stack cleanup are checked as part of the unbuffered case.

## Shared format-string engine and interior entries

- `sub_00415A97` is the main CRT format-string interpreter. It scans the
  format bytes, uses the character-classification tables at
  `0x0041D498` and `0x0041D4B8`, dispatches conversion classes through
  the jump table at `0x004161B8`, and emits characters or spans through
  `sub_004161D8`, `sub_0041620D`, and `sub_0041623E`. Numeric conversions
  call the existing CRT conversion helpers. This large frame-sharing routine
  remains lifted.
- `sub_00415AC3`, `sub_00415AEE`, `sub_00415B93`,
  `sub_00415CC4`, `sub_00415D02`, `sub_00415DAC`,
  `sub_00415E17`, `sub_00415E97`, `sub_00415EEA`,
  `sub_00415EF9`, `sub_00415F1D`, and `sub_00415F70` are
  interior entry addresses into that same formatter control-flow graph.
  The split C files repeat the common frame and labels, then enter at the
  selected label; they are not independent self-contained helpers. They
  therefore remain lifted as shared continuations rather than receiving
  separate speculative HLE implementations.

## Verification

The new stream-flush selftests assert the buffer layout and state transitions,
the exact low-level write arguments, the error-bit behavior after short
writes, and the function's preserved registers and cdecl return convention.
The format-string engine and its twelve interior entries remain on their
existing lifted implementation.


# Manifest continuation: entries 566–580

## Formatter continuations and epilogue

- `sub_00415F87`, `sub_00415FB2`, `sub_00415FDA`,
  `sub_00415FFF`, `sub_0041601B`, `sub_0041602B`,
  `sub_0041609E`, `sub_004160A1`, `sub_004160D2`,
  `sub_00416187`, and `sub_0041619F` are additional interior
  entries into the formatter rooted at `sub_00415A97`. They re-enter its
  established EBP frame and local conversion state; they are not standalone
  C-callable routines.
- `sub_004161B0` is the formatter's common epilogue. It loads the final
  output count from `[EBP-0x14]`, restores EDI/ESI/EBX from the current
  stack, performs `LEAVE`, and returns. It now has a compact HLE
  implementation that reproduces the saved-register restoration and final
  stack position. Its regression test seeds the formatter frame and verifies
  EAX, the three restored registers, EBP, ESP, and absence of helper calls.

## CRT stream output helpers

- `sub_004161D8` emits one character. It decrements the stream's remaining
  buffer count, stores directly when space is available, otherwise delegates
  to `sub_00415982`; it updates the shared output-count pointer or marks it
  EOF on failure.
- `sub_0041620D` emits a repeated character count by repeatedly calling
  `sub_004161D8`, stopping once the output counter becomes `0xFFFFFFFF`.
- `sub_0041623E` emits a bounded byte span, sign-extending each source byte
  before passing it through `sub_004161D8`; it stops on the shared EOF
  sentinel and returns zero after a successful span.
- These three stream-output helpers already had readable HLE replacements.
  Their existing tests cover direct buffering, flush fallback, repeated
  output, short-write termination, embedded NUL bytes, bounded-count handling,
  register preservation, and cdecl stack cleanup. This batch records their
  relationship to the formatter continuation entries and adds direct coverage
  for the formatter's shared epilogue.

## Verification

The formatter's eleven interior entries remain on the lifted shared frame.
The common epilogue is now a readable HLE replacement with an explicit frame
restoration test. The existing stream-output HLE and regression tests remain
in place for entries 578–580.


# Manifest continuation: entries 581–595

## CRT argument readers and stream lifecycle

- `sub_00416276`, `sub_00416283`, and `sub_00416293` are the
  variadic DWORD, QWORD, and WORD readers. They load from the guest cursor
  stored through the supplied pointer, advance that cursor by four, eight,
  and four bytes respectively, and return the value in EAX (with the QWORD
  high half in EDX). Their readable HLE and tests were already present.
- `sub_004162A1` checks a stream/descriptor slot against the live-handle
  table at `0x00919C60`, validates the corresponding per-slot state byte,
  consults the runtime descriptor helpers, and updates the slot state. Its
  process/descriptor side effects remain lifted.
- `sub_00416354` is the stream reset helper. For writable streams in the
  reset state it releases the buffer through `sub_00415203`, clears the
  read/write cursor fields, and masks the associated state bits. Its HLE
  and regression tests were already present.
- `sub_0041637F` closes or flushes one stream: a null input selects the
  global stream-table worker; otherwise it first flushes with
  `sub_004163BA` and conditionally closes the low-level descriptor when the
  stream's close-on-exit bit is set. The stateful wrapper remains lifted.
- `sub_004163BA` flushes pending buffered bytes through
  `sub_00417EA5`, resets the stream cursor/count, and sets the stream error
  bit on a short write. Its readable HLE and tests were already present.
- `sub_00416416` is the global stream-table wrapper. It calls
  `sub_0041641F` with the fixed mode argument `1`, then returns with
  ECX containing that popped argument. It now has a readable HLE replacement
  and a test for its forwarded argument, return value, and cdecl stack cleanup.
- `sub_0041641F` walks the live stream table at `0x00918C28`, filters
  entries by their state flags, and uses `sub_0041637F` to perform the
  requested close/flush work. Empty slots can be repopulated through the
  stream allocator. This table-wide worker remains lifted.

## Locale parsing, stream registry, and exception dispatch

- `sub_0041648C` and `sub_004164D0` are shared-frame CRT stream-open
  mode-string parsing entries. The leading byte selects the base mode
  (`a`, `r`, or `w`), and the continuation parses additional mode
  modifiers such as text/binary and update/append flags before the runtime
  open helpers are invoked. Their common cleanup entry is `sub_004165F7`.
- `sub_004165F7` restores EDI/ESI/EBX, executes the shared
  `LEAVE; RET` epilogue, and deliberately leaves the conversion result in
  EAX. It now has a readable HLE replacement with a direct frame-restoration
  test. The preceding epilogue test for `sub_004161B0` was also isolated so
  it restores the original guest registers after testing a synthetic frame.
- `sub_004165FC` scans the registered stream/handle table, reuses a
  matching entry or allocates a new stream record through `sub_00414FF2`,
  then initializes the selected record's fields. Its registry mutation and
  allocation path remain lifted.
- `sub_00416680` is the NUL-terminated string-length helper. Its HLE
  implementation counts bytes from the supplied guest address and returns
  the length in EAX.
- `sub_004166FB` validates the MSVC exception metadata signature
  `0x19930520`, distinguishes the C++ exception code
  `0xE06D7363`, and dispatches through the object's handler pointer when
  present or the fallback handler otherwise. The indirect dispatch and
  exception-state changes remain lifted.

## Verification

New HLE regression cases verify the fixed mode-one stream-table call and the
shared parser epilogue's preserved EAX, restored callee-saved registers,
caller EBP, and final stack position. The previous synthetic formatter
epilogue test now restores its original guest CPU state so later tests remain
independent.

# Manifest continuation: entries 596–610

## CRT C++ exception matching and SEH cleanup

- `sub_00416796` validates the MSVC C++ exception code and metadata, then
  walks the catchable-type and handler tables. Its shared-frame loop, nested
  handler calls, and indirect fallback dispatch remain lifted.
- `sub_00416866` and `sub_004168EF` are continuation entries inside that
  catchable-type scan. They inherit the parent frame and remain lifted.
- `sub_0041693D` performs the alternate catch/SEH path through the runtime
  region and handler helpers. Its state and stack dependencies remain lifted.
- `sub_004169E5` is the existing readable catchable-type matcher. It compares
  TypeDescriptor pointers or decorated names and applies the catch/reference
  attribute rules; the existing regression tests cover those cases.
- `sub_00416A42`, `sub_00416A74`, `sub_00416AB3`, and
  `sub_00416AC3` walk the active exception scope table using the inherited
  SEH frame and callback state. They remain lifted rather than being split
  into independent functions.
- `sub_00416AA9` is a frame-relative wrapper around
  `sub_00416AE0`. The latter checks the active exception record and can enter
  the global indirect exception callback path, so both entries remain lifted.
- `sub_00416ACE` is the scope-walk epilogue. It writes the final scope index
  to the dispatcher record, restores the prior `FS:[0]` registration,
  restores EDI/ESI/EBX and the caller frame, and returns with EAX unchanged.
  It now has a readable HLE implementation and direct regression coverage.
- `sub_00416AF6` and `sub_00416B71` coordinate catch-object construction,
  handler execution, and exception-state cleanup through several runtime
  helpers. Their shared state and handler calls remain lifted.
- `sub_00416BFE` is the common SEH cleanup tail for `sub_00416B71`.
  It restores the prior `FS:[0]` link and EDI/ESI/EBX, performs
  `LEAVE; RET`, and preserves the handler result already held in EAX.
  It now has a readable HLE implementation and a direct regression test.

## Verification

The two new epilogue tests cover FS-chain restoration, stack-frame restoration,
callee-saved register recovery, the scope-index store, preserved EAX, and
caller stack balance. Complex exception dispatch, table traversal, and
indirect callback paths remain on their lifted implementations.

# Manifest continuation: entries 611–625

## CRT exception wrapper, dispatch, and handler helpers

- `sub_00416C0D` is a frame-relative wrapper around the three-parameter
  MSVC exception-record validator at `sub_00416C7D`. It reads the
  `EXCEPTION_POINTERS` address from `[EBP-0x14]`, forwards the validation
  result in EAX, and leaves the popped pointer in ECX. It now has a readable
  HLE implementation and regression coverage.
- `sub_00416C17` is an error/cleanup continuation of the active
  catch-handler frame. It resets a local handler state, invokes the CRT
  exception-context helper, and converges on the shared SEH epilogue. It
  remains lifted because it inherits that parent frame.
- `sub_00416C2F` and `sub_00416C37` are exception-record dispatch
  continuations. They restore the active exception handler globals, verify
  the C++ exception record, and may invoke the frame predicate and registered
  callback. Their shared state and callback path remain lifted.
- `sub_00416C7D` is the existing HLE validator for the game's
  `0xE06D7363` exception record, requiring three information parameters,
  magic `0x19930520`, and a zero third parameter. The new wrapper shares its
  validation helper so both entries use the same checks.
- `sub_00416CA7` scans the catchable-type/handler metadata and dispatches
  exception handlers. The nested table traversal and indirect handler logic
  remain lifted.
- `sub_00416E4C` is the shared cleanup epilogue for the exception dispatcher.
  It marks the local handler state as handled, restores the previous
  `FS:[0]` registration, restores EDI/ESI/EBX and the caller frame, and
  preserves EAX. It now has a readable HLE implementation and a frame test.
- `sub_00416E5F` is the existing constant-success C++ exception callback.
- `sub_00416E63` and `sub_00416ECA` are alternate entries into the common
  exception-termination path at `sub_00416F4C`; that global shutdown and
  indirect-callback path remains lifted.
- `sub_00416E6B` performs handler-object processing with nested runtime
  metadata and callback helpers; it remains lifted.
- `sub_00416EC1` is a small inherited-frame predicate. It returns one when
  the byte at `[EBP+0x0C]` is nonzero and zero otherwise, without changing
  the other registers. It now has a readable HLE implementation and tests.
- `sub_00416ED2` is the existing readable MSVC RTTI PMD adjuster.
- `sub_00416F00` invokes a selected exception callback through the context
  helper and indirect call path; it remains lifted.
- `sub_00416F4C` is the shared exception-termination routine. It invokes
  the registered termination callback when present and then runs the CRT
  termination sequence; its global effects remain lifted.

## Verification

New tests exercise the frame-relative validator wrapper, the exception
dispatcher epilogue's FS-chain and stack restoration, and both outcomes of
the one-byte predicate. The larger exception-table walks, indirect handlers,
and termination paths remain on their lifted implementations.

# Manifest continuation: entries 626–640

## CRT exception termination and floating-point error reporting

- `sub_00416F89` and `sub_00416FDF` are the existing constant-success
  CRT callbacks. Their HLE implementations and callback tests were retained.
- `sub_00416F8D`, `sub_00416F90`, `sub_00416F94`, and
  `sub_00416F9D` enter successive blocks of the common CRT termination
  sequence at `sub_00416F4C`. They share one inherited SEH frame and
  terminate through the same runtime cleanup helpers.
- `sub_00416FA2` is an alternate entry into that same termination sequence.
  It invokes the registered invalid-parameter callback before continuing the
  shared CRT termination path.
- `sub_00416FE3`, `sub_00416FE6`, `sub_00416FEA`, and
  `sub_00416FF3` are further block entries into the exception-termination
  handler. They remain lifted with the shared cleanup path rather than being
  split into independent routines.
- `sub_00416FF8` is a standalone floating-point error-report wrapper.
  When the reporting toggle is clear it forwards the original six arguments
  (including the three 64-bit values) to the math-error callback. When set,
  it publishes math-error code `0x21`, updates the x87 control word, and
  leaves the input double in ST(0). It now has a readable HLE implementation
  and regression coverage for both branches.
- `sub_0041704B` initializes the floating-exception record and coordinates
  the classifier, per-operation handler, and math-error reporting helpers.
  The larger handler frame and nested calls remain lifted.
- `sub_004170E3` initializes and classifies an MSVC floating-point exception
  record, including its per-flag status fields. It remains lifted because
  it coordinates multiple nested classification paths and shared x87 state.
- `sub_00417396` maps the floating-point exception mask and input flags into
  the CRT's internal exception result, consulting the x87 status and
  classification helpers. It remains lifted as a large multi-branch routine.

## Verification

The new wrapper tests cover the forwarded nine-DWORD callback frame,
control-word update, math-error global, x87 ST(0) result, EBP restoration,
and caller stack balance. Existing tests continue to cover the constant
success callbacks and lower-level floating-point helpers.



# Manifest continuation: entries 641–655

## CRT floating-point classification, conversion, and formatter cleanup

- `sub_0041758B` is an inherited-frame continuation in the floating-exception
  cleanup path. It conditionally calls the x87 setup helper, evaluates the
  caller's saved EDI state, restores EDI/EBX and the inherited frame, and
  remains lifted with its parent.
- `sub_004175AD` is the larger CRT math-error reporting handler. It locates
  the registered handler for the requested exception, updates the x87
  control word, prepares the six-argument callback record, invokes the game's
  math-error handler, and selects the returned double. Its nested callback
  and frame logic remain lifted.
- `sub_00417635`, `sub_0041765B`, and `sub_00417680` already have readable
  HLE implementations for math-error category publication, the fixed
  27-entry handler-table lookup, and priority-ordered floating-exception
  flag mapping. Their direct regression cases cover category boundaries,
  found/missing table keys, and all flag priorities.
- `sub_004176AD` rounds the supplied double using the active x87 control
  word. Its HLE and tests cover round-to-nearest, down, up, and truncate.
- `sub_004176BF` now has a readable HLE implementation. It reproduces the
  original overlapping DWORD read used to pack the input double's sign and
  exponent with the companion integer argument, writes the temporary packed
  word, and returns the original double in ST(0). The regression test checks
  the exact EAX/ECX values, temporary stack writes, x87 result, and return
  frame.
- `sub_004176E8` classifies finite doubles, positive and negative infinity,
  and NaN encodings. The existing HLE test covers each classification.
- `sub_00417742` is the larger decimal exponent/fraction normalization
  routine. Its multi-branch bit-shift and x87 conversion logic remains
  lifted.
- `sub_004177F8` is the shared formatter epilogue. Its new HLE publishes
  the exponent through the frame's output pointer, returns the pending
  double in ST(0), restores ESI and the caller's EBP, then applies the
  original LEAVE; RET stack position. A synthetic-frame regression test
  checks each side effect.
- `sub_00417803`, `sub_00417811`, and `sub_00417820` already have HLEs for
  the modeled x87 status-word reads and masked control-word update. Their
  existing tests check the returned status, old/new control words, and
  unchanged x87 stack depth.
- `sub_00417843` initializes x87 constants and executes selected x87
  conversion/status operations according to its bit mask. Its interaction
  with the emulated x87 status and exception state remains lifted.
- `sub_00417899` is a stateful CRT stream-input byte reader. It updates
  stream flags, checks descriptor state, refills through the low-level
  reader, and advances the stream cursor; the descriptor and callback
  paths remain lifted.

## Verification

The two new HLE regression cases exercise the packed-double helper and
shared formatter epilogue, including their register, stack, guest-memory,
and x87 effects. Existing floating-point helper cases continue to cover the
already reconstructed category, handler-table, rounding, classification,
status-word, and control-word paths. The larger math-error handler,
decimal conversion, x87 setup, and stream-input routines remain lifted.


# Manifest continuation: entries 656–670

## CRT stream-input/output paths and shared epilogues

- `sub_0041796D` is the frameless failure return of the CRT stream-byte
  reader. It sets EAX to `0xFFFFFFFF`, restores ESI with `POP`, and returns.
  It now has a readable HLE and a regression test for the restored register
  and exact cdecl stack position.
- `sub_00417972` is the main stateful stream-input routine. It maps the
  descriptor to its stream record, handles mode and end-of-line flags,
  refills input through indirect CRT callbacks, and updates the stream
  cursor/status. Its descriptor and callback behavior remains lifted.
- `sub_00417A79`, `sub_00417B08`, `sub_00417B0D`, `sub_00417B22`,
  `sub_00417B25`, `sub_00417B26`, `sub_00417B34`, and `sub_00417B44`
  are interior continuations inside that stream-input routine. They share
  its EBP frame and active register state, so they remain lifted.
- `sub_00417B60` sets the EOF/error return value and falls into the common
  stream-input cleanup. It now has a readable HLE.
- `sub_00417B63` is the common stream-input epilogue: restore EDI/ESI/EBX,
  execute `LEAVE; RET`, and preserve the incoming EAX. It now has a readable
  HLE and direct frame-restoration coverage.
- `sub_00417B70` is the existing overlap-safe memory-move helper. Its HLE
  implementation and overlap regression coverage were retained unchanged.
- `sub_00417EA5` is the large stateful CRT stream-output/flush routine. It
  builds a large local conversion buffer, handles stream mode and newline
  translation, and dispatches low-level read/write callbacks. This routine
  remains lifted.
- `sub_0041804A` is the stream-output routine's EOF/error epilogue. It sets
  EAX to `0xFFFFFFFF`, restores EDI/ESI/EBX, then executes `LEAVE; RET`.
  It now has a readable HLE and direct stack/register regression coverage.

## Verification

The new epilogue tests cover the frameless ESI restore, the stream-input
error and common cleanup paths, and the stream-output error cleanup path.
They verify EAX, all restored nonvolatile registers, the caller's EBP,
the final cdecl stack pointer, and the absence of nested helper calls.
The larger descriptor-aware stream readers and output/flush state machine
remain instruction-level code.


# Manifest continuation: entries 671–685

## CRT stream callbacks, initialization, and shared return paths

- `sub_0041804D` is the stream-output routine's shared `POP EDI; POP ESI;
  POP EBX; LEAVE; RET` tail. It now uses the common checked frame-restore
  helper and preserves the parent routine's EAX result.
- `sub_00418052` is a descriptor-aware CRT stream output helper. It checks
  the stream table, routes output through the registered stream callback,
  and updates the stream status on error. Its callback and descriptor
  behavior remains lifted.
- `sub_004180EC` is the stateful buffered stream-output helper. It flushes
  pending buffer data and updates the descriptor's buffer state; it remains
  lifted together with its indirect I/O operations.
- `sub_00418237` calculates the return value from two parent-frame locals
  before transferring to the shared restore tail. The arithmetic fragment
  remains part of its parent frame.
- `sub_0041823F` is the register/frame restore tail used by the preceding
  stream helper. It now has an HLE and synthetic-frame tests.
- `sub_00418244` invokes the optional one-argument callback at `0x00918860`
  and normalizes its return to a boolean. Its HLE covers the absent-callback,
  zero-return, and nonzero-return cases, including argument/ECX cleanup.
- `sub_0041825F` and `sub_0041829B` are console/stream initialization paths
  that register a low-level callback and initialize the runtime's stream
  state. They remain lifted due to their indirect callback interfaces.
- `sub_004182D9` was already reconstructed as a lookup in the runtime's
  fixed-size stream-region table; its existing HLE and tests are retained.
- `sub_00418304` and `sub_0041862F` are larger stream-processing routines
  that manipulate descriptors, buffer pointers, and accumulated positions.
  Their state machines remain lifted.
- `sub_00418933` is the shared register/frame restore tail of the
  `sub_0041862F` path. It now has an HLE and synthetic-frame coverage.
- `sub_00418938` initializes or extends runtime stream-region records
  through indirect allocation and initialization callbacks. It remains
  lifted pending fuller descriptor and allocation coverage.
- `sub_004189E9` updates stream-region tracking state and allocation
  metadata. Its multi-branch update routine remains lifted.
- `sub_00418ADF` is the final register/frame restore tail of the preceding
  region-state routine. It now has an HLE and synthetic parent-frame tests.

## Verification

Regression coverage checks the optional callback's absent, false, and true
outcomes; callback argument forwarding; ECX cleanup; and all four shared
frame tails' EAX preservation, nonvolatile register restores, caller EBP,
and final RET stack positions. Large callback-driven stream and region
state machines remain lifted.
