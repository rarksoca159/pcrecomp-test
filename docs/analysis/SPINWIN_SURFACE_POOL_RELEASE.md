# Spin & Win — 64-record DirectDraw surface-pool release

> Reconstructed from the supplied SpinWin.exe. This is analysis documentation, not original source or Ghidra output. The manual-C module is now linked into the Android HLE runtime through a guest-ABI adapter.

## sub_0040DC80 pool scan

The function begins at 0x0040DC80 and scans the fixed record table beginning at 0x008ED050. It advances by 0x14 bytes and stops when the cursor reaches 0x008ED550, giving 64 entries.

For each entry it tests only the first DWORD at +0x00. A zero marker skips the slot; any nonzero marker calls sub_0040DC60 with the record address. The loop does not separately test the interface token at +0x10.

## sub_0040DC60 one-record release

The helper reads the interface token at record offset +0x10, invokes its COM vtable slot +0x08 (Release), then clears:
- the interface token at +0x10;
- the occupancy marker at +0x00.

The metadata DWORDs at +0x04, +0x08, and +0x0C are not cleared by this helper. It does not branch on the Release HRESULT.

This is a distinct ownership path from sub_0040CB80: the latter walks the 256 named-resource objects and releases their +0x1C and +0x34 references, whereas sub_0040DC80 scans every occupied slot in the 64-entry allocator table. The same record may already have been released through its owning resource, in which case its zeroed marker makes the pool scan skip it.

## Readable C reconstruction

spinwin_release_surface_record in manual_c/spinwin_surface_pool_release.c reproduces the one-record helper; spinwin_release_surface_pool reproduces the 64-slot scan and calls that helper for each occupied record. runtime/win32hle/spinwin_surface_pool_release_entry.c supplies the live sub_0040DC60 and sub_0040DC80 symbols and maps the callback to IDirectDrawSurface::Release through hle_call_guest. The Android target links both the adapter and the readable module. The adapter rejects unmapped guest record ranges and a missing Release shim before changing guest memory.

Build and run the strict-C11 tests:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \\
  spinwin_surface_pool_release.c test_spinwin_surface_pool_release.c \\
  -o test_spinwin_surface_pool_release
./test_spinwin_surface_pool_release
~~~

The six strict-C11 tests cover ascending slot order, marker-only eligibility, the unguarded interface-token call, clear-after-callback ordering, preservation of the three metadata words, invalid host arguments, and the one-record helper. The DirectDraw HLE self-test additionally calls the live replacement functions against real software HLE surfaces, checking stack cleanup, EAX reference counts, the first and last pool slots, and skipped unoccupied entries.


## Live HLE integration

`sub_0040DC60` and `sub_0040DC80` are supplied by `runtime/win32hle/spinwin_surface_pool_release_entry.c`. The first accepts the original guest record pointer at `[esp+4]`, invokes the registered Release shim, returns the Release count in EAX, and leaves the three metadata words untouched. The second scans exactly `0x008ED050..0x008ED550` in `0x14`-byte steps, preserving ESI and the final equal comparison flags. Both keep the original cdecl return-address cleanup. The HLE self-test creates actual software surfaces, calls both entries, and checks that the COM objects are released.
