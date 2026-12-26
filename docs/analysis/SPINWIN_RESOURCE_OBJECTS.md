# Spin & Win — named resources and DirectDraw surface lifetime

> Manual reconstruction from SpinWin.exe. This is analysis documentation, not original source or Ghidra output. The companion C modules are isolated, host-testable reconstructions of selected resource lifecycle paths; they are not a complete replacement for the original resource system.

## 1. Two distinct tables

The executable uses two separate structures that must not be conflated.

### Named-resource registry: 256 pointers

The registry begins at `0x008EC77C` and the loops stop at `0x008ECB7C), incrementing by four bytes. This gives exactly 256 pointer slots.

- `sub_0040C3B0` scans the table and compares the string pointer at object offset `+0x00` with a requested name. A match returns the existing object.
- `sub_0040C510` rejects null/empty names, reuses a matching object when found, or allocates a new `0x48)-byte object in the first empty registry slot. It duplicates the name into offset `+0x00` and stores its pixel-conversion option at `+0x18`.
- The table therefore behaves as a fixed-capacity named-resource registry. The complete semantic types of every object field are not recovered yet.

The 256-entry count follows directly from the address interval:

`(0x008ECB7C - 0x008EC77C) / 4 = 256`.

### Name lookup and registration: sub_0040C3B0 / sub_0040C510

- `sub_0040C3B0` walks the 256 slots in ascending order. For each populated slot it reads the NUL-terminated string pointer at resource `+0x00), compares it with the requested name using the helper at `0x0041C450), and returns the matching resource pointer when the comparison result is zero. The host reconstruction uses `strcmp`; the helper's standalone implementation is not recovered in the current readable-C set.
- `sub_0040C510` rejects a null name or a name whose first byte is NUL. If lookup finds an existing object, it updates the pixel-conversion option at `+0x18) from its second argument and returns the same object. It does not reload an existing object's file.
- If the name is new, the function finds the first empty slot, allocates a 0x48-byte resource object, duplicates the requested name into `+0x00), stores the pixel-conversion option at `+0x18), and inserts the object into the registry before trying to load the file.
- The global DWORD at `0x008ECB7C) controls the resource-refresh cycle. When it is nonzero, the existing-object path clears `+0x14) and the new-object path returns without calling `sub_0040C490). When the flag is zero, a newly registered object is loaded immediately through `sub_0040C490(name, resource)`. If that load fails, the object has already been inserted and is not rolled back here.
- If all 256 slots are occupied, the original reports an error and enters its fatal cleanup path instead of allocating an object.

The DWORD at `+0x18) is the pixel-conversion option forwarded unchanged by `sub_0040C790` to `sub_004102B0` for both primary and secondary surface uploads. Its individual nonzero mode values are not fully assigned. The field at `+0x14) is the refresh mark: `sub_0040CBD0` writes `0xFFFFFFFF` to it on every current resource, while a call to `sub_0040C510` during the refresh clears it to zero for each resource still in use.

### Resource mark-and-sweep refresh: sub_0040CBD0 / sub_0040CC00

The pair implements a mark-and-sweep update over the named-resource registry:

