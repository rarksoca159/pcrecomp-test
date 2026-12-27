# Spin & Win — PRNG step, text-buffer copy and Escape gate

This note documents the next three consecutive PE routines after the frame-input group. The source is the supplied `SpinWin.exe`, cross-checked against the generated recomp instructions.

## `sub_0040F2B0` — advance the random generator

The function uses a 17-entry table of 64-bit values at `0x008ECCC8`. Its two indices are the DWORDs at `0x008ECD54` (current) and `0x008ECD58` (partner). For the current table entry, the function loads both halves; it does the same for the partner entry.

The update intentionally cross-mixes the halves:

```c
new_low  = ror32(current_high, 5)  + partner_high;
new_high = ror32(current_low, 13) + partner_low;
```

Both additions wrap at 32 bits. The new words replace the current table entry. Both indices count down; when a decrement becomes negative they wrap to 16. Thus they cycle independently through indices 16 down to 0.

The output double is assembled from `new_low` and the low 20 bits of `new_high`, with exponent bits set to `0x3FF`. The PE loads that double onto x87 ST(0), then subtracts the constant at `0x0041D448`. The original bytes at that address are `00 00 00 00 00 00 F0 3F`, exactly 1.0, so the result on ST(0) is in `[0,1)`.

The adapter is `runtime/win32hle/spinwin_random_step_entry.c`. It preserves ESI/EDI, returns the assembled high/low words in EAX/ECX, sets EDX to 16, advances the stack as a cdecl function, and pushes the generated fraction onto the x87 stack. It checks table indices and guest-memory ranges to prevent malformed HLE state from indexing outside the 17-entry table.

## `sub_0040F350` — optional text-buffer copy

The cdecl argument is a guest pointer. For a non-NULL pointer, the PE scans through the terminating NUL byte and copies the entire string, including NUL, to `0x008ECF4C`. It implements the copy as forward `REP MOVSD` followed by `REP MOVSB`; the total byte count includes the terminator.

On this path, EAX receives the byte count and ECX receives `byte_count & 3`; ESI and EDI are restored. On a NULL pointer, no bytes are copied and EAX/ECX remain unchanged. Both paths write `UINT32_MAX` to `0x008ED568`. The marker's exact data-structure meaning is not inferred here.

The adapter is `runtime/win32hle/spinwin_text_buffer_copy_entry.c`. It limits scans to 1 MiB and requires mapped source/destination memory before copying, avoiding the original raw pointer walk on malformed guest addresses.

## `sub_0040F3A0` — clear the Escape-to-quit gate

This routine has no arguments and performs one store: `DWORD [0x00424A14] = 0`. The WNDPROC at `0x0040F75E` reads this same DWORD after detecting Escape; a nonzero value enables the shutdown branch. The helper is called during initialization from `0x00414131`, so startup clears the Escape-to-quit gate.

The adapter is `runtime/win32hle/spinwin_escape_gate_entry.c`. It leaves registers and flags untouched and advances the guest stack by the cdecl return address.

## Regression coverage

The HLE selftest checks the exact rotate/add table update, independent index countdown and wrap, the x87 return value, string copy including the NUL terminator and NULL behavior, marker writes, and the Escape gate's one-DWORD clear with register/flag preservation.
