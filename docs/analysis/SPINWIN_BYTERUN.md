# Spin & Win ILBM ByteRun decoder: sub_004113C0

## Recovered interface

The function is a cdecl routine with three arguments:

1. Destination buffer.
2. Compressed source buffer.
3. Number of destination bytes requested.

It returns the number of compressed source bytes consumed. The caller at
`0x0040BE26` pushes the output size, source pointer, and destination pointer
in that order before calling `0x004113C0`.

## Packet format recovered from the instructions

The control byte is unsigned:

- `0x00..0x7F`: copy the next `control + 1` bytes literally.
- `0x80..0xFF`: repeat the next byte `257 - control` times.

This is the executable's own ByteRun variant, not standard ByteRun1. In
particular, `0x80` repeats the next value 129 times; it is not a no-op.
`0xFF` repeats twice, and `0x7F` starts a 128-byte literal packet.

The source pointer advances over the control byte and the complete packet
payload. After each packet, the routine compares the destination pointer with
the requested end. It does not clip a packet to the remaining output length:
the final packet can write up to 128 bytes past that end. The readable helper
preserves that packet consumption and write behavior, requiring a 128-byte
destination guard. The live HLE wrapper checks the guard against the guest
mapping before it writes.

The original has no compressed-source-length parameter. The HLE adaptation
therefore validates every guest byte as it is read rather than guessing a
compressed length from the requested output size.

## Runtime integration

`spinwin_byterun.c` implements the packet loop with a byte-reader callback,
which allows both bounded standalone tests and byte-at-a-time guest-memory
validation. `spinwin_byterun_entry.c` replaces the generated function in the
Android HLE build, preserves EBP/EDI/ESI/EBX, returns the consumed byte count in
EAX, and records the final `SUB EAX, EBP` condition-code state.

## Tests

The strict-C11 helper tests cover literal packets, mixed literal/repeat
packets, repeat controls `0x80` and `0xFF`, the maximum 128-byte literal,
final-packet overrun, truncated input, and output-capacity rejection.

The guest-wrapper tests cover guest reads and writes, the 129-byte `0x80`
repeat, consumed-byte return values, register preservation, cdecl stack cleanup,
the recorded return flags, and invalid guest ranges.
