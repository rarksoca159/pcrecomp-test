# Spin & Win — guest SEH chain validation

## Binary and source baseline

The source image remains the supplied `SpinWin.exe`: 159,744 bytes,
SHA-256 `67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2`.
It is a PE32/i386 executable with image base `0x00400000`. The identity was
rechecked before this change.

## What this change adds

`runtime/win32hle/guest_seh.c` implements
`hle_guest_seh_validate_chain(target_frame, info)`. It reads the guest TIB
through `g_fs_base`, checks the TIB and complete stack range with
`hle_vm_accessible`, then validates the registration chain headed by
FS:[0] before any handler is invoked.

For every non-sentinel record it verifies:
- the record is DWORD-aligned and the full two-DWORD prefix lies on the active
  guest stack and in a live guest-memory reservation;
- `Next` is either `0xFFFFFFFF` or another valid stack record;
- each non-sentinel `Next` is at least eight bytes above the current record.

That increasing-address rule matches the x86 stack layout: the active
registration at the head is in a deeper (lower-address) frame, and its
predecessor is in an older (higher-address) frame. It also rejects cycles,
backward links, and overlapping records without allocating a host-side array.
The walk is bounded by the stack span.

A nonzero target must be a valid in-stack record and must occur exactly in the
chain. Passing target zero validates the whole chain for an exit unwind.
On success, the optional result reports the head, tail, record count, stack
bounds, and the record immediately preceding the selected target.

## Regression coverage

`runtime/win32hle/guest_seh_selftest.c` builds synthetic records inside the
actual guest stack and checks a valid two-record chain, a located target,
whole-chain/exit validation, a target absent from the chain, unaligned head
and target values, a backward/cyclic link, an out-of-range Next pointer, an
out-of-range head, and an empty chain. The test also verifies that the
ordinary `hle_call_guest` return path and machine-depth accounting remain
intact.

The test is wired into the existing GitHub Actions workflow and the Android
CMake source list includes `guest_seh.c`.

## Explicit non-claims

This is only a chain-shape and memory-bounds validator. It does not call guest
exception handlers, construct an `EXCEPTION_RECORD` or x86 `CONTEXT`, perform
first-pass search, execute termination handlers, implement collided unwind,
or transfer to a target IP. `k_RtlUnwind` was previously a stub; the bounded second-pass implementation
is documented below. `k_RaiseException` remains unsupported. The synthetic test does not run
Spin & Win's actual handler functions.

The next step is to build the handler-call ABI and dispatcher-context state
from the byte-level handler behavior already recorded in
`SPINWIN_GUEST_SEH.md`, then test the first real unwind path before enabling
the import.


## Bounded unwind-handler runner prototype

A second stage now exercises the handler-call ABI without yet connecting it
to the `RtlUnwind` import. The new
`hle_guest_seh_run_unwind_handlers` validates the active chain, builds a
guest-memory x86 `EXCEPTION_RECORD` when the API-style caller passes NULL,
constructs the integer/control portion of a 32-bit `CONTEXT`, and invokes
each registered handler above (but not including) the selected target frame.

The fourth callback argument is a guest-memory DWORD used as the dispatch
output slot. This is compatible with the actual game's `0x00414AE4` callback,
which writes its establisher frame there when it returns disposition 3.
ContinueSearch (1) advances to the next registration. The first collided
unwind subset accepts disposition 3 only when the callback returns the same
establisher frame; a different redirected frame is rejected. Unexpected
dispositions and handler-side changes to FS:[0] also fail closed.

Regression tests use synthetic guest callbacks and cover a normal targeted
unwind with both dispositions, the exact target being preserved, a synthesized
`STATUS_UNWIND` exit record with flags `0x6`, context-register values,
and rejected collided-frame redirection. The CI step runs as part of the
existing guest SEH selftest.

This stage is intentionally a handler-walk prototype, not the Windows API:
it does not perform the final target-IP transfer or restore the target frame's
full register/stack state. Nested `RtlUnwind` from inside a callback is not
yet supported by the first-pass implementation. The import is now enabled for the tested second-pass cases after the real
handler and local-cleanup integration tests documented below. First-pass
catch/search and nested-exception paths remain unsupported. `k_RaiseException`
also remains unsupported.


## Exception-record bounds hardening

Before dispatch, a caller-supplied x86 `EXCEPTION_RECORD` must expose the
fixed 20-byte header, declare no more than the architectural 15
`ExceptionInformation` DWORDs, and have the entire declared record inside a
live guest-memory reservation. A malformed parameter count is rejected
before the first handler is called. If a callback changes FS:[0] during this
non-nested prototype, the prior active head is restored before returning the
unsupported-chain-change status.

