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
