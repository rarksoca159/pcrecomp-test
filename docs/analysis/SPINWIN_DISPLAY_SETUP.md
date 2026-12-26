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

## 5. Runtime mode switching and shutdown

The setup functions are called by a separate mode-transition routine, sub_0040F520.

A game action path at 0x00403C6E first calls sub_0040D1B0, which is the same GetDC(NULL) / GetDeviceCaps(BITSPIXEL) query. When the result is at least 15, it toggles the current mode:

- If 0x008ED55C is nonzero (fullscreen), it requests mode flag 0 and 24 bits per pixel.
- If 0x008ED55C is zero (windowed), it requests mode flag 0xFFFFFFFF and 16 bits per pixel.

sub_0040F520 performs the transition. It pauses the imported FMOD function _FSOUND_SetPaused@8 using arguments (-1000, -1), releases per-object COM resources through sub_0040CB80, and tears down the current DirectDraw mode. When leaving windowed mode it first calls GetWindowRect and saves the rectangle's left/top coordinates at 0x00424A0C / 0x00424A10. The PE does not test GetWindowRect's BOOL return before copying those first two LONGs, so the model accepts the values left in that output buffer rather than inventing a failure branch. When leaving fullscreen mode it calls sub_0040D700 to restore the display mode.

It then writes the requested mode flag and bit depth, calls sub_0040D3A0 for fullscreen or sub_0040D750 for windowed, and adjusts ShowCursor only if the fullscreen flag changed: FALSE when entering fullscreen, TRUE when returning to windowed mode. Finally it runs sub_0040CB50 and sub_0040EED0, then calls _FSOUND_SetPaused@8 with (-1000, 0) to resume the same FMOD channel/group selector. The numeric selector is recorded as observed; its symbolic FMOD meaning is not inferred here.

The transition's post-setup cursor test compares the saved old DWORD against the mode flag *after* the setup function returns; it is not merely a comparison of fullscreen/non-fullscreen booleans. Therefore, even when both old and new values are nonzero, different raw values cause a `ShowCursor(FALSE)` call. The function also performs teardown and setup when the old and requested mode flags are equal; only the cursor call is skipped.

There is an important nested branch when `sub_0040F520` requests windowed mode. `sub_0040D750` queries desktop `BITSPIXEL` itself. Below 15, it overwrites `0x008ECCB0` with 16 and `0x008ED55C` with -1, then calls the fullscreen initializer `sub_0040D3A0`. At 15 or above, it stays windowed and replaces `0x008ECCB0` with the off-screen surface's `DDPIXELFORMAT.dwRGBBitCount`. Because the transition compares the old flag after that initializer returns, the low-color fallback can change the cursor decision relative to the initially requested flag.

sub_0040F5D0 is the higher-level cleanup path. It calls sub_0040D290 to apply two saved SystemParametersInfoA settings (raw action IDs 0x3B and 0x33) when the corresponding flag is set, then runs a multi-subsystem cleanup routine at 0x00414190. If the game is still in fullscreen mode it asks sub_0040F520 to return to windowed mode at 24 bpp. It then releases the 64-entry surface-record table through sub_0040DC80 and chooses DirectDraw teardown based on the final mode flag.

The table at 0x008ED050 contains 64 records with a 0x14-byte stride. sub_0040DC80 visits all 64 records; sub_0040DC60 releases the COM pointer at record offset +0x10 and clears that pointer and the record's first DWORD. The related surface-restore loop in sub_0040DDE0 covers the same 64-record range. A separate 256-pointer named-resource registry spans 0x008EC77C through (but not including) 0x008ECB7C, stepping by four bytes. sub_0040CB80 visits all 256 entries during mode changes and releases any surface records referenced by object offsets +0x1C and +0x34. Those fields point to records in the separate 64-slot surface pool; they are not themselves COM interface pointers. See SPINWIN_RESOURCE_OBJECTS.md for the object layout, lookup path, and record ownership.

This confirms that the executable uses the FMOD import during display transitions, but it does not reconstruct FMOD initialization, sample loading, channel selection, or the complete sound path.

## 6. Readable C experiment

The analysis-only manual C modules now include `spinwin_choose_display_plan()` and `spinwin_plan_display_transition()`. The first captures the desktop-depth branch and observed DirectDraw surface descriptor constants. The second models the call sequence of `sub_0040F520`, including its low-color fallback through `sub_0040D750`, cursor-visibility comparison against the final mode flag, and the FMOD/resource/input cleanup order. Neither helper calls DirectDraw, Windows APIs, or FMOD; both return plans only and do not replace the runtime implementation.

Build the isolated tests from docs/analysis/manual_c:

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_display_plan.c test_spinwin_display_plan.c \
  -o test_spinwin_display_plan
./test_spinwin_display_plan
~~~

~~~sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_display_transition.c test_spinwin_display_transition.c \
  -o test_spinwin_display_transition
./test_spinwin_display_transition
~~~

## 7. Remaining limits

- The setup code is manually reconstructed from x86 instructions. It is not yet Ghidra's high-level decompilation.
- The RGB-mask normalization in the fullscreen path and the exact SetWindowPos coordinates still need a closer data-flow pass.
- The C plan is a testable description of the setup choice only. It is not wired into the Android build and does not verify DirectDraw emulation or device rendering.
- Resource teardown remains documented in SPINWIN_RENDERING.md under sub_0040D700 / sub_0040DA70.
