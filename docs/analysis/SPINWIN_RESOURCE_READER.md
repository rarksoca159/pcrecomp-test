# Spin & Win file-stream and word-reader reconstruction

Source: the Library copy of `SpinWin.exe` and its original PE32 disassembly,
checked against `recomp_0000_part06.c`.

## Five consecutive entries

- `sub_0040FAED`: already reconstructed with the earlier WinMain/message-loop
  work. It is the in-frame update, render, exit-check, and four-millisecond
  pacing portion of the main loop, implemented by
  `spinwin_run_message_loop()` in `spinwin_window_entry.c`. It is not a
  separate setup function with an independent local frame.
- `sub_0040FB60`: opens a stream from the supplied path and mode strings by
  calling `0x004147CB`; it first records its third argument at
  `0x008ED57C`. At the observed WinMain call site, the values are
  `"log.txt"`, `"wb"`, and zero.
- `sub_0040FB80`: releases a generic stream descriptor through
  `0x00414755`, or, for tag `0x00101010`, closes the active stream handle
  through `0x004101E0` and clears `0x008ED578`.
- `sub_0040FBB0`: checks whether
  `read_position + requested_bytes` has passed `capacity - 8` using the
  original signed `JLE` boundary. If so, it increases capacity by
  `requested_bytes + 0x4000`, calls `0x004101C0` with the old handle and
  new capacity, and stores the returned handle.
- `sub_0040FBF0`: reads one 16-bit value. The raw-stream tag reads from
  `0x008ED574 + 0x008ED594` and advances the position by two. Other streams
  use `0x00414D74` to read two bytes into the argument slot. When
  `0x008ED57C == 1`, the original 32-bit `SHL EAX, 8` / `ADD EAX, ECX` sequence is used. It retains shifted upper-word bits rather than performing a masked 16-bit byte swap.

## Globals used

| Address | Recovered role |
| --- | --- |
| `0x008ED574` | Raw stream buffer base |
| `0x008ED578` | Active raw/growable stream handle |
| `0x008ED57C` | Stream format / byte-order mode |
| `0x008ED594` | Raw stream read position |
| `0x008ED598` | Current buffer capacity |

The lower-level file/stream helpers at `0x004147CB`, `0x00414755`,
`0x004101C0`, `0x004101E0`, and `0x00414D74` remain the original lifted
routines. The new HLE adapters express the four entry functions in readable C
while retaining those established helpers.

## Validation

`spinwin_resource_reader_entry_selftest.c` exercises buffer-growth boundaries,
32-bit capacity arithmetic, the original byte-order conversion, and the
raw-buffer 16-bit result rule. The Android CMake target includes the new HLE
source, and CI builds and runs its isolated strict-C11 test.


## Five typed and string readers (0x0040FC50–0x0040FE00)

The next five consecutive entry points are now expressed as readable HLE C
adapters in spinwin_resource_reader_entry.c:

- sub_0040FC50 reads one 32-bit integer. For ordinary stream descriptors,
  0x008ED57C == 1 reverses the four bytes after the read. The raw-buffer path
  reads the dword directly and does not run that conversion.
- sub_0040FCC0 reads four bytes as an IEEE-754 single-precision value and
  pushes it onto the guest x87 stack. The raw path loads the float directly
  from the buffer; the stream path uses the existing 0x00414D74 reader.
- sub_0040FD00 reads a 32-bit integer without the format-1 conversion.
  Its raw and generic-stream paths otherwise mirror the dword reader.
- sub_0040FD40 reads a NUL-terminated string into the original stack-local
  buffer and passes it to 0x004101F0. The latter delegates to 0x0041C4DC,
  which measures, allocates, and copies the string. Its allocated pointer is
  preserved in EAX and returned by this wrapper.
- sub_0040FE00 copies a NUL-terminated stream string, including its final
  zero byte, into the caller's destination. The generic-stream path reads one
  byte at a time through 0x00414D74; the raw path advances the shared buffer
  cursor directly.

