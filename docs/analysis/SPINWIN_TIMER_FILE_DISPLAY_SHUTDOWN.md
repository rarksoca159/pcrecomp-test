# Spin & Win — timer, file enumeration, display transition and shutdown

These five consecutive routines were reconstructed from the PE32 executable at image base `0x00400000`, cross-checked against the generated recomp instructions, and integrated as readable C adapters.

## `sub_0040F3B0` — high-resolution elapsed milliseconds

The routine initializes `QueryPerformanceFrequency` through IAT `0x0041D0D8` and records an initial `QueryPerformanceCounter` at `0x008ECE98`. The 64-bit frequency is stored at `0x008ECB98`, and the one-shot flag at `0x00424A18` is cleared after initialization.

On subsequent calls it obtains the current 64-bit counter, subtracts the baseline, multiplies the wrapped 64-bit delta by 1000, and divides by the stored frequency. The 64-bit quotient is returned in EDX:EAX. When frequency initialization fails, it returns `timeGetTime` instead. ESI is preserved and the routine returns cdecl.

Implementation: `runtime/win32hle/spinwin_timer_entry.c`.

## `sub_0040F440` — begin file enumeration

The arguments are a search pattern and a pointer to the game's result record. It calls `FindFirstFileA` with a 0x140-byte `WIN32_FIND_DATAA` temporary and stores the resulting handle at `0x008ECF20`.

The compact output begins with a DWORD that is -1 when `dwFileAttributes` has `FILE_ATTRIBUTE_DIRECTORY` (0x10), otherwise zero. The NUL-terminated `cFileName` is copied immediately after that DWORD. EAX is -1 on success and zero on failure.

## `sub_0040F4B0` — advance file enumeration

The argument is the output record pointer. It calls `FindNextFileA` using the stored handle and produces the same compact record. It returns -1 when another item is available and zero when enumeration ends. It does not close the handle; the caller retains that responsibility.

Implementation for both enumeration routines: `runtime/win32hle/spinwin_file_enumeration_entry.c`.

## `sub_0040F520` — display-mode transition

The cdecl arguments are target bits-per-pixel and the raw target mode flag. It pauses FMOD selector -1000 with -1, releases mode-dependent surface references, and tears down the existing display path. Fullscreen teardown restores the display mode. Windowed teardown saves the first two LONGs from `GetWindowRect` into `0x00424A0C` and `0x00424A10` before releasing the windowed surfaces.

It writes the requested values to `0x008ECCB0` and `0x008ED55C`, then calls the fullscreen or windowed setup helper. After setup it compares the saved raw mode DWORD with the final mode value and changes cursor visibility only when those raw values differ. It then performs the post-setup cleanup/input reset and resumes FMOD selector -1000 with zero.

Implementation: `runtime/win32hle/spinwin_display_transition_entry.c`.

## `sub_0040F5D0` — shutdown and optional URL launch

The routine restores saved system parameters, invokes the wider cleanup sequence, and returns to windowed mode at 24 bpp when the current mode flag is nonzero. It releases the 64-entry surface-record pool and chooses the matching final DirectDraw teardown helper.

When byte `0x008ECF4C` is nonzero, it calls `ShellExecuteA` with the game HWND, the text buffer at `0x008ECF4C`, the directory pointer at `0x008ED56C`, and show command 1. An empty text buffer skips the import.

Implementation: `runtime/win32hle/spinwin_display_transition_entry.c`.

## Regression coverage

The DirectDraw HLE selftest checks one-shot QPF/QPC timer initialization and monotonic reads; first/next file enumeration and the end-of-search result; both display transition directions, cursor arguments, saved window origin and FMOD pause/resume parameters; and shutdown cleanup plus the conditional `ShellExecuteA` arguments. The mode-transition test replaces platform/game helpers with test doubles, so it validates the recovered orchestration rather than the actual Android display mode.

A device run on Android is not part of this CI test.
