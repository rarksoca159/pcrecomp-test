# Spin & Win — guest x86 SEH map

## Scope and binary identity

This note records the exception-chain structures used by the supplied PE32 image and the current portable host boundary. It does not claim that guest Windows SEH is implemented.

Binary checked directly:
- File: SpinWin.exe
- Size: 159,744 bytes
- SHA-256: 67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2
- PE32/i386, image base 0x00400000

Disassembly ranges checked include 0x004147DE–0x00414B90, 0x004166FB–0x00416A42, and 0x00416F00–0x00416F49.

## Per-thread TIB

The host creates a guest TIB in runtime/win32hle/host_lite.c:make_tib. For each guest thread it allocates a 4 KiB block and initializes:

| Offset | Meaning | Initial value |
|---:|---|---|
| FS:[0x00] | ExceptionList | 0xFFFFFFFF (end of chain) |
| FS:[0x04] | StackBase | guest stack high address |
| FS:[0x08] | StackLimit | guest stack low address |
| FS:[0x18] | Self | TIB guest VA |

Lifted code accesses this memory as MEM32(g_fs_base + offset). The guest chain is separate from the host operating system's own thread-local SEH chain.

## Registration records found in the executable

The common x86 registration prefix is two DWORDs:

| Offset | Meaning |
|---:|---|
| +0x00 | Next registration record |
| +0x04 | Handler address |

The records below contain additional frame-specific state after that prefix. Those extra words must not be interpreted as part of a generic two-field record.

### Translator frame: 0x004148A5

The routine allocates a local record at EBP-0x14:

- [EBP-0x14] receives the previous FS:[0] head.
- [EBP-0x10] receives handler address 0x004148F9.
- It publishes EBP-0x14 to FS:[0].
- It calls 0x00416F00 with the translator inputs, then restores the saved chain head on its normal return.

The handler at 0x004148F9 reshapes its incoming exception arguments and calls 0x004166FB. The frame is therefore coupled to the CRT/C++ exception dispatcher, not merely a pass-through filter.

### C++ exception frame: 0x0041491E

This routine uses a larger frame with a registration prefix at EBP-0x28:

- [EBP-0x28] stores the previous FS:[0] head.
- [EBP-0x24] stores handler address 0x004149D2.
- Additional words capture a cleanup target, saved ESP/EBP, function-local state, and callback inputs.
- The frame is published to FS:[0] before invoking the callback pointer stored at 0x00918854.

Handler 0x004149D2 checks the exception flags and calls 0x004166FB. When its local filter accepts an exception, it calls 0x00414820, which in turn calls the RtlUnwind import thunk at 0x0041C440. The handler then restores ESP/EBP from its frame and jumps to a saved continuation. This is a non-local transfer, not an ordinary returning callback.

### Scoped filter frame: 0x00414B06

This function pushes a registration record and publishes its address in FS:[0]. The record starts at the new ESP:

| Offset from record | Value |
|---:|---|
| +0x00 | previous exception-chain head |
| +0x04 | handler 0x00414AE4 |
| +0x08 | state sentinel -2 |
| +0x0C | frame/scope state supplied by the caller |

The body reads a scope table containing three-DWORD entries, changes the active scope state as it advances, and invokes filter/handler functions indirectly. The handler at 0x00414AE4 returns 1 when the exception flags do not have bits 0x2 or 0x4; when either bit is set it writes the establisher-frame value through the supplied dispatcher pointer and returns 3. These are distinct exception dispositions and are part of the compiler-generated unwind protocol.

## CRT and C++ dispatcher path

### sub_004166FB

This frame handler validates the C++ exception-registration signature 0x19930520. It examines EXCEPTION_RECORD.ExceptionFlags:

- With unwind-related flags (flags & 0x66), it may call sub_00416A42 to process the registered unwind/destructor state.
- For a C++ exception (ExceptionCode == 0xE06D7363) with matching throw metadata, it obtains a language-handler function from the throw-info block and calls it.
- Otherwise it falls through to the catch-table search beginning at sub_00416796.

The language-handler call receives the exception record, establisher frame, context record, dispatcher context, and the C++ registration metadata/state. The handler's return disposition is propagated back to the exception walker.

### sub_00416796 and sub_00416A42