The context builder now derives EFLAGS from the published lazy arithmetic
tuple; DF is still assumed clear, and the debug/floating-save portions are
zeroed. These fields are not fully faithful to native x86 state.


## Integration test with the real game callback

`runtime/win32hle/guest_seh_spinwin_selftest.c` adds a host-lite integration
test whose dispatch table maps the game's actual manual function
`sub_00414AE4` at `0x00414AE4`. The guest sets up two in-stack registration
records, places the real filter/unwind callback in the first, and uses the
second as TargetFrame. The test simulates the RtlUnwind stdcall entry stack
and invokes `hle_guest_seh_run_unwind_handlers`.

The first record is dispatched through `hle_call_guest` into the actual
`0x00414AE4` C implementation, not a synthetic replacement. It sees the
synthesized `STATUS_UNWIND` flags, writes the establisher frame through the
guest-memory dispatcher slot, returns disposition 3, and the runner accepts
the same-frame collided-unwind case. Assertions verify exactly one callback,
preservation of the selected target registration, ReturnValue in EAX, and
restoration of the enclosing machine-lock depth. The second record's handler
is not invoked because it is the selected target.

This integration stage covers the second-pass path only. At the time of this
older test, the import was still a stub; the shim and real-wrapper integration
added later are documented in the sections below. It does not establish
first-pass search, catch transfer, redirected collided unwind, or full target
context restoration.


The real-callback integration test also exercises a NULL-target exit unwind
through two actual `0x00414AE4` registrations. Both callbacks see the
`EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND` flags (`0x6`), return
disposition 3, publish their own establisher frame, and the walker advances
to the end marker. The test verifies two real calls, FS:[0] reset to
`0xFFFFFFFF`, the requested EAX value, and unchanged outer machine depth.


## Integration test with the real C++ SEH handler

The same integration executable now links the generated split source that
contains `sub_004149D2` and adds that actual lifted function to the guest
dispatch table. A targeted unwind chain places the real C++ handler first,
the real `0x00414AE4` filter second, and a third registration as TargetFrame.

With the synthesized `EXCEPTION_UNWINDING` flag, the game's C++ handler takes
its unwind disposition path: it writes 1 to the establisher record's
`+0x24` completion field and returns ContinueSearch (1). The walker then
invokes the actual `0x00414AE4` callback, which reports same-frame
ExceptionCollidedUnwind (3); the selected target remains installed. Link-time
guard functions deliberately abort if the non-unwind C++ search path or the
nested RtlUnwind thunk is entered, so this test specifically proves the
unwind branch does not take either path.

The existing real-filter exit-unwind test remains and still invokes
`0x00414AE4` twice under flags `0x6`. Together, the tests exercise both
real game handlers on the targeted second-pass path and the real collided
filter on a NULL-target exit unwind. This does not implement the nested
RtlUnwind path taken when `sub_004149D2` accepts a first-pass exception.


## Real C++ scope cleanup integration

The guest SEH integration test now also calls the actual manual
`sub_004196CC` C++ frame handler with an unwind record. Its unwind branch
calls the generated `sub_00414B06` local-unwind routine using the C++ frame's
scope-table pointer and current-state field. The test supplies one real-format
three-DWORD scope entry: next state `-1`, null filter, and an instrumented
cleanup funclet address. The generated routine updates the C++ frame state,
calls `sub_00414B9A` to publish cleanup metadata, then dispatches the
cleanup funclet.

Assertions verify that the actual C++ handler runs once, the scope state is
changed to `-1`, the cleanup funclet runs once with EBP equal to
`EstablisherFrame+0x10`, FS:[0] advances to the selected target, ReturnValue
survives, and the host machine-lock nesting remains balanced. This exercises
the real scope-table unwind order rather than testing only the language
handler's disposition.

This section tests the C++ handler's second-pass unwind branch. Its
first-pass accepted-filter branch and the nested `RtlUnwind` it issues are
covered by the additional wrapper integration test below. This does not
amount to a general first-pass search dispatcher or catch/landing continuation
transfer.


## CONTEXT.EFlags fidelity

The unwind context now derives EFLAGS from the runtime's published lazy
arithmetic tuple (`g_flag_k`, `g_flag_a`, `g_flag_b`, `g_flag_cf`)
through `recomp_eflags`, rather than always forcing `0x202`. The current
emulator does not retain a separate direction-flag value, so DF is explicitly
supplied as clear; this is still a limitation of the reconstructed processor
state. The synthetic handler test sets a known equal-CMP state and verifies
that handlers see EFLAGS `0x246` (fixed x86 bits plus ZF and PF).

