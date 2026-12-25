# Spin & Win — `settings.bin` serialization

> Manual reconstruction from the supplied `SpinWin.exe` (PE32) and its instruction-level code. The notes identify the serialized field order and storage types, but most global variables do not yet have proven gameplay names. Address labels are therefore retained instead of guessing their meaning.

## Entry points and file mode

The settings reader begins at `0x00401A60`; the writer begins at `0x00401CA0`.

Both call the shared stream-open wrapper `sub_0040FB60` with the filename literal at `0x0042369C` (`"settings.bin"`):

- Reader: mode pointer `0x004236AC` → exact bytes `72 62 00` → `"rb"`.
- Writer: mode pointer `0x004236FC` → exact bytes `77 62 00` → `"wb"`.

The third open argument is zero in both call sites. The writer therefore opens the file in binary write mode, using the parser's `w` creation/truncation path; an existing file is replaced rather than appended to.

Observed log strings distinguish the paths:

| Address | Message |
|---|---|
| `0x004236B0` | `Begin Read Settings\n` |
| `0x00423674` | `No Settings File\n` |
| `0x00423688` | `Read Settings Done\n` |
| `0x00423700` | `Begin Write Settings\n` |
| `0x004236C8` | `Couldn't Write Settings\n` |
| `0x004236E4` | `Write Settings Done\n` |

The reader closes the stream through `sub_0040FB80` after loading. The writer does the same after serialization. An open failure branches to the corresponding log message; the reader explicitly sets global `0x008ED55C` to `0xFFFFFFFF` when the file is absent.

## Primitive stream helpers

The settings path uses distinct helpers for the different four-byte representations:

| Helper | Observed operation |
|---|---|
| `sub_0040FC50` | Read one 32-bit word. It byte-swaps when the stream's mode/endian flag is 1. |
| `sub_0040FF90` | Write one 32-bit word. It byte-swaps when that flag is 1. |
| `sub_0040FCC0` | Read one 32-bit IEEE-754 float into the x87 FPU, without the integer byte-swap path. |
| `sub_0040FD00` | Read one raw four-byte word, without the integer byte-swap path. |
| `sub_00410010` | Write one raw four-byte word, without the integer byte-swap path. |
| `sub_0040FE00` | Read bytes until and including a NUL terminator into the supplied destination. |
| `sub_00410060` | Write a C string byte-by-byte, including its NUL terminator. |

For `settings.bin`, the open call supplies mode/endian flag 0. Consequently the integer helpers do not take their swap branch, and the observed file representation is little-endian, matching the original x86 executable. The float and raw-word helpers also copy their four bytes directly.

The string helpers use NUL termination; they do not write a length prefix. The read helper has no destination-capacity argument and does not enforce a maximum string length.

## Serialized field order

The reader at `0x00401A60` and writer at `0x00401CA0` traverse the same fields in the same order. The table below records the destination/source global addresses used by the executable. The names are intentionally address-based: their semantic meanings have not been proven by this serialization routine alone.

| Order | Count | Representation | Global address or range |
|---:|---:|---|---|
| 1 | 13 | 32-bit integer-helper word | `0x008EAC50`, `0x008EA718`, `0x0041F5A0`, `0x008EAF50`, `0x008EAD1C`, `0x008EAC4C`, `0x0041F5A4`, `0x008EAD34`, `0x008EAD40`, `0x0041F5A8`, `0x0041F5AC`, `0x008EA740`, `0x0041F5B0` |
| 2 | 25 | 32-bit integer-helper words | `0x008EA7C4` through `0x008EA824`, stride 4 |
| 3 | 16 | 32-bit integer-helper words | `0x008EA75C` through `0x008EA798`, stride 4 |
| 4 | 5 | 32-bit float bit patterns | `0x0041F5B4`, `0x0041F5B8`, `0x008EAF58`, `0x0041F5BC`, `0x008EACE8` |
| 5 | 3 | Raw four-byte words | `0x008EA7C0`, `0x008EAD10`, `0x008ED55C` |
| 6 | 1 | 32-bit integer-helper word | `0x008ECCB0` |
| 7 | 16 | Raw four-byte words | `0x008EAF08` through `0x008EAF44`, stride 4 |
| 8 | 50 records | NUL-terminated string, then 32-bit integer-helper word | String slots start at `0x008EAF60`, stride 12; paired words start at `0x008EA608`, stride 4 |
| 9 | 25 | 32-bit integer-helper words | `0x008EAE14` through `0x008EAE74`, stride 4 |

The 50-record loop is implemented as batches of ten. It advances both pointers after every record and repeats until the integer pointer reaches `0x008EA6D0`, which establishes 50 records total. For record `i` (0–49), the reader stores the string at `0x008EAF60 + 12*i` and the following integer at `0x008EA608 + 4*i`. The writer emits the string at that slot, then the corresponding integer.

The 12-byte stride is the in-memory spacing between string slots, not a fixed on-disk string width. The helper reads/writes each string up to its NUL byte; the file does not contain a 12-byte padded string record or a length field.

## Size accounting

The numeric fields total 154 four-byte values:

- 13 + 25 + 16 integer-helper words before the floats;
- 5 floats;
- 3 raw words and 1 integer-helper word;
- 16 raw words;
- 50 paired record integers;
- 25 trailing integer-helper words.

That is **616 fixed bytes**, plus the bytes of the 50 NUL-terminated strings (including one NUL byte per string). Therefore, for valid strings, the serialized size is:

`616 + sum(strlen(string[i]) + 1, i = 0..49)`

No file header, magic value, explicit version, array-count field, string-length prefix, or checksum is emitted by the observed writer routine.

## Load-time post-processing

After reading the word at `0x0041F5AC`, the reader validates it against the inclusive range 0 through `0x000DBBA0` (900,000). A negative value or a value greater than 900,000 is replaced with zero.

After the stream is closed, the common reader epilogue also uses the float at `0x0041F5B4` in a calculation before returning. That is post-load behavior, not an extra field in the file.

When the file cannot be opened, the observed explicit fallback is `0x008ED55C = 0xFFFFFFFF`; the reader logs `No Settings File\n` and continues through its common epilogue. Other default values appear to be supplied elsewhere and are not assigned by this missing-file branch.

## Reconstruction boundaries

This analysis proves the stream format and field traversal, but not the gameplay meaning of each global or the intended valid range/content of every string. Do not rename the fields to settings such as volume, resolution, or difficulty without tracing their other read/write sites.

The string reader's lack of a destination bound is also significant: the executable trusts the contents of `settings.bin`. A safe standalone C reimplementation should preserve valid-file behavior while adding explicit bounds checks, but that hardening would be a deliberate safety improvement rather than a byte-for-byte reproduction of the original helper.

The analysis-only C model is available in [spinwin_settings_file.h](manual_c/spinwin_settings_file.h) and [spinwin_settings_file.c](manual_c/spinwin_settings_file.c), with a strict-C11 test in [test_spinwin_settings_file.c](manual_c/test_spinwin_settings_file.c). It reconstructs the byte layout with explicit host-side bounds checks; it is not linked into or substituted for the instruction-level Android runtime.