sub_00416796 searches C++ catchable-type metadata and applies the executable's type/PMD matching and handler-selection logic. sub_00416A42 is the associated unwind path; it walks the registered cleanup state and invokes destructor funclets before restoring the parent frame.

### sub_00416F00

This is a dynamic callback wrapper used by the translator/C++ path. It invokes the supplied guest callback and records the active callback/unwind metadata through sub_00414B91 / sub_00414B9A, which write the shared state at 0x00424CF0. That state is later consulted by the executable's cleanup path; it is not a Windows exception record.

## Non-local transfer evidence

- sub_004147DE removes the current FS:[0] record, restores ESP from a frame-relative saved slot, restores EBP from its associated frame state, and tail-jumps to the supplied target address.
- sub_00414820 calls the RtlUnwind import through thunk 0x0041C440. The thunk itself is a six-byte indirect jump through IAT slot 0x0041D10C.
- sub_004149D2 can continue by restoring a saved ESP/EBP and jumping through a saved target pointer. The intended landing address is therefore part of that exception frame's live state.
- The scope-table path at sub_00414B06 instead walks three-DWORD scope entries, updates the current state, and invokes the selected filter/handler callback. It must be processed according to its handler dispositions; it is not itself the same saved-target jump.
- sub_00416A42 has its own temporary registration frame and iterates the active unwind state through the cleanup table. For each populated cleanup slot it calls sub_00416F00 with unwind flags 0x103, then writes the updated state back before restoring its prior FS:[0] head.

These instructions establish why a first-pass “walk the list and call each handler” implementation is not sufficient: the unwind phase must run cleanup handlers and then resume the guest at the selected target frame/IP.

## Current host limitation

The portable runtime currently has these behaviors:

- make_tib creates a per-thread guest TIB with an empty exception chain.
- hle_call_guest saves the guest register file, invokes one guest function, then restores the saved register file on ordinary return.
- k_RaiseException in kernel32_crt.c reports the exception and terminates the host process.
- k_RtlUnwind is a stack-pop stub; it does not traverse the guest chain or invoke unwind handlers.

The register save/restore in hle_call_guest is the architectural boundary: a guest unwind cannot simply set ESP/EBP and return from the callback, because the outer hle_call_guest restores its saved registers. A correct solution needs an explicit non-local guest-transfer mechanism that escapes the hle_call_guest nesting to the active guest execution boundary, carrying at least the target EIP, ESP, EBP, EAX/return value, and resulting FS:[0] head.

## Safe implementation sequence

1. Add a guest-transfer result/escape boundary to the host call loop. Ordinary guest calls must retain their current save/restore behavior; only an explicit unwind transfer may bypass it.
2. Build and validate guest EXCEPTION_RECORD, x86 CONTEXT, and dispatcher arguments inside guest memory. Bound all record pointers by the guest stack or mapped image ranges, detect cycles, and reject non-monotonic/corrupt Next links.
3. Implement first-pass search with the documented dispositions: ExceptionContinueExecution (0), ExceptionContinueSearch (1), ExceptionNestedException (2), and ExceptionCollidedUnwind (3).
4. Implement RtlUnwind as a second pass: invoke termination handlers from the current head up to (but not past) the target frame, set unwind flags, update FS:[0], then transfer to the recorded guest target IP/stack.
5. Test ordinary search, continue-execution, no-handler search, invalid/cyclic chains, nested exceptions, termination handlers, collided unwind, and the exact landing registers/stack.

Until that host transfer primitive exists, the RaiseException and RtlUnwind stubs remain intentionally unimplemented; replacing them with ordinary callbacks would create misleading but incorrect behavior.


## RtlUnwind call-site audit and collided-unwind requirements

A fresh byte-level reference scan of the supplied image found exactly two direct
calls to the IAT thunk at `0x0041C440`:

| Caller | TargetFrame argument | TargetIp argument | ExceptionRecord | ReturnValue |
|---|---|---|---|---:|
| `sub_00414820`, call at `0x00414843` | `[EBP+8]` | `0x00414848` (the instruction after the call) | `[EBP+0x0C]` | 0 |
| `sub_00414AC4`, call at `0x00414AD7` | `[EBP+8]` | `0x00414ADC` (the instruction after the call) | NULL | 0 |

