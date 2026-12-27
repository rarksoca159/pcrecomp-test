# Spin & Win context-state and input-state helpers

## Context-state and input-mask gate

Three helpers manage the shared context-state gate and its input mask:

```c
/* sub_0040EE20 */
*(uint32_t *)0x008ECB80 = UINT32_MAX;

/* sub_0040EE30 */
*(uint32_t *)0x008ECB80 = 0;

/* sub_0040EE40 */
uint32_t mask = *(uint32_t *)0x008ECE7C;
EAX = (*(uint32_t *)0x008ECB80 == 0) ? mask : 0;
ECX = mask;
```

The query is implemented by the original `neg` / `sbb` / `not` / `and` sequence. Any nonzero value in the context-state word suppresses the mask; zero passes the complete mask through. It leaves the final `AND EAX, ECX` flag operands visible to the caller.

## Input-state predicates

The input table starts at `0x008ECD74` and contains 256 bytes. The next two predicates take an index as their single cdecl argument and are both gated by the context-state word (`0x008ECB80`) and the active-input word (`0x008ED564`):

```c
/* sub_0040EE60 */
return (context_state == 0 && active_input == 0 &&
        input_state[index] == 1) ? -1 : 0;

/* sub_0040EE90 */
return (context_state == 0 && active_input == 0 &&
        (input_state[index] == 1 || input_state[index] == 2)) ? -1 : 0;
```

These return the original x86 boolean values, `0xFFFFFFFF` or `0`, rather than C's `1` or `0`. `sub_0040EE60` finishes with the assembly's `NEG` / `DEC` flag state; `sub_0040EE90` finishes with `OR EAX, 0xFFFFFFFF` for the true case and `XOR EAX, EAX` for the false case. Both use an ordinary cdecl `ret`.

The callers use these predicates while scanning input-state entries and comparing mapped key/input states. The byte values are kept literal in the reconstruction rather than assigning unproven user-facing names to the states.

## Input-state reset

`sub_0040EED0` clears 64 DWORDs (256 bytes) from `0x008ECD74`, then clears these nine DWORD globals:

- `0x008ECE7C`
- `0x008EE678`, `0x008EE67C`
- `0x008EEE90`, `0x008EEE94`
- `0x008ED554`
- `0x008ECEA8`
- `0x008ECB84`
- `0x008ECCB4`

It returns with `EAX = 0` and `ECX = 0`, restores `EDI`, and preserves the XOR-produced arithmetic-flag state. It is called during initialization and input-state teardown/reset paths.

## Integration and validation

All six helpers are implemented by `runtime/win32hle/spinwin_context_state_entry.c`; their generated bodies are replaced in `recomp_0000_part06.c`. HLE selftests cover both gate conditions, byte-state matching, exact x86 boolean values, flags, register preservation, the full 256-byte clear, all nine cleared globals, and cdecl stack behavior.
