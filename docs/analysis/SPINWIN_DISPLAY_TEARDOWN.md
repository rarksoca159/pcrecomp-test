# Spin & Win — DirectDraw display teardown

> Reconstructed from the supplied SpinWin.exe. This is analysis documentation, not original source or Ghidra output. The companion C module is analysis-only and is not linked into the Android build.

## sub_0040D700 — restore display mode and release

The function returns immediately when the DirectDraw object at 0x008ECBA0 is null. Otherwise it performs these operations in order:

1. Calls DirectDraw vtable offset +0x4C, equivalent to RestoreDisplayMode.
2. Checks the surface pointer at 0x008ECF18. If nonzero, calls that surface's Release method at vtable offset +0x08, then clears both 0x008ECF18 and 0x008ECE80.
3. Calls Release on the DirectDraw object through vtable offset +0x08 and clears 0x008ECBA0.

The surface release and the clearing of both surface globals are inside the 0x008ECF18 condition. Consequently, if 0x008ECF18 is null but 0x008ECE80 is nonzero, this routine leaves the second surface pointer untouched. The clipper global at 0x008ECB90 is not modified here. All COM return values are ignored.

## sub_0040DA70 — broader DirectDraw shutdown

This function also returns immediately when 0x008ECBA0 is null. Otherwise:

1. If 0x008ECE80 is nonzero, releases that surface and clears the global.
2. If 0x008ECF18 is nonzero, calls SetClipper(NULL) through vtable offset +0x70, clears the clipper global at 0x008ECB90, releases the surface through vtable offset +0x08, and clears 0x008ECF18.
3. Releases the DirectDraw object and clears 0x008ECBA0.

The SetClipper(NULL) call is made whenever 0x008ECF18 is nonzero, even when the clipper global is already null. The code does not call RestoreDisplayMode in this routine. COM HRESULTs are ignored.

## Readable C reconstruction

The two functions are represented by spinwin_teardown_display_mode and spinwin_shutdown_directdraw in manual_c/spinwin_display_teardown.c. A single injectable callback records the original COM operation, interface token, and argument. This preserves call ordering while keeping the analysis module independent of Windows headers and DirectDraw.

The callback has no HRESULT return because neither guest routine branches on these call results. The host wrapper adds argument validation before it begins, but once started it follows the guest's pointer gates and cleanup order.

Build and run the isolated strict-C11 tests:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_display_teardown.c test_spinwin_display_teardown.c \
  -o test_spinwin_display_teardown
./test_spinwin_display_teardown
```

The eight tests cover both operation orders, the conditional surface cleanup in sub_0040D700, the unconditional clipper-detach request when the first surface exists, the no-DirectDraw early returns, and invalid host arguments. They do not invoke real COM interfaces or validate the Android HLE renderer.