The arguments reaching those wrappers are also pinned down by their callers:

- At `0x00414A2E`, `sub_004149D2` pushes its second argument (the exception
  record) and then its first argument (the establisher/registration-frame
  pointer) into `sub_00414820`. Thus the latter's `[EBP+8]` is the target
  registration frame, and its `[EBP+0x0C]` is the exception record.
- The other caller of `sub_00414820` is at `0x00416B27` in the C++ dispatch
  path. It likewise passes the exception record separately, selecting the
  target frame from its handler-frame argument or the explicit context value
  at `[EBP+0x2C]`.
- At `0x00419726`, `sub_004196CC` passes EBX to `sub_00414AC4`. EBX is the
  establisher/registration-frame address for the cleanup frame installed by
  `sub_00416A42` (and by the related setup at `0x00416E6B`).

Both callers pass an explicit post-call continuation as TargetIp. This is
important evidence for modelling the guest instruction continuation, but it
does **not** make RtlUnwind an ordinary returning API: its job is still to
process the intervening guest registration records and arrange the requested
target-frame continuation. The Microsoft API contract describes TargetFrame
as the call frame being targeted and TargetIp as the continuation address;
when TargetFrame is NULL it is an exit unwind
([Microsoft Learn: RtlUnwind](https://learn.microsoft.com/en-us/windows/win32/api/winnt/nf-winnt-rtlunwind)).

The first wrapper's TargetIp must be kept distinct from the outer
exception frame's actual cleanup continuation. Byte-level tracing of
`sub_0041491E` shows that it stores:

| Registration-record offset | Saved value |
|---:|---|
| `+0x18` | `0x004149A4`, the cleanup continuation |
| `+0x1C` | saved guest ESP |
| `+0x20` | saved guest EBP |
| `+0x24` | completion/dispatch flag, initially zero |

Handler `sub_004149D2` calls `sub_00414820`; that wrapper's RtlUnwind
TargetIp `0x00414848` is only the instruction after the import call inside
the wrapper. After the wrapper returns, the handler reads the establisher
record again, restores ESP from `+0x1C`, restores EBP from `+0x20`, and
jumps through `+0x18` to `0x004149A4`. Thus the two continuation addresses
serve different purposes: `0x00414848` resumes the RtlUnwind wrapper, while
`0x004149A4` is the handler's selected guest cleanup continuation. An
implementation that resumes directly at TargetIp and omits the handler's
saved-frame jump would skip the cleanup funclet.

The second call is nested inside handler `0x004196CC`. The setup at
`sub_00416A42` (and a second instance at `0x00416E6B`) pushes the following
words before publishing FS:[0]:

| Address relative to its EBP | Value |
|---:|---|
| EBP-0x04 | initial state `-1` |
| EBP-0x08 | scope/unwind table pointer |
| EBP-0x0C | handler `0x004196CC` |
| EBP-0x10 | previous FS:[0] head; this is the registration-record address |

The handler receives that registration-record address as its establisher
frame. Its use of `[EstablisherFrame+8]` and
`[EstablisherFrame+0x0C]` matches the scope-table pointer and state stored
above. It passes that same establisher-frame value to `sub_00414AC4`, so the
second RtlUnwind call targets the record associated with the active cleanup
frame rather than an arbitrary EBP value.

The unwind disposition path is observable in the binary: handler
`0x00414AE4` returns disposition 1 when neither
`EXCEPTION_UNWINDING` nor `EXCEPTION_EXIT_UNWIND` is set; when either is
set, it writes the establisher frame through the dispatcher-context pointer
and returns disposition 3 (`ExceptionCollidedUnwind`). A correct unwind
walker therefore cannot treat every handler return as ContinueSearch or
simply set FS:[0] to TargetFrame. It must honor the dispatcher-context frame
selected by a collided unwind.

The scope dispatcher `sub_00414B06` has a separate, byte-verified
three-DWORD scope-table contract. It receives a pointer to the establisher
record plus a target state. The record fields used by this routine are
`+0x08 = ScopeTable` and `+0x0C = current state`; each table entry is:

| Entry offset | Meaning |
|---:|---|
| `+0x00` | next state to publish before leaving the current scope |
| `+0x04` | filter pointer; nonzero entries are not run as termination funclets here |
| `+0x08` | termination/cleanup funclet pointer |

The routine installs a temporary registration record for handler
`0x00414AE4`, with state sentinel `-2` and the caller's scope-state pointer.
For each state before the requested target, it updates both the temporary
record's state and the establisher record's state to the entry's next state.
When the entry has no filter pointer and has a cleanup funclet, it calls
`sub_00414B9A` with callback flags `0x101`, then invokes the funclet with
EBP set to `EstablisherFrame+0x10`. It stops at state `-1` or the requested
target state, then restores the previous FS:[0] head.

In the unwind branch, `sub_004196CC` sets EBP to
`EstablisherFrame+0x10` and calls `sub_00414B06(EstablisherFrame, -1)`
before returning ContinueSearch. This is why the NULL-ExceptionRecord
RtlUnwind call cannot be modelled as only unlinking the registration record:
the scope-state cleanup loop is part of the target frame's unwind behavior.

For the x86 registration-chain algorithm, the ReactOS IA-32 implementation
is a useful independently readable reference: it creates STATUS_UNWIND when
the caller supplies no EXCEPTION_RECORD, sets EXCEPTION_UNWINDING (and
EXCEPTION_EXIT_UNWIND for a NULL target), invokes handlers for records before
the target, handles ExceptionCollidedUnwind via the registration pointer in
the dispatcher context, and stops when the target registration record is
reached. See
[ReactOS i386 except.c](https://doxygen.reactos.org/da/d4d/sdk_2lib_2rtl_2i386_2except_8c_source.html).
This reference informs the implementation plan; it is not evidence that the
portable host already implements those semantics.

## Portable guest continuation support

The portable Android host now implements the generic landing-pad and
non-local-transfer primitive in `runtime/win32hle/host_lite.c`:

- A per-thread linked list records active `recomp_ehframe_t` landing pads.
  `recomp_eh_push` captures the current guest machine-lock nesting depth in
  the frame, and `recomp_eh_pop` removes a normally returning frame.
- `recomp_eh_owner(esp)` selects the active landing pad whose saved guest
  entry stack is above the supplied guest ESP.
- `recomp_eh_resume(frame, resume)` validates that the target is active,
  drops newer EH-frame records, stores the guest continuation, restores
  `g_cur_func`, resets the thread's machine nesting to the target frame's
  captured depth, and then `longjmp`s into that lifted function's
  `RECOMP_EH_ENTER` landing pad.
- `recomp_ehframe_t` now carries a volatile continuation address and the
  captured host-call depth. Ordinary `hle_call_guest` returns still restore
  their complete register snapshot; only the explicit `recomp_eh_resume`
  path bypasses the nested wrappers.

The new `runtime/win32hle/guest_transfer_selftest.c` drives an outer
guest function, a target function with an EH landing pad, an intermediate
bridge function, and a leaf function. The target frame is entered at machine
depth two; the leaf requests a non-local resume from a deeper nested call
stack. The test verifies that execution reaches the requested label,
EAX/EBP/ESP and `g_cur_func` have the target values, the bridge EH frame is
discarded, machine depth returns to two at the target, and the outer guest call
eventually releases the machine at depth zero with no EH frames left. The
expanded regression passed in CI run
[53134456490](https://github.com/rarksoca159/pcrecomp-test/actions/runs/53134456490);
the full workflow completed successfully, including the existing DirectDraw,
runtime-helper, window, resource, pixel, planar, ByteRun, and strict-C11 blit
tests.

This is the host-side escape primitive only. The test uses synthetic lifted
functions and explicitly requests the transfer; it does not execute Spin &
Win exception handlers or interpret a Windows `EXCEPTION_RECORD`. It remains
separate from the guest registration-chain walker: the bounded second-pass
`RtlUnwind` path described later does not yet use this landing-pad primitive.

## Generated-code continuation audit

The shared lift header contains the optional `RECOMP_EH_ENTER` /
`RECOMP_EH_LEAVE` landing-pad mechanism used by
`runtime/native32/eh32.c`, and `tools/lift/generate.py` can emit those
macros when per-function `eh_resume` points are supplied. However, an
explicit audit of all 22 generated Spin & Win split C files
(`recomp_0000_part00.c` through `recomp_0000_part21.c`) found:

- zero `RECOMP_EH_ENTER()` occurrences;
- zero `RECOMP_EH_LEAVE()` occurrences; and
- no references to `recomp_eh_push`, `recomp_eh_owner`, or
  `recomp_eh_resume`.

Consequently, the generated Spin & Win code currently has no per-function
setjmp landing pads to receive a non-local transfer. The new host primitive is
now available and tested independently, but the `native32/eh32.c`
implementation is still not a drop-in implementation for this Android/
host_lite target: the portable host needs its own guest registration-chain
dispatcher, and the Spin & Win generated functions still need the landing pads
and continuation labels appropriate to their exception paths. The synthetic
self-test does not resolve either of those guest-specific tasks.

The remaining implementation work is now focused on:

1. Implement first-pass `RaiseException` search for the observed floating-point
   translation caller at `0x004170E3`, including a bounded x86
   `EXCEPTION_RECORD` with its single `EXCEPTION_INFORMATION[0]` pointer,
   invoking the registered language handlers with the correct disposition
   rules, and safely reporting unhandled exceptions.
2. Add/generate landing pads for actual Spin & Win catch continuations where
   the byte-level handler path requires a non-local transfer. The generic
   host-side setjmp primitive has not yet been emitted in the generated parts.
3. Expand the bounded second-pass path beyond the specific handlers and
   same-frame collided-unwind case currently covered; investigate redirected
   collided frames and any cleanup handler families not yet mapped.
4. Restore the full guest x86 CONTEXT/EFLAGS/FPU state with the fidelity
   required by the actual exception paths.

The `RtlUnwind` import is now enabled for the tested second-pass subset. The
`RaiseException` import remains a terminating stub until first-pass search
and handler integration are verified.


## Current implementation status — 2027-01-01

The bounded second-pass handler runner described above is now connected to
the Kernel32 `RtlUnwind` shim through
`hle_guest_seh_rtl_unwind`. The shim reads the four x86 stdcall arguments,
walks and invokes the intervening guest registration handlers, publishes the
requested ReturnValue, and returns into the two observed wrapper continuations
(`0x00414848` and `0x00414ADC`). Those wrappers remain responsible for their
own saved-frame restoration and the outer handler's cleanup continuation.

CI integration now drives the actual `RtlUnwind` shim body through
`hle_call_guest`, with real Spin & Win handler code:
`0x00414AE4`, `0x004149D2`, `0x004196CC`, and generated
`0x00414B06`. It tests both a caller-supplied exception record and the NULL
TargetFrame exit-unwind path. The build/test run is recorded in the project
GitHub Actions history.

This does **not** enable `RaiseException` or first-pass exception search,
continue-execution, catch selection/landing-pad transfer, arbitrary
redirected collided unwind, nested exception dispatch, full context/FPU
restoration, or every possible guest handler. The connected import is a
bounded implementation of the two byte-verified second-pass paths, not a
complete Windows SEH implementation.


## Current status update — 2027-01-01 (wrapper integration)

The Kernel32 `RtlUnwind` shim now runs the bounded guest second-pass handler
walk and is tested through both actual generated wrappers:

- `sub_00414820` uses TargetIp `0x00414848`, clears the unwind bit in the
  caller-owned ExceptionRecord, reconnects the saved outer registration, and
  returns the selected TargetFrame in EAX.
- `sub_00414AC4` uses TargetIp `0x00414ADC`; the generated IAT thunk
  `sub_0041C440` routes to the same bounded shim.
- The actual `sub_004196CC` C++ handler is exercised in its accepted-scope
  filter branch with a synthetic positive filter result. That branch makes
  nested `RtlUnwind` to its own registration, then runs generated
  `sub_00414B06` and the selected cleanup funclet.

The test does not call the binary's real first-pass dispatcher. The
`RaiseException` call site at `0x004172F8` is in the floating-point
translation path (`sub_004170E3`); it supplies one exception-information
parameter pointing at the CRT floating-point record. The import remains
unsupported until that first-pass search path is implemented.

The complete CI workflow passed in run
[53146285545](https://github.com/rarksoca159/pcrecomp-test/actions/runs/53146285545),
commit [`23b90f8`](https://github.com/rarksoca159/pcrecomp-test/commit/23b90f8f33eaa19ee1b58ef355b3a1934f4ab26a).
