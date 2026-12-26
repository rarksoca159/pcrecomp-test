# Spin & Win — deferred DirectDraw surface restoration

> Reconstructed from the supplied SpinWin.exe. This is analysis documentation, not original source or Ghidra output. The portable reconstruction is linked into the Android runtime through a small HLE adapter.

## sub_0040DDE0 control flow

The guest calls this pass after sub_0040DDD0 sets the restore-pending DWORD at 0x008ED550 to 0xFFFFFFFF. The restore function itself does **not** check that flag on entry. The outer frame/update coordinator owns that gate.

The pass is strictly ordered:

1. Read the surface pointer at 0x008ECF18. If nonzero, call its COM vtable entry at offset +0x6C.
2. Read the surface pointer at 0x008ECE80. If nonzero, call the same vtable entry.
3. Scan 64 records beginning at 0x008ED050, with a 0x14-byte stride. For each record, restore the interface at +0x10 only when both the first DWORD marker and the interface pointer are nonzero.
4. Clear 0x008ED550 to zero after the complete scan.

For IDirectDrawSurface, vtable offset +0x6C is Restore. The guest does not inspect the returned HRESULT: a failed restore does not stop later records from being attempted. The two global surfaces and the pool records are not deduplicated, so the same interface token can be restored more than once if it appears in multiple places.

The record-table range is [0x008ED050, 0x008ED550). Its end address is also the restore-pending DWORD. The 64 records occupy exactly 64 * 0x14 = 0x500 bytes.

## Readable C reconstruction

spinwin_restore_surfaces in manual_c/spinwin_surface_restore.c models the order above. The host-side state carries the two guest interface tokens, a pointer to the 64 contiguous records, and the pending DWORD. A callback represents the COM Restore call; it intentionally has no HRESULT return so the reconstruction cannot accidentally add guest-side failure handling.

The wrapper validates its host pointers before making any calls. This is defensive host-side behavior, not an extra check present in the guest routine. The guest's restore-pending flag does not gate the function itself; the reconstruction preserves that distinction.

Build the isolated test with strict C11:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_restore.c test_spinwin_surface_restore.c \
  -o test_spinwin_surface_restore
./test_spinwin_surface_restore
```

The five strict-C11 tests cover call order, both record eligibility fields, an ungated direct invocation, duplicate interface tokens, the unconditional full scan/flag clear, and host-side invalid arguments. The live adapter in runtime/win32hle/spinwin_surface_restore_entry.c maps the two global tokens and the 64-record guest table, dispatches IDirectDrawSurface::Restore through HLE, writes back the cleared pending DWORD, preserves the callee-saved guest registers, and reproduces the final loop-comparison flags. The DirectDraw bridge selftest exercises this adapter with real software surfaces; the standalone tests remain the precise order/eligibility oracle.

See Named resources and DirectDraw surface lifetime (SPINWIN_RESOURCE_OBJECTS.md) for the relationship between the 256-entry resource registry and the independent 64-record pool.