The same-frame collided-unwind handling is based on the x86 registration-chain
algorithm: the handler-provided `DispatcherContext.RegistrationPointer`
becomes the current registration, then the unwind loop advances to that
record's `Next`. The runtime accepts the game's verified same-establisher
case and fails closed on changed pointers until a redirected frame has its
own binary-backed test. Reference implementation: ReactOS IA-32
[`RtlUnwind`](https://doxygen.reactos.org/da/d4d/sdk_2lib_2rtl_2i386_2except_8c_source.html),
especially the `ExceptionCollidedUnwind` case and subsequent registration
advance. This is an implementation cross-check, not a claim that ReactOS is
the official Windows source.


## RtlUnwind shim integration

The bounded second-pass runner is now wired to the Kernel32 `RtlUnwind`
import. `k_RtlUnwind` delegates to `hle_guest_seh_rtl_unwind`, which reads
the four stdcall arguments directly from the guest stack, invokes the tested
handler walker, fails closed with the precise validation/dispatch error on
unsupported cases, and returns `ReturnValue` while popping all four
arguments.

This matches the two byte-verified Spin & Win call wrappers:
`sub_00414820` passes TargetIp `0x00414848`, and
`sub_00414AC4` passes TargetIp `0x00414ADC`. The import returns to each
wrapper's instruction after the call; the wrapper then performs its own
exception-flag adjustment, saved-register restoration, and cleanup. The
implementation does not jump directly to either TargetIp.

The integration executable now calls the shim body through
`hle_call_guest` using the x86 stdcall stack layout. It covers a caller-owned
exception record, the actual `0x00414AE4` filter, the actual `0x004149D2`
C++ handler, the actual `0x004196CC` scope-cleanup handler and generated
`0x00414B06` local-unwind routine, as well as a NULL-TargetFrame exit unwind.
The tests use the two actual post-call TargetIp values and assert the returned
EAX value, the final FS:[0] head, scope cleanup, and balanced machine-lock
nesting.

This enables the tested Spin & Win **second-pass unwind subset**. It is not a
general Windows exception runtime: first-pass RaiseException/search/catch,
continue-execution, nested exceptions, redirected collided unwind, full
CONTEXT restoration, and arbitrary untested registrations remain unsupported.
The `RaiseException` import is still a terminating stub.


## Real RtlUnwind wrapper and nested-call integration

The integration test now invokes the generated `sub_00414820` wrapper rather
than only calling the host shim body. The wrapper pushes the binary's actual
TargetIp (`0x00414848`), dispatches through the generated `0x0041C440` IAT
thunk, and resumes at the real post-call continuation. The byte-level
continuation then clears `EXCEPTION_UNWINDING` in the caller-owned
`EXCEPTION_RECORD`, reconnects the saved outer registration to the selected
TargetFrame, and reinstalls that outer registration as FS:[0]. The wrapper's
EAX result is the selected target-frame pointer, because the continuation
reloads FS:[0] into EAX after its record update.

The fixture's `sub_0041C440` thunk now routes to the same bounded
`hle_guest_seh_rtl_unwind` implementation used by the Kernel32 import. This
also enables a direct test of `sub_00414AC4` at the other observed call site:
TargetIp `0x00414ADC`.

A second test drives the real `sub_004196CC` handler with a synthetic scope
table whose filter callback accepts. This exercises the handler's accepted
filter branch and its nested `sub_00414AC4` call to RtlUnwind, followed by
`sub_00414B06` local-unwind and the selected cleanup funclet. It verifies
that the scope state reaches `-1`, the cleanup funclet runs with EBP equal to
EstablisherFrame+0x10, FS:[0] remains at the C++ frame, and machine lock
nesting is balanced. The filter callback in this test is a small synthetic
positive-return fixture; the top-level `RaiseException` search loop is not
being exercised.

The generated wrapper/real-handler integration is covered by CI run
[53146285545](https://github.com/rarksoca159/pcrecomp-test/actions/runs/53146285545)
at commit
[`23b90f8`](https://github.com/rarksoca159/pcrecomp-test/commit/23b90f8f33eaa19ee1b58ef355b3a1934f4ab26a).
All 37 workflow steps passed.

## Current boundary

`RtlUnwind` is no longer a stub: the Kernel32 shim enables the verified
second-pass handler-walk subset described above. It fails closed on unknown
handlers, unsupported dispositions, redirected collided-unwind frames, and
malformed registration/exception-record memory. It is not a complete Windows
unwind implementation.

`RaiseException` remains unsupported. First-pass registration search,
catch selection, continue-execution, arbitrary nested exceptions, catch
landing-pad transfer, complete x86 CONTEXT/FPU restoration, and all
unmapped/unknown handler families remain open work. The separate guest
setjmp/longjmp landing-pad primitive has only been tested synthetically and
is not yet emitted in the generated Spin & Win split C files.
