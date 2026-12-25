# Spin & Win source-level decompilation

## Why there are two different kinds of C output

The Android game currently builds from:

`android/app/src/main/cpp/reconstructed/c/recomp_0000_split/recomp_0000_part*.c`

Those files are **machine-code lifting output**, not source-level decompilation. They preserve x86 behaviour by modelling registers, flags, the guest stack, and memory operations. Reformatting or renaming those statements does not turn them into the original game logic.

The branch contains 879 recovered functions in `functions.json`. Most have address-based names such as `sub_00401000`; the original variable names, structures, comments, and source-file boundaries are not present in the executable.

For readable C-like pseudocode, run a real decompiler such as Ghidra against the original `SpinWin.exe`.

## Export one C file per function with Ghidra

The original game executable is intentionally not committed to this repository. Put a legally obtained copy at `input/SpinWin.exe` on your local checkout, or use another path in the command below.

From the repository root, run Ghidra's headless analyzer:

```sh
/path/to/ghidra/support/analyzeHeadless \
  /tmp/spinwin-ghidra-project SpinWin \
  -import input/SpinWin.exe \
  -scriptPath tools/ghidra \
  -postScript DecompileSplit.java decompiled/spinwin
```

The exporter creates:

- `decompiled/spinwin/functions/*.c` — one readable Ghidra pseudocode file per function, named with its address and symbol.
- `decompiled/spinwin/functions.json` — addresses, names, sizes, export status, file paths, and errors.
- `decompiled/spinwin/README.md` — a decompilation summary.

The script skips external/imported functions and records failures in the manifest instead of silently dropping them. The existing `DecompileAll.java` remains available when a single combined file is preferred.

## Turning pseudocode into editable game code

Ghidra pseudocode is a reverse-engineering aid, not the original source and not automatically a drop-in replacement for the Android build. Types, class layouts, calling conventions, global variables, and pointer arithmetic may still need correction.

A safe feature-development workflow is:

1. Use the address in `functions.json` and the call graph to locate the game behaviour.
2. Read the corresponding Ghidra function and inspect its strings, callers, callees, and global-memory references.
3. Give the function and its data meaningful names only after the behaviour is understood.
4. Reimplement or isolate that behaviour in normal C/C++ behind a small interface.
5. Keep the generated recomp files unchanged until the replacement has been checked against the working game.

This keeps the known-working recompilation intact while creating a separate, reviewable path toward editable game logic.

## Supplied executable and current execution limitation

The user has now supplied `SpinWin.exe` to the analysis session. Its PE32/i386 entry point is `0x00415264`, matching the entry point documented by the generated recomp output. Its SHA-256 is `67849b5d01c48402d2fc4920f864934466e2b45b60410abeb0669446f1d90df2`. The executable was analyzed in place and was not committed to this public repository; the repository's `input/` directory remains without the binary.

The initial manual recovery is recorded in [SPINWIN_ENTRYPOINT.md](analysis/SPINWIN_ENTRYPOINT.md). It identifies the startup wrapper at `0x00415264` and the WinMain-like game/message-loop routine at `0x0040F9D0`.

The current analysis environment has Java 21 but no Ghidra installation, and outbound downloads are unavailable. Therefore the full Ghidra pass and the per-function pseudocode files have **not** been generated here. The exporter is committed and ready to run in a local Ghidra installation against the supplied executable.


## Manual analysis already recovered

The current manual C-level findings are indexed in [docs/analysis/README.md](analysis/README.md). They cover the CRT entry point, WinMain-like message/frame loop, keyboard/mouse WNDPROC, frame-side input, DirectDraw presentation/recovery, and pointer hit-testing. A small standalone C module under `docs/analysis/manual_c/` converts several recovered interaction helpers into readable, testable C. These are analysis reconstructions, not Ghidra output or Android build inputs.
