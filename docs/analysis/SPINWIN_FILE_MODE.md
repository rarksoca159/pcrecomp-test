# Spin & Win — Win32 file-open mode parser

> Manual reconstruction from the supplied SpinWin.exe and the matching instruction-level recomp output. The common mode-string literal was verified directly in the PE data section.

## Call chain and the 0x40 argument

The image readers pass the same mode-string address, `0x004236AC`, through the shared stream wrapper:

1. `sub_004147CB` forwards the filename, mode-string pointer, and numeric selector `0x40` to `sub_004147AB`.
2. `sub_004147AB` obtains a stream-state object through `sub_004165FC`, then calls `sub_0041648C` with the filename, mode string, selector, and stream-state pointer.
3. `sub_0041648C` parses the leading C mode character and supported modifiers, then calls `sub_0041A756`.
4. `sub_0041A756` converts the parsed flags and share selector into the seven `CreateFileA` arguments and calls the IAT entry at `0x0041D050`.

**Correction:** the `0x40` passed by `sub_004147CB` is the CRT sharing selector (`_SH_DENYNO`), not a 64-byte buffer-size argument. The earlier buffer-size interpretation conflated the selector with the separate buffered-stream state.

## Leading modes and the plus modifier

The parser at `0x0041648C` initializes the mode flags as follows:

| Leading character | Parser flags | Access meaning | Creation meaning |
|---|---:|---|---|
| `r` | `0x000` | Read | Open existing |
| `w` | `0x301` | Write | Create or truncate |
| `a` | `0x109` | Write with append semantics | Open existing or create |

The `+` path clears the write-only/read-only selector bit and sets the read/write selector:

| Mode | Parser flags after `+` | Win32 desired access | Win32 creation disposition |
|---|---:|---|---|
| `r+` | `0x002` | `GENERIC_READ | GENERIC_WRITE` | `OPEN_EXISTING` |
| `w+` | `0x302` | `GENERIC_READ | GENERIC_WRITE` | `CREATE_ALWAYS` |
| `a+` | `0x10A` | `GENERIC_READ | GENERIC_WRITE` | `OPEN_ALWAYS` |

The opener maps the low two mode bits to access rights:

- `0` → `GENERIC_READ` (`0x80000000`).
- `1` → `GENERIC_WRITE` (`0x40000000`).
- `2` → `GENERIC_READ | GENERIC_WRITE` (`0xC0000000`).

For the creation bits in `mode_flags & 0x700`, the paths used by the leading modes map `0` to `OPEN_EXISTING` (`3`), `0x100` to `OPEN_ALWAYS` (`4`), `0x200` to `TRUNCATE_EXISTING` (`5`), and `0x300` to `CREATE_ALWAYS` (`2`). The additional parser branches include exclusive-create combinations; their use by the image pipeline is not established.

## CRT sharing selector to Win32 share mode

The third parser argument is the share selector. In `sub_0041A756`, its mapping is:

| CRT selector | Win32 `dwShareMode` |
|---:|---:|
| `0x10` | `0` |
| `0x20` | `FILE_SHARE_READ` (`1`) |
| `0x30` | `FILE_SHARE_WRITE` (`2`) |
| `0x40` | `FILE_SHARE_READ | FILE_SHARE_WRITE` (`3`) |

The image-stream wrapper supplies `0x40`, so its Win32 share mode is exactly `3`.

## Ordinary read-mode CreateFileA call

For the image pipeline's exact `rb` mode, the leading `r` character contributes parser flags `0`; the following `b` selects binary-stream behavior. The seven arguments observed at the call site are:

| CreateFileA argument | Value / meaning |
|---|---|
| `lpFileName` | Original filename pointer |
| `dwDesiredAccess` | `GENERIC_READ` (`0x80000000`) |
| `dwShareMode` | `3` (`FILE_SHARE_READ | FILE_SHARE_WRITE`) |
| `lpSecurityAttributes` | Pointer to a 12-byte structure |
| `dwCreationDisposition` | `OPEN_EXISTING` (`3`) |
| `dwFlagsAndAttributes` | `FILE_ATTRIBUTE_NORMAL` (`0x80`) for this plain read mode |
| `hTemplateFile` | `NULL` (`0`) |

The 12-byte `SECURITY_ATTRIBUTES` contains a null security descriptor and `bInheritHandle = TRUE` for the image pipeline's `rb` mode. The parser can alter inheritance and file attributes for other mode flags; this table describes the image reader's binary read-mode path.

The analysis-only adapter packages these values in `spinwin_win32_file_open_options_for_read()`. Its test checks access, sharing, disposition, attributes, template handle, security-attribute length, and handle inheritance. The adapter remains configurable for other modes.

## Recognized suffix characters

The parser also recognizes additional suffix characters. The uppercase and lowercase forms are distinct:

| Character | Parser-state change | Win32 effect or known role |
|---|---|---|
| `D` | Sets mode bit `0x40` | Adds `FILE_FLAG_DELETE_ON_CLOSE` (`0x04000000`) |
| `R` | Sets mode bit `0x10` | Adds `FILE_FLAG_RANDOM_ACCESS` (`0x10000000`) |
| `S` | Sets mode bit `0x20` | Adds `FILE_FLAG_SEQUENTIAL_SCAN` (`0x08000000`) |
| `T` | Sets mode bit `0x1000` | Adds `FILE_ATTRIBUTE_TEMPORARY` (`0x100`) |
| `b` | Sets mode bit `0x8000` in the high byte | Binary-stream mode flag |
| `t` | Sets mode bit `0x4000` in the high byte | Text-stream mode flag |
| `c` | Sets bit `0x4000` in the separate stream-state word | Stream-state option; downstream meaning not fully assigned |
| `n` | Clears bit `0x4000` in the separate stream-state word | Mutually exclusive with `c`; downstream meaning not fully assigned |

The parser keeps `b` and `t` mutually exclusive. It also prevents duplicate `+`, `D`, and `T` modifiers, treats `R` and `S` as mutually exclusive, and treats `c` and `n` as mutually exclusive. The `D`, `R`, `S`, and uppercase `T` mode bits are translated by `sub_0041A756` into the Win32 attribute/flag values shown above; the lowercase `b` and `t` flags remain in the CRT stream-mode state rather than changing the read-mode access/share/disposition mapping.

## Exact mode string recovered from the PE

The uploaded executable maps VA `0x004236AC` to file offset `0x000236AC` in `.data`. The bytes are `72 62 00`, which decode to the exact NUL-terminated string **`"rb"`**. This is binary read mode, not plain text read mode.

The same mode-string pointer is pushed by the BMP probe/loader, ILBM probe/loader, and GFX probe/loader call sites. The executable also contains a separate NUL-terminated **`"wb"`** string at VA `0x004236FC` (file offset `0x000236FC`), used by the settings-write path. These are distinct read and write mode strings.

The image backend therefore needs raw binary bytes. Its whole-file `ReadFile` loop does not perform text-mode CR/LF or Ctrl+Z conversion, which is consistent with the confirmed `"rb"` mode. It still does not recreate the original descriptor table, buffered stream's refill/consume behavior, or all CRT error-state details; those remain separate reconstruction work.
