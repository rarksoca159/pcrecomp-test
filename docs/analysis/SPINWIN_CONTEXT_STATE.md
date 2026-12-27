# Spin & Win context-state and input-mask gate

## Recovered behavior

Three adjacent helpers manage and query the input-processing gate:

```c
/* sub_0040EE20 */
*(uint32_t *)0x008ECB80 = UINT32_MAX;

/* sub_0040EE30 */
*(uint32_t *)0x008ECB80 = 0;

/* sub_0040EE40 — EAX result, with ECX receiving the mask */
uint32_t input_mask = *(uint32_t *)0x008ECE7C;
EAX = (*(uint32_t *)0x008ECB80 == 0) ? input_mask : 0;
ECX = input_mask;
```

The query is implemented by the original `neg` / `sbb` / `not` / `and` sequence. Any nonzero value in the context-state word suppresses the mask; zero passes the complete mask through. The final `and eax, ecx` sets the returned arithmetic-flag state. All three routines use a plain `ret`; `sub_0040EE20` and `sub_0040EE30` preserve the GPRs and flags, while `sub_0040EE40` changes only EAX, ECX, and the flags.

## Call-site context

`sub_0040ADA0` sets or clears the context-state sentinel according to whether its incoming context pointer is nonzero. The query at `sub_0040EE40` is used by two input-processing paths: one checks the mask before scanning the per-input state bytes at `0x008ECD74`; another uses it as a gate before a deferred context transition. The mask is cleared during input-state cleanup and set to all ones when an input-state byte is marked, so it acts as a coarse input-state activity mask. The precise higher-level meaning of the context sentinel is not established by these routines alone.

## Integration and validation

The generated bodies are replaced by `runtime/win32hle/spinwin_context_state_entry.c`. The HLE selftest verifies the sentinel set/clear operations, both branches of the mask gate, ECX/EAX results, preserved registers, final AND flags, and plain cdecl return behavior.
