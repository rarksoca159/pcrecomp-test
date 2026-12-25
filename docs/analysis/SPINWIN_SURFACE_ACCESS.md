# Spin & Win — DirectDraw Lock and surface memory access

This note describes the original PE surface-access wrappers and the existing Android Win32 HLE implementation. The companion C module is analysis-only and is not linked into the Android build.

## 1. Surface records and resource objects

The executable keeps 64 DirectDraw surface records at 0x008ED050, with a 0x14-byte stride, ending at 0x008ED550. The COM surface interface token is at record offset +0x10; the first DWORD marks whether the record is occupied.

Named resource objects hold pointers to these records at +0x1C and, optionally, +0x34. The named-resource registry has 256 pointer slots and is separate from the 64-record surface pool.

## 2. sub_0040DCB0 — lock a rectangular region

The wrapper arguments are:

1. Surface-record pointer.
2. X.
3. Y.
4. Width.
5. Height.

It constructs an exclusive-edge rectangle:

    left = x
    top = y
    right = x + width
    bottom = y + height

The additions are ordinary 32-bit x86 arithmetic and therefore wrap at 32 bits.

The wrapper obtains the COM surface interface from record +0x10, prepares a 0x6C-byte DDSURFACEDESC with dwSize = 0x6C, and calls the surface vtable slot +0x64, IDirectDrawSurface::Lock. It passes the rectangle, descriptor output, flags 0, and a null event handle.

When HRESULT is 0x8876021C (DDERR_WASSTILLDRAWING), it repeats the same Lock call without a retry limit. Any other nonzero HRESULT returns zero. On success it returns DDSURFACEDESC.lpSurface, the DWORD at descriptor offset +0x24.

The readable C reconstruction is spinwin_lock_surface_rect. It preserves the descriptor size, exclusive RECT edges, 32-bit wrapping, zero flags/event, busy retry, and lpSurface return value. A backend callback performs the actual COM/HLE call.

## 3. sub_0040DD50 — get row pitch in pixels

This helper prepares a 0x6C-byte descriptor and calls IDirectDrawSurface::GetSurfaceDesc through vtable slot +0x58. It reads lPitch from descriptor offset +0x10 and divides by bytes per pixel derived from the global bit depth at 0x008ECCB0:

    bytesPerPixel = (bitsPerPixel + 7) / 8
    pitchInPixels = lPitch / bytesPerPixel

The result is pitch measured in pixels, not bytes. For example, a 16-bpp surface with a 640-byte pitch returns 320 pixels.

The readable helper spinwin_get_surface_pitch_pixels takes bit depth as an explicit argument so the behavior can be tested without guest global memory. The original wrapper does not branch on the GetSurfaceDesc HRESULT; it assumes a valid descriptor for the normal path. The standalone helper exposes the HRESULT for diagnostics but still calculates the pitch from the returned descriptor fields.

## 4. sub_0040DD30 and sub_0040DDA0

sub_0040DD30 obtains the interface at record +0x10 and calls vtable slot +0x80, IDirectDrawSurface::Unlock, with a null rectangle/pointer. It ignores the HRESULT.

sub_0040DDA0 builds a DDCOLORKEY whose low and high values are both the supplied packed key, then calls vtable slot +0x74, IDirectDrawSurface::SetColorKey, with flag 8 (DDCKEY_SRCBLT). It also ignores the HRESULT.

The corresponding ordinary C functions are spinwin_unlock_surface and spinwin_set_source_color_key. Do not confuse sub_0040DDA0 with IDirectDrawSurface::SetSurfaceDesc; they are different operations.

## 5. Higher-level upload path: sub_0040C790

For a resource object's first surface record (+0x1C), sub_0040C790 requests a full-surface lock using the resource width (+0x04) and height (+0x08). If Lock returns a nonzero pixel pointer, it obtains pitch in pixels, calls sub_004102B0 to transfer/convert image data using the resource's dimensions, format and associated pixel buffers, and then unlocks the surface.

The optional second surface record (+0x34) follows a similar Lock, pitch, transfer and Unlock sequence. After the second transfer, the routine also walks the object's 0x28-byte auxiliary records and invokes sub_0040C5F0 for records whose flag at +0x24 has bit 0 clear.

This establishes that the original game writes directly into DirectDraw surface memory through Lock/Unlock; BltFast is not the only way it updates surfaces. The exact pixel conversion belongs to sub_004102B0 and its callees and is not guessed in this note.

## 6. Existing Android HLE behavior

The implementation is already present in runtime/win32hle/ddraw.c:

- sf_Lock calls ACCESS() first so queued Direct3D work is flushed, increments the surface generation, fills the descriptor, and returns the requested pixel address: px + top*pitch + left*(bpp/8). It increments surf_t.locks.
- sf_Unlock decreases the lock count when it is nonzero, then calls mark(surface).
- mark increments the generation. For the primary surface it also increments the frame sequence and calls hle_dd_primary_hook.
- runtime/win32hle/screen.c installs primary_changed as the primary hook. That function calls present(), which obtains current primary pixels and pitch through hle_dd_frame, uploads them to an SDL texture, and renders the frame.

Consequently, Unlock is the normal presentation notification point for writes made directly into the primary surface. Off-screen surfaces are marked too, but they do not trigger primary presentation until copied or flipped to the primary.

sf_SetSurfaceDesc is a separate HLE capability. It calls ACCESS(), can rebind surf_t.px to guest-supplied lpSurface, applies width, height and pitch fields when their descriptor flags are set, and increments the generation. It does not call mark(), so it does not itself notify the primary presenter. The original PE helper sub_0040DDA0 is SetColorKey, not SetSurfaceDesc.

One HLE limitation is worth keeping visible: sf_Lock reads the left and top values from a supplied RECT when calculating lpSurface, but does not validate all four rectangle edges against the surface bounds. The recovered game path uses valid in-bounds regions.

## 7. Standalone C tests and integrated HLE tests

Build the isolated surface-access tests from docs/analysis/manual_c:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_surface_access.c test_spinwin_surface_access.c \
  -o test_spinwin_surface_access
./test_spinwin_surface_access
~~~

The standalone tests cover rectangle construction including 32-bit wrap, busy Lock retries, lpSurface return, pitch-in-pixels calculation, Unlock(NULL), source color-key bounds and flag, and invalid inputs. Strict C11 compilation and AddressSanitizer/UndefinedBehaviorSanitizer runs passed for this isolated module.

runtime/win32hle/ddraw_selftest.c also contains new tests that call the real HLE shims for Lock, Unlock and SetSurfaceDesc rebinding. Those integrated tests have been added but were not run in this environment because runtime/win32hle/build_selftests.sh requires SDL2 and SDL2_ttf development packages. No Android APK or device test was performed.

The standalone module documents the guest-side behavior behind callbacks; it does not replace sf_Lock, sf_Unlock, sf_SetSurfaceDesc, the HLE pixel store, or SDL presentation.