1. **Begin (sub_0040CBD0):** sets the global flag at `0x008ECB7C) to `0xFFFFFFFF` and writes the same value to every populated resource's `+0x14) field.
2. **Touch or add resources:** code that still needs an existing resource calls `sub_0040C510), which clears that object's mark and updates `+0x18). A new resource is allocated in the first free slot with a zero mark, but its file load is deferred while the global refresh flag is active.
3. **Sweep (sub_0040CC00):** clears the global flag, destroys and frees every resource whose `+0x14) mark is still nonzero, and clears the corresponding registry slot.
4. **Reload:** walks retained resources and calls `sub_0040C490(name, resource)` for those whose pixel buffer at `+0x20) is null. The original routine continues the refresh even if a reload fails.
5. **Surface release:** if at least one removed resource had a primary surface pointer at `+0x1C), it calls `sub_0040CB80` to release and clear both surface-record pointers on every surviving resource.
6. **Optional post-passes:** the first argument to `sub_0040CC00` enables `sub_0040CB50`, which ensures missing primary surfaces. The second argument enables a registry walk that calls `sub_0040C9C0` only for resources whose transparency mask at `+0x24` is null.

The host reconstruction exposes this as `spinwin_begin_image_resource_refresh`, `spinwin_register_image_resource`, and `spinwin_finish_image_resource_refresh`. Platform actions are callbacks: the loader represents `sub_0040C490), the surface callback represents `sub_0040C910) via the `sub_0040CB50` pass, and `spinwin_build_image_resource_mask_callback` provides the concrete readable-C `sub_0040C9C0` callback by building the resource's magenta mask. The host wrapper adds preflight checks and callback-failure statistics without changing the observed pass order. Its `released_surface_records` statistic includes records released while deleting stale objects and records released on surviving resources by the global `sub_0040CB80` pass.
### DirectDraw surface-record table: 64 records

A separate table starts at `0x008ED050), ends at `0x008ED550), and has a `0x14)-byte stride. This is exactly 64 records.

- `sub_0040DBB0` scans the 64 records from the beginning and selects the first whose marker at `+0x00` is zero.
- It zeroes a local `0x6C`-byte `DDSURFACEDESC`, sets `dwSize=0x6C`, `dwFlags=0x0F`, the requested width/height, and `ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN` (`0x40`). It then calls `IDirectDraw::CreateSurface` through vtable offset `+0x18`, passing the selected record's `+0x10` field as the output-interface slot and a null outer object.
- If CreateSurface fails, it returns null without marking the record. On success it stores width at record `+0x04`, height at `+0x08`, the returned `lPitch + width` (32-bit addition) at `+0x0C`, and `0xFFFFFFFF` at `+0x00`. The returned record address is the function result.
- The readable reconstruction is `spinwin_create_offscreen_surface` in `spinwin_surface_pool.c`. The COM invocation callback can be supplied through `spinwin_directdraw_create_surface_adapter` in `manual_c/spinwin_directdraw_create_surface.c`; see [DirectDraw CreateSurface adapter](SPINWIN_DIRECTDRAW_CREATE_SURFACE.md) for the exact this, method offset, descriptor, output field, and outer arguments. Its callback represents the DirectDraw vtable call; the helper owns first-free-slot selection, descriptor construction, success metadata, and the 64-entry capacity rule.

These 64 records are the entries used by `sub_0040DDE0` for surface Restore and `sub_0040DC80` for surface Release. The per-record Release helper is shared with the resource-object cleanup path, but the full-pool walk is a separate operation. They are not the 256 object-pointer registry.

## 2. Surface record release: sub_0040DC60

The helper receives a pointer to a 0x14-byte record:

1. Reads the DirectDraw surface interface pointer at offset `+0x10).
2. Calls its COM `Release` method through vtable offset `+0x08).
3. Clears the interface pointer at `+0x10).
4. Clears the record marker at offset `+0x00).

`sub_0040DC80` walks all 64 records at `0x008ED050), stepping by `0x14), and calls this helper for each record with a nonzero marker.

The pool-wide teardown counterpart is `sub_0040DC80`, which scans the same 64-record range and calls `sub_0040DC60` whenever the marker at `+0x00` is nonzero. The helper releases the interface at `+0x10`, then clears only `+0x10` and `+0x00`. Its readable C reconstruction is `spinwin_release_surface_pool` in `manual_c/spinwin_surface_pool_release.c`; see [DirectDraw surface-pool release](SPINWIN_SURFACE_POOL_RELEASE.md).

The matching restore pass in `sub_0040DDE0` iterates the same 64-record range. It calls the surface `Restore` method through vtable offset `+0x6C` when the record is marked and the interface pointer exists.

