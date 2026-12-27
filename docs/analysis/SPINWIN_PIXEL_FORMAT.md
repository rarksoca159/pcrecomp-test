# Spin & Win pixel-format conversion

## `sub_00410200` — RGB to packed pixel

The PE routine reads four cdecl arguments in this order: red, green, blue,
then a format code. Its dispatch table at `0x0041028C` has only four supported
entries:

| Format code | PE target | Result |
| --- | --- | --- |
| `8` | `0x0041021B` | Constant `0x80` |
| `15` | `0x00410221` | RGB555 |
| `16` | `0x0041023E` | RGB565 |
| `24` | `0x0041025B` | Packed `RRGGBB` |
| `9`–`14`, `17`–`23`, `25`–`31` | `0x00410272` | Zero |
| `32` | invalid indirect jump | Table overrun target `0xF824078A` |
| below `8` or above `32` | `0x00410272` | Zero |

The 15-bit path masks the low byte of green with `0xF8`, places red in the
upper five bits, and adds arithmetic `blue >> 3`. The 16-bit path uses
`0xFC` for green and the corresponding 5:6:5 positions. The 24-bit path
performs the original sequence of two 32-bit left shifts and additions. The
mask instructions are `AND AL`, so they intentionally preserve the upper
24 bits of the green argument; the portable helper preserves that behavior
rather than silently narrowing its arguments.

The HLE entry restores the native cdecl stack contract: it pops only the
return address, leaving all four arguments for the caller. It also preserves
the native EAX/ECX/EDX clobbers and the flags from the final instruction on
each dispatch path.

The independent strict-C11 test covers the four supported encodings,
unsupported selector arithmetic, high green bits, arithmetic blue shifting,
and 32-bit overflow behavior. Format 32 is the boundary exception: the PE's
inclusive bounds check admits it, but the lookup byte at `0x004102A4` is
padding (`0x90`), so the indirect jump reads the invalid target `0xF824078A`.
The HLE wrapper preserves this malformed transfer as an unresolved tail call
rather than silently treating it as a normal zero pixel.

## Adjacent conversion routines

`sub_004102B0` is a separate callable conversion kernel. The code blocks at
`0x004103F4` and `0x004107EC` are internal branch/loop continuation targets
within that kernel, not independently called routines: the executable branches
to those addresses but contains no direct CALL to either. The split generator
also emits dispatcher entries for those addresses, so their lifted catalog
bodies are retained for dispatch compatibility; the normal control flow remains
inside the parent function's labels.

`sub_00410890` is another callable helper, reached by `sub_004102B0` for a
special conversion path. Both large conversion kernels remain in their
original lifted form for now. They are not replaced with speculative C; the
next reconstruction pass should continue with `sub_004102B0` and its helper
calls using the caller argument layouts and the original executable.
