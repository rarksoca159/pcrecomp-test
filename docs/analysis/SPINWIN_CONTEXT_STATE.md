# Spin & Win context-state sentinel — `sub_0040EE20`

## Recovered behavior

This zero-argument cdecl helper performs one operation:

```c
*(uint32_t *)0x008ECB80 = UINT32_MAX;
```

It marks the shared context-state word with the all-bits-one sentinel. It does not call an imported API, modify any general-purpose register, or change arithmetic flags. Its epilogue is an ordinary `ret`; the guest stack advances by four bytes for the return address only.

## Call-site context

`sub_0040ADA0` calls this setter when its incoming context pointer is nonzero and calls `sub_0040EE30` when it is zero. It then stores that pointer at `0x008EC30C`. Related state predicates at `sub_0040EE40`, `sub_0040EE60`, and `sub_0040EE90` read the sentinel as a gate. The exact user-facing concept represented by the flag is not established by this routine alone, so the documentation keeps the neutral name *context-state sentinel*.

## Integration and validation

The generated body is replaced by `runtime/win32hle/spinwin_context_state_entry.c`. The HLE selftest reserves the guest global region, sets the word to zero, calls the adapter, and verifies the sentinel value, preserved guest registers and flags, and plain cdecl return behavior. It also repeats the call to verify idempotence.
