# Spin & Win context-state sentinel — `sub_0040EE20`

## Recovered behavior

These two zero-argument cdecl helpers manage the same context-state word:

```c
/* sub_0040EE20 */
*(uint32_t *)0x008ECB80 = UINT32_MAX;

/* sub_0040EE30 */
*(uint32_t *)0x008ECB80 = 0;
```

The first marks the shared state with the all-bits-one sentinel; the companion clears it. Neither calls an imported API, modifies any general-purpose register, or changes arithmetic flags. Both end in an ordinary `ret`; the guest stack advances by four bytes for the return address only.

## Call-site context

`sub_0040ADA0` calls this setter when its incoming context pointer is nonzero and calls `sub_0040EE30` when it is zero. It then stores that pointer at `0x008EC30C`. Related state predicates at `sub_0040EE40`, `sub_0040EE60`, and `sub_0040EE90` read the sentinel as a gate. The exact user-facing concept represented by the flag is not established by this routine alone, so the documentation keeps the neutral name *context-state sentinel*.

## Integration and validation

The generated bodies are replaced by `runtime/win32hle/spinwin_context_state_entry.c`. The HLE selftest reserves the guest global region, checks both values, verifies preserved guest registers and flags, checks plain cdecl return behavior, and repeats both operations to verify idempotence.