The standalone reconstruction is `spinwin_restore_surfaces` in `manual_c/spinwin_surface_restore.c`. It preserves the two global-surface calls before the 64-record scan, checks both record fields, ignores all Restore HRESULTs, does not deduplicate repeated interface pointers, and clears the pending flag after the full pass. See [Deferred DirectDraw surface restoration](SPINWIN_SURFACE_RESTORE.md).

## 3. How named objects use the surface records

A named-resource object has size `0x48) bytes. Two fields point to surface records:

| Object offset | Observed purpose |
|---|---|
| `+0x1C` | First DirectDraw surface-record pointer |
| `+0x34` | Optional second DirectDraw surface-record pointer |

`sub_0040C910` is the resource's missing-surface setup path. Its exact branch and side effects are:

1. If resource `+0x1C` is already non-null, return immediately. It does not try to fill a missing secondary record in this case.
2. Otherwise, pack RGB magenta (`255,0,255`) for the current display depth at `0x008ECCB0`.
3. If source depth `+0x0C` is exactly 16 bpp, instead pack magenta as RGB565 and convert that single pixel to the current display depth through `sub_004110D0`. The helper calls `sub_004102B0` for a 1x1 conversion with source and destination pitches of one pixel, the resource palette pointer, and conversion option zero. Its local output starts at zero.
4. Call `sub_0040DBB0(width,height)`, store the returned record at `+0x1C`, and pass the record and packed key to `sub_0040DDA0`. That wrapper sets a DirectDraw source-blit color key (`DDCKEY_SRCBLT = 8`) with equal low/high bounds; it ignores the HRESULT.
5. If resource `+0x30` is nonzero and `+0x34` is null, create a second surface record of the same dimensions, store it at `+0x34`, and apply the same source key.
6. Call `sub_0040C790` to upload the resource.

The meaning of `+0x30` is not established beyond this observed nonzero gate for creating the optional second surface. The primary creation result is not checked before the second-surface condition or upload call; `sub_0040C790` independently handles whichever surface record pointers are non-null. If a primary surface already existed at function entry, none of these actions occur because of the early return.

The readable C wrapper is `spinwin_ensure_resource_surfaces`. Its creation callback represents `sub_0040DBB0` (the 64-slot record search and COM `CreateSurface` call); the C wrapper reconstructs the higher-level resource setup, color-key calculation, optional-secondary condition, and final upload dispatch.

`sub_0040CB50` scans all 256 registered objects and calls `sub_0040C910` for each object whose `+0x1C) record pointer is null. The mode-transition routine calls this after rebuilding the DirectDraw display path.

Before a mode transition, `sub_0040CB80` scans all 256 registry entries. For each non-null object it releases the record referenced by `+0x1C), clears that field, then releases and clears `+0x34). The common record-release helper is `sub_0040DC60`.

This gives a grounded lifecycle:

1. A resource object is found or registered by name.
2. One or two DirectDraw surface records are allocated from the separate 64-slot table.
3. Before changing display mode, the 256-object scan releases the associated records.
4. After new surfaces are created, the scan rebuilds missing primary records, and may also recreate the second record.

The 256-entry registry and 64-record surface pool are separate capacity limits.

### Registry-wide upload pass: sub_0040C8E0

This pass walks the same 256 pointer slots from `0x008EC77C` to `0x008ECB7C`, in ascending order and in four-byte steps. For each slot it:

1. Skips a null resource pointer.
2. Reads the resource's `+0x1C` primary surface-record pointer and skips the resource when it is null.
3. Calls `sub_0040C790` when the primary record exists.

The callee handles the optional `+0x34` secondary surface. A resource with only a secondary record and no primary record is not passed to the upload routine. This is an upload/update scan; it does not create or release the DirectDraw surfaces.

