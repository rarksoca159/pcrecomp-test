# Spin & Win — DirectDraw CreateSurface adapter boundary

Reconstructed from SpinWin.exe and checked against the repository's Win32 HLE DirectDraw implementation. This is analysis documentation; the new C adapter is not linked into the Android build.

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

The HLE CreateSurface shim returns the guest surface token but does not write the resulting lPitch back into the input descriptor. Its IDirectDrawSurface::GetSurfaceDesc shim does return that pitch. The host bridge therefore needs one follow-up GetSurfaceDesc call (or an equivalent pitch query) after successful creation before returning to the pool allocator. The missing connection is the host/guest pointer marshaling adapter needed when the manual C pool uses native host pointers.

## Readable C adapter

spinwin_directdraw_create_surface_adapter in manual_c/spinwin_directdraw_create_surface.c is a drop-in callback for SpinWinSurfacePoolBackend.create_surface. It pins the DirectDraw this token, byte offset +0x18, and NULL outer argument, and forwards the descriptor and output field pointers through an injectable invocation callback. It returns HRESULT unchanged, so the pool helper marks the record only on DD_OK.

The callback is ABI-neutral. A Win32 backend can invoke the native COM vtable. The existing Win32 HLE can allocate guest-memory copies of the descriptor and output word, then dispatch the named shim:

~~~c
/* Illustrative HLE bridge body; include win32hle.h and string.h. */
static uint32_t invoke_hle_create_surface(
    void *context, uint32_t this_interface, uint32_t method_offset,
    SpinWinCreateSurfaceDesc *descriptor,
    uint32_t *surface_interface_out, uint32_t outer_unknown)
{
    (void)context;
    if (method_offset != 0x18U || outer_unknown != 0U)
        return 0x80070057U;

    void *guest_desc = hle_alloc(0x6CU);
    uint32_t *guest_out = (uint32_t *)hle_alloc(4U);
    if (!guest_desc || !guest_out) {
        if (guest_desc) hle_free(guest_desc);
        if (guest_out) hle_free(guest_out);
        return 0x8007000EU;
    }
    memcpy(guest_desc, descriptor, 0x6CU);
    uint32_t args[4] = { this_interface, hle_va(guest_desc),
                         hle_va(guest_out), 0U };
    uint32_t hr = hle_call_guest(
        hle_resolve("IDirectDraw::CreateSurface"), 4, args);
    if (hr == 0U) {
        *surface_interface_out = *guest_out;
        uint32_t desc_args[2] = { *guest_out, hle_va(guest_desc) };
        uint32_t desc_hr = hle_call_guest(
            hle_resolve("IDirectDrawSurface::GetSurfaceDesc"), 2, desc_args);
        if (desc_hr == 0U)
            descriptor->pitch = *(uint32_t *)((uint8_t *)guest_desc + 0x10);
    }
    hle_free(guest_desc);
    hle_free(guest_out);
    return hr;
}
~~~

This demonstrates the bridge shape; the illustrative function is not added to runtime/win32hle or linked into the Android app by this change.

## Strict-C11 validation

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_pool.c spinwin_directdraw_create_surface.c \
  test_spinwin_directdraw_create_surface.c \
  -o test_spinwin_directdraw_create_surface
./test_spinwin_directdraw_create_surface
~~~

Five tests verify the this token, vtable byte offset, null outer parameter, output-field address, descriptor, success storage, HRESULT propagation, invalid callback arguments, and pool-full short-circuit. The manual-C test does not invoke real COM or Android HLE.
