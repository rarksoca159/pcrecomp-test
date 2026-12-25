# Spin & Win — DirectDraw display setup

> Manual reconstruction from the supplied SpinWin.exe. This is analysis documentation, not original source, not Ghidra output, and not wired into the Android build.

## 1. Display-path selection: sub_0040D750

The function first calls GetDC(NULL), then GetDeviceCaps(hdc, 12). For GDI, index 12 is BITSPIXEL, so the branch depends on the desktop display's reported color depth.

- If the reported value is below 15, it writes 16 to guest global 0x008ECCB0, sets 0x008ED55C to -1, and calls sub_0040D3A0.
- At 15 or above, it continues with the windowed DirectDraw path.

This is a real mode fallback in the original executable: low-color desktops are sent to the exclusive fullscreen initializer with a forced 16-bit mode. It is not an Android-specific choice.

The main loop already documented in SPINWIN_MAIN_LOOP.md / SPINWIN_RENDERING.md checks 0x008ED55C to choose its presentation call: nonzero uses Flip (sub_0040E9C0), while zero uses Blt (sub_0040E9F0). The low-color fallback therefore also selects the flip-based presentation route.

## 2. Exclusive fullscreen: sub_0040D3A0

The routine creates the DirectDraw object through the DirectDrawCreate import (the local thunk at 0x00414240 jumps to IAT slot 0x0041D000).

It then performs these operations:

1. Calls IDirectDraw::SetCooperativeLevel at vtable offset +0x50 with the game HWND (0x008ECBA4) and flags 0x11. These flags are DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE.
2. Calls IDirectDraw::SetDisplayMode at +0x54 using width 0x008ECBA8, height 0x008ECE84, and bit depth 0x008ECCB0.
3. Calls IDirectDraw::CreateSurface at +0x18 using a 0x6C-byte DDSURFACEDESC.
4. The primary-surface descriptor has dwFlags 0x21 (DDSD_CAPS | DDSD_BACKBUFFERCOUNT), dwBackBufferCount 1, and ddsCaps.dwCaps 0x218 (DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX).
5. Calls IDirectDrawSurface::GetAttachedSurface at +0x30 with DDSCAPS_BACKBUFFER (0x04), storing the returned attached backbuffer in 0x008ECE80. The primary surface pointer is held in 0x008ECF18.
6. Reads the primary surface pixel format using IDirectDrawSurface::GetPixelFormat at +0x54. For configured depth values 15 or 16 it additionally inspects the RGB channel masks; the full meaning of its subsequent bit-mask normalization is not assigned here.

The function then changes the game window to WS_POPUP | WS_VISIBLE (style 0x90000000) and positions/resizes it for the fullscreen mode. The exact placement constants are left address-based rather than given guessed names.

The fullscreen path's important shape is a primary surface with a single attached flip backbuffer. It does not create the windowed HWND clipper.

## 3. Windowed mode: sub_0040D750

When desktop BITSPIXEL is at least 15, the routine creates DirectDraw and performs the following setup:

1. Calls IDirectDraw::SetCooperativeLevel (+0x50) with flags 0x08 (DDSCL_NORMAL).
2. Creates a primary surface. Its 0x6C-byte descriptor has dwFlags 0x01 (DDSD_CAPS) and ddsCaps.dwCaps 0x200 (DDSCAPS_PRIMARYSURFACE).
3. Creates a separate off-screen surface. Its descriptor has dwFlags 0x07 (DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH), height from 0x008ECE84, width from 0x008ECBA8, and ddsCaps.dwCaps 0x40 (DDSCAPS_OFFSCREENPLAIN).
4. Reads the off-screen surface's DDPIXELFORMAT through GetPixelFormat (+0x54). It copies dwRGBBitCount (the field at offset 0x0C) into 0x008ECCB0.
5. Creates a DirectDraw clipper using IDirectDraw::CreateClipper (+0x10), stores it at 0x008ECB90, and calls IDirectDrawClipper::SetHWnd (+0x20) with the game HWND.
6. Calls IDirectDrawSurface::SetClipper (+0x70) on the primary surface to attach that clipper.

The routine then computes a decorated window size with AdjustWindowRect using style 0x00CA0000, and changes the style to 0x10CA0000 (the same style with WS_VISIBLE added). It finishes with SetWindowPos. The coordinate values passed to SetWindowPos are not assigned descriptive meanings here.

The two surface globals have path-dependent roles:

| Guest address | Fullscreen path | Windowed path |
|---|---|---|
| 0x008ECF18 | primary flip surface | primary window surface |
| 0x008ECE80 | attached backbuffer | off-screen drawing surface |

Do not globally rename 0x008ECE80 as only a backbuffer or only an off-screen surface: it is reused for both modes.

## 4. Useful COM method offsets observed

The following names match the DirectDraw interface method order for the objects used by these calls:

| Object | Vtable offset | Method |
|---|---:|---|
| IDirectDraw | +0x10 | CreateClipper |
| IDirectDraw | +0x18 | CreateSurface |
| IDirectDraw | +0x50 | SetCooperativeLevel |
| IDirectDraw | +0x54 | SetDisplayMode |
| IDirectDrawSurface | +0x30 | GetAttachedSurface |
| IDirectDrawSurface | +0x54 | GetPixelFormat |
| IDirectDrawSurface | +0x70 | SetClipper |
| IDirectDrawClipper | +0x20 | SetHWnd |

The imported API and vtable calls also establish the global roles used above: 0x008ECBA0 is the DirectDraw object, 0x008ECBA4 is the game HWND, 0x008ECBA8 is the client width, 0x008ECE84 is the client height, and 0x008ECCB0 is the active bit-depth value written from the off-screen pixel format in windowed mode.

## 5. Readable C experiment

The analysis-only manual C module now includes spinwin_choose_display_plan(). It captures the desktop-depth branch and the observed DirectDraw surface descriptor constants in a normal C structure. It does not call DirectDraw, create windows, or replace the runtime implementation.

Build its isolated test from docs/analysis/manual_c:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_display_plan.c test_spinwin_display_plan.c \
  -o test_spinwin_display_plan
./test_spinwin_display_plan
~~~

## 6. Remaining limits

- The setup code is manually reconstructed from x86 instructions. It is not yet Ghidra's high-level decompilation.
- The RGB-mask normalization in the fullscreen path and the exact SetWindowPos coordinates still need a closer data-flow pass.
- The C plan is a testable description of the setup choice only. It is not wired into the Android build and does not verify DirectDraw emulation or device rendering.
- Resource teardown remains documented in SPINWIN_RENDERING.md under sub_0040D700 / sub_0040DA70.
