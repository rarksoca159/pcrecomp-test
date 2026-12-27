# Spin & Win resource registry reset

## `sub_00412490` — clear resource registration counts

The routine clears five global counters and returns:

| Counter address | Reset value |
|---|---:|
| `0x008ED5C4` | `0` |
| `0x00917768` | `0` |
| `0x008ED5AC` | `0` |
| `0x008EEE98` | `0` |
| `0x008EEE88` | `0` |

The disassembly is a straight-line sequence: `xor eax,eax`, five stores of EAX, then `ret`. In particular, this routine does not free the backing arrays or call per-record cleanup. The next routine, `sub_004124B0`, consumes these registries and their corresponding arrays.

The HLE replacement preserves the original observable effects: all five counts become zero, EAX returns zero, the x86 TEST flags reflect zero, and the cdecl return advances ESP by four bytes.

## Verification

The focused self-test seeds each counter with a distinct nonzero value and verifies that all five are cleared. It also checks the zero return value, unchanged unrelated registers, no guest-helper calls, and the one-DWORD stack return.