The standalone reconstruction is `spinwin_upload_registered_resources`. It preserves the scan order and primary-record eligibility test, while adding host-side counters for attempted and diagnostically failed adapter calls. The test stubs the individual upload routine and verifies dispatch selection across the full 256-entry registry.

## 4. Object destruction: sub_0040C400 and sub_0040CB20

`sub_0040C400` destroys one 0x48-byte resource object. It releases the records referenced by `+0x1C) and `+0x34), releases several other heap-owned fields (including the name pointer at `+0x00)), and zeroes all 18 DWORDs in the object.

`sub_0040CB20` walks the 256-entry registry. For every populated slot it calls the object destructor, releases the object allocation, and clears the registry slot.

The remaining object fields at `+0x20), `+0x24), `+0x28), `+0x40), and `+0x44) are observed as separately released allocations, but their detailed meanings are not assigned here.

The common host-side logical field map is represented by `SpinWinImageResource` in `manual_c/spinwin_image_resource.h`. It is deliberately not a packed guest overlay: host pointers retain native width, while comments map each known field to its guest offset. `spinwin_image_resource_destroy` models the member cleanup in `sub_0040C400`; its release callback stands in for the COM `Release` call in `sub_0040DC60`. The outer 0x48-byte guest allocation is separately owned by the registry caller, matching `sub_0040CB20`.

The registry module also reconstructs `spinwin_begin_image_resource_refresh` and `spinwin_finish_image_resource_refresh`. Together with lookup and registration, they model the guest's stale marking, touched-resource retention, sweep deletion, missing-pixel reload, conditional all-resource surface release, optional surface recreation, and optional transparency-mask generation. The registration/refresh test covers the 256-slot first-free rule, name reuse, load success/failure, refresh marks, stale-resource removal, new resources created during refresh, reloads, post-passes, and callback preflight/failure handling.

The registry-level reconstruction is `spinwin_destroy_image_resource_registry` in `manual_c/spinwin_image_resource_registry.c`. It scans all 256 slots in ascending order, calls the member destructor, frees the outer host resource object, and clears its slot. Before mutation, it checks that every required surface-release callback is available and that no object pointer appears twice in the registry. The wrapper's registry is a host-side array of native pointers, not the original 32-bit 1024-byte pointer table.

The decoder adapters in `spinwin_image_resource_loaders.c` now move BMP, ILBM, and GFX outputs into this common resource shape while preserving the registered name, refresh mark, and conversion option. BMP supplies top-down RGB24 pixels; ILBM supplies chunky palette indices, plane count, and a heap copy of its 768-byte palette; GFX supplies either expanded RGB24 or its original raw-depth IMGE bytes, plus any palette and auxiliary records. The source decoder result is cleared after a successful transfer so there is one owner for every allocation. `spinwin_image_resource_dispatch.c` connects these readers in the exact BMP → ILBM → GFX probe order and provides `spinwin_image_resource_load_callback`, which can be supplied directly to the named-resource registry with an application-specific file read/release backend. The original stream wrapper opens a buffered file object and provides typed read, block-read, and skip helpers. The imported OS boundary is now identified as CreateFileA / ReadFile / SetFilePointer / CloseHandle / GetLastError, and `spinwin_win32_file_backend.c` provides an injectable adapter for those operations. That adapter reads a complete file into memory for the existing decoders instead of reproducing the original `0x40`-byte FILE buffering; its open flags remain explicit rather than guessed. The memory-backed stream mode is separately modelled by `spinwin_memory_stream.c`.

## 5. Readable C experiment

