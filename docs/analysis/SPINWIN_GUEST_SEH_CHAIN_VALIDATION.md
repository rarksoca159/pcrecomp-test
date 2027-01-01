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
or transfer to a target IP. Consequently `k_RtlUnwind` remains a stub and
`k_RaiseException` remains unsupported. The synthetic test does not run
Spin & Win's actual handler functions.

The next step is to build the handler-call ABI and dispatcher-context state
from the byte-level handler behavior already recorded in
`SPINWIN_GUEST_SEH.md`, then test the first real unwind path before enabling
the import.
