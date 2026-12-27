# Spin & Win — named resource descriptor lifecycle

## `sub_00411C20` — create a descriptor

This routine registers a named resource descriptor in the map at
`0x008ED5F0`. It asks `sub_0040CD50` to find or create a unique map key,
allocates a `0x24`-byte descriptor, and stores its address in the map entry
at offset `+8`.

The eight cdecl arguments are consumed as follows:

| Argument | Use |
|---|---|
| 1 | Resource key passed to the map helper |
| 2 | Callback pointer stored at descriptor `+0` and `+0x10` |
| 3 | Resource path duplicated through `0x004101F0` into `+4`; original pointer stored at `+0x14` |
| 4 | Descriptor value copied to `+0x0C` and `+0x18` |
| 5–7 | Not read by this routine |
| 8 | Stored at descriptor `+0x1C` |

The map helper at `0x0040CD50` returns with `RET 4`. That stack cleanup is
important: it shifts the later argument reads. Descriptor offsets `+8` and
`+0x20` are not written by the constructor. If the map helper or descriptor
allocation fails, it returns null; allocation failure is also recorded as a
null pointer at map-entry offset `+8`.

## `sub_00411C90` — release the named-resource map

The cleanup routine walks the map-D record array at `0x008ED604`. For each
16-byte record, it reads the descriptor pointer at record offset `+8`. When
present, it frees the duplicated path at descriptor offset `+4` and clears
that field. It then frees the map key at record offset `+0` (the original
routine calls the free wrapper even for a null key) and clears the key slot.

Finally it calls `sub_0040CE90`, which frees the now-empty record slots and
the backing array, then resets the map count, capacity, and array pointer at
table offsets `+4`, `+8`, and `+0x14`. The descriptor allocation itself is
not freed by this routine.

Both readable C implementations are in
`runtime/win32hle/spinwin_runtime_helpers_entry.c`; their lifted bodies are
replaced with HLE stubs. Tests cover constructor field layout, failure paths,
path/key release order, null entries, table reset, and register/stack
preservation.
