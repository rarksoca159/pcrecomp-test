# Spin & Win — named resource descriptor constructor

## `sub_00411C20`

This routine registers a named resource descriptor in the map at
`0x008ED5F0`. The map helper at `0x0040CD50` finds or creates a unique key;
when the requested key is already present, it uses the original numeric-suffix
naming behavior before returning the new map entry.

The constructor then allocates a `0x24`-byte descriptor and stores its address
in the map entry at offset `+8`. Its eight cdecl arguments are:

| Argument | Use |
|---|---|
| 1 | Resource key passed to the map helper |
| 2 | Callback/function pointer stored at descriptor `+0` |
| 3 | Resource path duplicated with `0x004101F0`, then stored at `+4` |
| 4 | Copied to descriptor `+0x0C` |
| 5 | Copied to descriptor `+0x10` |
| 6 | Copied to descriptor `+0x14` |
| 7 | Copied to descriptor `+0x18` |
| 8 | Copied to descriptor `+0x1C` |

The constructor does not write descriptor offsets `+8` or `+0x20`; they
remain as provided by the allocator. If the map helper or descriptor allocation
fails, it returns null. Allocation failure is recorded in the map entry's
`+8` field, and path duplication is skipped.

The readable C implementation is in
`runtime/win32hle/spinwin_runtime_helpers_entry.c`. The generated recomp
body is replaced with an HLE stub. Tests cover the map context, allocation
size, path duplication, field placement, preserved registers/stack, and both
failure paths.
