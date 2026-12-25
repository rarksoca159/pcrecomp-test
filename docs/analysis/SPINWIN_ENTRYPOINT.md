# Spin & Win — first manual decompilation notes

> Status: static analysis of the supplied `SpinWin.exe` and the matching generated recomp output. This is an annotated reconstruction, **not Ghidra output and not a drop-in replacement source file**. Names marked “inferred” are not recovered original symbols.

## Input verification

The supplied `SpinWin.exe` matches the executable identity expected by this branch:

| Property | Observed value |
|---|---|
| Format | PE32, Intel i386, Windows GUI |
| File size | 156 KB |
| SHA-256 | `67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2` |
| PE timestamp | 2004-12-14 08:39:18 UTC |
| Linker version | 6.0 |
| Image base | `0x00400000` |
| Entry point | `0x00415264` |

The entry point agrees with `reconstructed/README-SpinWin-C-output.md` and the function catalog. The branch already contains a recovered function record for `sub_00415264` (235 bytes, 75 instructions, 6 basic blocks).

The executable was analyzed in place and was **not** added to the public repository.

## First recovered function: entry-point startup

Address `0x00415264` is a startup wrapper, not the main game logic. Its behavior and call order are consistent with a Microsoft Visual C++ runtime startup routine:

1. Call `GetVersion()` and save the major/minor/build components into runtime globals.
2. Initialize the process heap through `sub_0041825F(0)`. That helper calls `HeapCreate`; if heap creation fails, the caller enters a fatal-startup path.
3. Initialize the C runtime file-descriptor table through `sub_00419516()`. The function allocates a table, initializes 32 eight-byte entries, then calls `GetStartupInfoA` and inspects inherited standard-handle information.
4. Save `GetCommandLineA()` and initialize environment/program information. The helpers call `GetEnvironmentStringsW`, `GetEnvironmentStringsA`, `WideCharToMultiByte`, and `GetModuleFileNameA`.
5. Call `GetStartupInfoA()`. If `STARTF_USESHOWWINDOW` is set, use `wShowWindow`; otherwise use `SW_SHOWDEFAULT` (10).
6. Call `GetModuleHandleA(NULL)`, then call `sub_0040F9D0` using the four-argument WinMain calling pattern: instance handle, null previous-instance handle, command-line tail, and show command.
7. Pass the result through runtime exit/cleanup helpers.

The command-line helper `sub_00419086` starts from the saved command line, skips the executable name (including a quoted executable path), skips separating whitespace, and returns the first argument position. This is the usual operation needed to supply WinMain's `lpCmdLine` rather than the full raw command line.

### Annotated C-shaped reconstruction

The following is the readable control-flow summary of `sub_00415264`. It intentionally leaves internal CRT helpers named by address where their exact semantics have not yet been proven.

```c
/* Inferred name: WinMainCRTStartup
 * Original symbol name is not present in the PE.
 */
int WINAPI WinMainCRTStartup(void)
{
    DWORD version = GetVersion();

    runtime_os_major = LOBYTE(version);
    runtime_os_minor = HIBYTE(version);
    runtime_os_build = HIWORD(version);

    if (!sub_0041825F(0)) {
        sub_0041537F(0x1C); /* fatal runtime-startup path */
    }

    sub_00419516();                 /* inferred: initialize CRT file table */
    runtime_command_line = GetCommandLineA();

    runtime_environment_init();     /* inferred; includes Unicode fallback */
    runtime_program_info_init();    /* inferred; calls GetModuleFileNameA */
    runtime_argument_or_env_init(); /* inferred; parses CRT strings */
    sub_00415857();                 /* remaining runtime callback setup */

    STARTUPINFOA startup_info = {0};
    GetStartupInfoA(&startup_info);

    char *lpCmdLine = sub_00419086();
    int show_command =
        (startup_info.dwFlags & STARTF_USESHOWWINDOW)
            ? startup_info.wShowWindow
            : SW_SHOWDEFAULT;

    HINSTANCE instance = GetModuleHandleA(NULL);

    /* sub_0040F9D0 is the game-facing WinMain-like routine. */
    int result = sub_0040F9D0(
        instance,
        NULL,
        lpCmdLine,
        show_command
    );

    sub_00415884(result); /* inferred: runtime exit processing */
    /* Additional cleanup follows in sub_00418F02. */
    return result;
}
```

The code above is deliberately labeled as an inference. For example, the exact purpose of `sub_00415857`, `sub_00415884`, and the final object/cleanup call still needs the Ghidra decompiler and inspection of their callers/callees.

## Main game routine: `sub_0040F9D0`

This routine is a much better starting point for game-feature recovery than the entry point. Its body:

- calls several initialization routines and initializes game globals;
- checks runtime/game-state globals and chooses different setup paths;
- obtains the imported `PeekMessageA`, `TranslateMessage`, and `DispatchMessageA` functions;
- enters a Windows message-pump loop using `PeekMessageA` / `GetMessageA`;
- dispatches window messages and performs additional per-loop state/timing work;
- has a four-argument callee-cleanup return (`ret 0x10`), consistent with the WinMain-style call site.

Its callees around `0x0040Dxxx`, `0x0040Exxx`, `0x00413Fxx`, and `0x00414xxx` are the next useful targets for understanding game initialization, input, drawing, and frame processing. They should be named only after their data accesses and API calls are traced.

## What remains necessary for full source-level decompilation

The 879-function recomp output is still instruction-level lifting. The per-function Ghidra exporter is in `tools/ghidra/DecompileSplit.java`; it must be run against this executable to obtain higher-level C pseudocode for all discovered functions.

Ghidra is not installed in the current execution environment, and outbound downloads are unavailable here, so the full Ghidra pass could not be run in this session. Do not treat the C-shaped summary above as a replacement for that pass. The next decompilation pass should begin with `sub_0040F9D0` and its direct callees, then continue through rendering, input, resource loading, and game-state functions.
