# Spin & Win — DirectDraw CreateSurface adapter boundary

Reconstructed from SpinWin.exe and checked against the repository's Win32 HLE DirectDraw implementation. The manual-C pool adapter remains analysis-only; its matching host-to-guest bridge is now compiled into the Android Win32 HLE.

## Original call in sub_0040DBB0

The PE scans the 64-record table at 0x008ED050 in 0x14-byte steps and chooses the first record whose +0x00 marker is zero. It calculates that record's +0x10 field address and calls the DirectDraw object's seventh vtable entry:

- this: the DirectDraw object at 0x008ECBA0;
- method byte offset: +0x18 (vtable slot 6);
- argument 1: pointer to a zeroed 0x6C-byte DDSURFACEDESC;
- argument 2: address of the selected record's +0x10 interface field;
- argument 3: NULL outer IUnknown.

Descriptor values written by the PE:

| Offset | Field | Value |
|---:|---|---:|
| +0x00 | dwSize | 0x6C |
| +0x04 | dwFlags | 0x0F |
| +0x08 | dwHeight | requested height |
| +0x0C | dwWidth | requested width |
| +0x68 | ddsCaps.dwCaps | 0x40 (DDSCAPS_OFFSCREENPLAIN) |

All other descriptor bytes are zero. No DDSD_PIXELFORMAT flag is set, so the HLE uses the current display depth.

A failed CreateSurface HRESULT returns NULL from sub_0040DBB0 and leaves the record unmarked. On success, the PE stores width, height, lPitch + width, and 0xFFFFFFFF in the record metadata/occupancy fields. The interface pointer is written directly by COM to record +0x10.

## Existing Android HLE implementation

The repository already implements this call in runtime/win32hle/ddraw.c:

- dd_CreateSurface handles (this, &DDSURFACEDESC, &out, outer), validates dimensions, creates the software surface, and writes its guest interface token through the supplied output address.
- The vtable registers IDirectDraw::CreateSurface at slot 6, byte offset +0x18.
- Its descriptor reads use +0x08/+0x0C for height/width and +0x68 for caps. With DDSD_PIXELFORMAT absent, it takes the active display depth.

The HLE CreateSurface shim returns the guest surface token but does not write the resulting lPitch back into the input descriptor. Its IDirectDrawSurface::GetSurfaceDesc shim does return that pitch. The host bridge therefore performs one follow-up GetSurfaceDesc call after successful creation before returning to the pool allocator.

## Readable C adapter

spinwin_directdraw_create_surface_adapter in manual_c/spinwin_directdraw_create_surface.c is a drop-in callback for SpinWinSurfacePoolBackend.create_surface. It pins the DirectDraw this token, byte offset +0x18, and NULL outer argument, and forwards the descriptor and output field pointers through an injectable invocation callback. It returns HRESULT unchanged, so the pool helper marks the record only on DD_OK.

The callback uses a \`void *\` descriptor parameter so the concrete HLE function can be assigned directly as \`SpinWinDirectDrawVtableInvokeFn\`.

## Concrete Android Win32 HLE bridge

\`runtime/win32hle/ddraw_bridge.c\` implements \`hle_ddraw_create_surface_invoke\`, with its public declaration in \`ddraw_bridge.h\`. It is compiled into the Android \`spinwin_win32hle\` target.

The bridge:
1. Validates the DirectDraw interface token, vtable byte offset \`+0x18\`, descriptor size \`0x6C\`, output pointer, and null outer object.
2. Takes the HLE machine lock and allocates guest-memory copies of the descriptor and output DWORD.
3. Calls the registered \`IDirectDraw::CreateSurface\` shim through \`hle_call_guest\`.
4. Calls \`IDirectDrawSurface::GetSurfaceDesc\` on the returned surface and copies the resulting \`lPitch\` back to the host descriptor.
5. If the pitch query fails, releases the newly created surface before returning the HRESULT. Temporary guest allocations are always freed.

The bridge has the same invocation signature as the manual-C adapter's backend callback. A host can connect the pool as follows:

~~~c
SpinWinDirectDrawCreateSurfaceBackend ddraw_backend = {
    directdraw_interface,
    hle_ddraw_create_surface_invoke,
    NULL
};
SpinWinSurfacePoolBackend pool = {
    surface_records,
    spinwin_directdraw_create_surface_adapter,
    &ddraw_backend
};
~~~

The runtime DirectDraw self-test exercises the bridge against the real software HLE shims. The Android HLE target now also links the manual-C pool and its CreateSurface adapter. `runtime/win32hle/spinwin_surface_pool_entry.c` replaces the generated `sub_0040DBB0` body while preserving its guest cdecl stack contract and return value. It aliases the live guest record table at `0x008ED050`, reads the DirectDraw interface at `0x008ECBA0`, and creates surfaces through the host-to-HLE bridge. The runtime self-test covers first-slot creation, skipping an occupied slot, pitch-plus-width metadata, failure without slot occupation, and the full 64-slot case.

## Strict-C11 validation

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_pool.c spinwin_directdraw_create_surface.c \
  test_spinwin_directdraw_create_surface.c \
  -o test_spinwin_directdraw_create_surface
./test_spinwin_directdraw_create_surface
~~~

Five tests verify the this token, vtable byte offset, null outer parameter, output-field address, descriptor, success storage, HRESULT propagation, invalid callback arguments, and pool-full short-circuit. The manual-C test does not invoke real COM or Android HLE.
