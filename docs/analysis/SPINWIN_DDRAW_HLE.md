# Spin & Win — DirectDraw HLE and SDL presentation

> This documents the existing runtime implementation, not a proposed replacement. The DirectDraw software implementation is already ordinary C in the HLE; the manual C functions under docs/analysis/manual_c are analysis-only experiments and are not linked into the Android build.

## 1. The actual guest-to-screen path

The original game's BltFast call does not draw directly with SDL. It reaches the DirectDraw surface COM shim in runtime/win32hle/ddraw.c:

1. The surface vtable registers IDirectDrawSurface::BltFast as sf_BltFast.
2. sf_BltFast resolves the guest source and destination COM objects to surf_t state, validates their backing pixel memory and source RECT, then calls ACCESS() so queued Direct3D work is flushed before the surface is accessed.
3. It invokes the shared software blitter, blit(), to copy source pixels into the destination surface.
4. mark() increments the destination surface generation. If it is the primary surface, mark() also increments the frame sequence and calls hle_dd_primary_hook.
5. runtime/win32hle/screen.c installs primary_changed as hle_dd_primary_hook. present() reads the primary through hle_dd_frame(), updates an SDL texture, scales/copies it with SDL_RenderCopy(), and calls SDL_RenderPresent().

This is the implementation boundary to preserve when changing the renderer: guest logic calls DirectDraw, the HLE operates on surfaces, and the screen presenter displays the primary surface.

## 2. Exact BltFast flag used by this executable

The PE's sub_0040E0E0 passes the literal flag value 1 to IDirectDrawSurface::BltFast.

That value is DDBLTFAST_SRCCOLORKEY, not DDBLTFAST_WAIT:

| Flag | Value | Meaning |
|---|---:|---|
| DDBLTFAST_SRCCOLORKEY | 0x00000001 | Skip source pixels matching the source surface's color key |
| DDBLTFAST_DESTCOLORKEY | 0x00000002 | Destination color-key flag |
| DDBLTFAST_WAIT | 0x00000010 | Wait for the blit to complete |

The HLE confirms the first interpretation directly. sf_BltFast sets keyed only when bit 0 is set and the source surface has an active source color key:

```c
int keyed = (flags & DDBLTFAST_SRCCOLORKEY) && s->ck_src;
```

Therefore, the previous manual adapter's use of the name DDBLTFAST_WAIT for value 1 was wrong and has been corrected. spinwin_execute_bltfast now passes DDBLTFAST_SRCCOLORKEY. The original retry loop is still modelled: it matters when a backend actually returns DDERR_WASSTILLDRAWING or DDERR_SURFACELOST. The current HLE software implementation normally completes synchronously and returns DD_OK (zero) for a valid operation; it does not normally generate those two results.

## 3. Software surface representation and copying

The HLE state is defined in runtime/win32hle/ddraw_int.h as surf_t. It contains:

- Width, height, bit depth and row pitch.
- Pixel and ownership pointers.
- Palette and clipper handles.
- Source color-key enable and inclusive low/high key values.
- Flip-chain, z-buffer and mipmap references.
- A generation counter and optional Direct3D texture caches.

The DirectDraw COM object stores a guest-memory address for its surf_t. surface_state() validates the object and state mapping before the blitter uses it. surface_pixels_accessible() checks supported bit depths, dimensions, row pitch, and the complete accessible backing store.

sf_BltFast accepts a null source RECT as the whole source surface. A supplied rectangle must be inside the source dimensions and ordered correctly. Destination X and Y are also range-checked. Invalid objects, pixel memory or source rectangles return DDERR_INVALIDPARAMS.

The common blit() function has two principal paths:

- **Same-sized, same-format, unkeyed copy:** clips the requested rectangle to both surfaces and copies rows with memcpy, using each surface's own pitch.
- **Scaled, keyed or differing-format path:** maps destination pixels to source pixels using integer nearest-neighbour coordinates, checks both surfaces' bounds, applies the inclusive source color-key range when enabled, then writes each output pixel.

When source and destination are the same surface, blit() first copies the source backing store into a temporary allocation. This prevents a forward overlapping copy from overwriting pixels that still need to be read. Pixel reads/writes support 8-, 16-, 24- and 32-bpp storage.

The HLE does not convert between different RGB pixel formats in this generic blitter: its pixel helpers read a packed integer and write that value at the destination depth. Do not mistake this path for the separate resource-loader and format-conversion helpers documented in SPINWIN_PIXEL_CONVERSION.md.

## 4. Flip and frame presentation

sf_Flip swaps the front and attached back surface pixel pointers, marks the primary as changing during a flip, and calls mark(). The presenter can detect the flip and show the frame immediately.

screen.c gets the current primary pixels, width, height, pitch, bit depth and optional palette through hle_dd_frame(). It uploads the image to a streaming SDL texture. Eight-bit frames are expanded through the palette; 16-bit frames use an RGB565 texture; other supported frame depths use the RGB888 path. The texture is drawn to the screen with the configured scaling mode, then presented.

This means the game's DirectDraw surface is the canonical framebuffer. SDL is the final display stage, not the destination of each guest BltFast call.

## 5. HLE self-tests added

runtime/win32hle/ddraw_selftest.c now exercises the real DirectDraw shims for:

- BltFast copying a source subrectangle into the correct destination coordinates, preserving pixels outside the destination rectangle, and updating the surface generation.
- SetColorKey plus DDBLTFAST_SRCCOLORKEY, checking that keyed pixels are skipped while the other pixels copy.
- An overlapping self-copy, checking that the source is snapshotted before writing.
- Rejection of an out-of-range source rectangle without modifying destination pixels.
- The shared Blt path scaling a 2x1 source into a 4x2 destination by nearest neighbour.

These tests have been added to the integrated HLE self-test. They have not been run in this environment: runtime/win32hle/build_selftests.sh requires SDL2 and SDL2_ttf development packages, which are not installed here. No Android APK or device test was performed.

## 6. Practical boundary

There is no need to add another implementation of the HLE's pixel-copy engine to the manual C folder. The HLE already contains that engine. The most useful future work is to keep documenting and testing its observable behavior, then make carefully scoped changes to the actual HLE only when an identified bug requires them.

The new spinwin_bltfast module remains a host-call contract for the recovered guest-side call and result behavior. It is not wired into the HLE or Android build and does not replace sf_BltFast or blit().