The analysis-only module `spinwin_resource_surfaces.c` reconstructs the central part of `sub_0040CB80): it visits 256 registered resource objects, releases their `+0x1C) and `+0x34) surface records in that order, and clears both object references. Its `SpinWinSurfaceRecord` uses five 32-bit words so the COM interface token remains at offset `+0x10) and the record remains exactly `0x14) bytes on any host.

The release callback represents the guest COM `Release` call; it lets the test run without Windows or DirectDraw.

Build the isolated test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_resource_surfaces.c test_spinwin_resource_surfaces.c \
  -o test_spinwin_resource_surfaces
./test_spinwin_resource_surfaces
~~~

This models only the record-release path. It does not recreate the original allocator, resource loader, or Android renderer.

Build the name lookup, registration, and mark-and-sweep refresh test from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_resource.c spinwin_image_resource_registry.c \
  test_spinwin_image_resource_registration.c \
  -o test_spinwin_image_resource_registration
./test_spinwin_image_resource_registration
~~~

Build the member and registry destructor tests from `docs/analysis/manual_c`:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_resource.c test_spinwin_image_resource.c \
  -o test_spinwin_image_resource
./test_spinwin_image_resource

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_image_resource.c spinwin_image_resource_registry.c \
  test_spinwin_image_resource_registry.c \
  -o test_spinwin_image_resource_registry
./test_spinwin_image_resource_registry
~~~

The missing-surface creation wrapper is reconstructed separately as `spinwin_ensure_resource_surfaces` in `spinwin_surface_create.c`. The callback models the lower-level `sub_0040DBB0` call; the wrapper itself preserves the early-return condition, magenta key conversion, source-key setup, optional-secondary condition, and final `sub_0040C790` dispatch.

Build its isolated dispatch test with:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_create.c spinwin_surface_pool.c spinwin_surface_access.c \
  spinwin_pixel_ops.c test_spinwin_surface_create.c \
  -o test_spinwin_surface_create
./test_spinwin_surface_create
~~~

This test uses the real RGB packer and color-key wrapper but stubs the one-pixel conversion dispatcher and upload coordinator. It verifies their argument mapping and the resource-setup order; it does not call DirectDraw or prove whole-game equivalence.

The lower-level pool allocator is provided by `spinwin_surface_pool.c`. It accepts a contiguous 64-record table and a CreateSurface adapter, so it can be used directly as the callback for `spinwin_ensure_resource_surfaces`:

~~~c
SpinWinSurfacePoolBackend pool = {
    .records = records_64,
    .create_surface = directdraw_create_surface_adapter,
    .context = directdraw_context
};

SpinWinSurfaceCreateBackend create_backend = {
    .upload = upload_backend,
    .create_offscreen_surface = spinwin_surface_pool_create_callback,
    .create_context = &pool
};
~~~

The adapter is responsible for invoking the DirectDraw COM method at vtable offset `+0x18`, passing a null outer object, and returning its HRESULT plus the created interface pointer. The standalone pool test verifies the descriptor layout, first-free-slot order, record metadata, pool-full behavior, and failed CreateSurface behavior. The C910 test also composes the two helpers: it passes `spinwin_surface_pool_create_callback` as the surface-creation callback and verifies that both resulting records are stored and color-keyed before upload.

The three file-format handlers and the magenta mask / horizontal-mirror helpers are described in [Image loading and pixel operations](SPINWIN_IMAGE_PIPELINE.md).

## 6. Remaining reverse-engineering work

- The full meaning of the resource-object fields and the two surface variants is not yet established.
- `sub_0040CB20`'s 256-slot registry walk has been inspected; a host-side registry-level destructor wrapper remains to be added on top of the member destructor and outer-allocation free.
- The DirectDraw COM call inside `sub_0040DBB0` remains an adapter boundary: the readable pool helper constructs the descriptor and manages the guest record table, but a platform-specific callback must still invoke the real DirectDraw vtable method.
- The exact semantic meaning of the resource field at `+0x30` remains unknown; only its nonzero gate for creating the optional secondary surface is established.
- The integrated data path of `sub_0040C490` is represented in manual C, but matching a platform-specific file backend to the original file helper and checking more BMP/ILBM/GFX corpus cases remain separate validation tasks.
- The manual C module remains analysis-only and is not part of the Android build.