The adapters retain the original cdecl stack behavior and preserve the
raw-stream sentinel 0x00101010. The isolated strict-C11 test now covers
four-byte byte reversal, 32-bit cursor wrap, and the byte-register behavior
used by the string readers, in addition to the previous buffer-growth and
16-bit tests. The 0x0040FE00 adapter includes a 1 MiB host-side stop guard for
malformed unterminated input; the PE routine itself has no explicit
destination-length argument.


## Five byte/block reader and dword writer entries (0x0040FE90–0x00410010)

The next five consecutive functions are now readable HLE C adapters:

- sub_0040FE90 reads a requested byte count into the destination. The raw
  path copies from the shared buffer and advances its cursor one byte at a
  time; the generic path delegates to fread-like helper 0x00414D74.
- sub_0040FEF0 reads one byte and replaces AL while preserving EAX's upper
  24 bits, in both raw and generic-stream cases.
- sub_0040FF30 reads a 16-bit word. The raw path reads directly and leaves
  EAX's upper word derived from the advanced cursor. The generic path swaps
  the low two bytes only when the stream format global at 0x008ED57C is 1;
  without conversion, the original upper 16 bits of the argument slot remain.
- sub_0040FF90 writes a 32-bit value. Raw streams grow the buffer through the
  existing growth helper before storing the value. Generic streams reverse
  all four bytes only in format-1 mode before calling fwrite-like helper
  0x00414E5C.
- sub_00410010 writes a 32-bit value without byte-order conversion. The raw
  path uses the same reserve-and-store behavior; generic streams pass the
  unmodified value to 0x00414E5C.

The selftest adds five checks for the generic word conversion result, including
preservation of the unconverted high word, reversible dword conversion, and
the byte-register semantics used by 0x0040FEF0. Combined resource-reader
selftests now contain 21 cases.


## String writer and relative-skip entries (0x00410060–0x00410170)

The next five consecutive entry points are now readable HLE C adapters:

- sub_00410060 writes a NUL-terminated string, including its final zero.
  Raw streams store directly through the active stream handle and advance
  0x008ED594 for every character. Generic streams call the original
  fwrite-like helper 0x00414E5C once per character, including the NUL.
- sub_004100F0 advances the current position by one byte for raw streams;
  generic streams call 0x00414F66 with a relative offset of one.
- sub_00410110 performs the same operation for two bytes.
- sub_00410140 performs the same operation for four bytes.
- sub_00410170 advances by the caller-supplied byte count.

The generic skip path preserves the original call convention to 0x00414F66:
(stream, byte_count, 1), where the final value selects a relative-to-current
position operation. The adapter deliberately delegates that behavior to the
original helper instead of treating it as a platform fseek call. Raw-stream
skips use 32-bit cursor arithmetic. Five additional tests cover the 1/2/4-byte
and arbitrary skip counts, including wraparound. The resource-reader suite
now contains 26 cases.


## Resource-manager wrappers and string duplication (0x004101A0–0x004101F0)

The next five entries are compact cdecl wrappers around existing PE helpers:

- sub_004101A0 forwards its one resource argument to 0x00414FF2. That helper
  supplies the global manager context at 0x0091885C to its lower-level path.
- sub_004101B0 forwards (resource, 1) to 0x00415066.
- sub_004101C0 forwards its two arguments unchanged to 0x004150E3.
- sub_004101E0 forwards its resource pointer to 0x00415203, then restores
  that pointer into ECX as the original POP ECX epilogue does.
- sub_004101F0 duplicates a NUL-terminated string through 0x0041C4DC and
  returns the helper's pointer in EAX.

These wrappers intentionally retain the original helper implementations
instead of guessing new allocator semantics from their thin call sites. The
shared adapter ABI helper models the cdecl RET stack effect: the return
address is consumed, while the caller-owned arguments remain on the stack.
Three strict-C11 tests cover the ordinary, multi-argument, and wraparound
stack-pointer cases. The resource-reader suite now contains 29 cases.
