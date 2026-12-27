# Spin & Win runtime helpers: sub_00411420–sub_00411530

This batch reconstructs the next ten consecutive entry points in PE address
order. The generated instruction bodies are replaced by Android HLE C
implementations and portable helper functions.

## Function-by-function recovery

1. **sub_00411420 — configuration lookup wrapper.** Opens a configuration
   source through `sub_0040FB60` using the constants at `0x00424C84` and
   `0x00424C8C`. If the handle is nonzero, it queries key `0x0042480C`
   using the function's first argument as the default, then closes the handle
   through `sub_0040FB80`.
2. **sub_00411460 — point distance.** Reads four single-precision arguments
   `x1, y1, x2, y2`, computes `sqrt((x1-x2)^2 + (y1-y2)^2)`, and leaves the
   result on the shared x87 stack.
3. **sub_00411490 — point angle.** Computes the point-to-point vector and
   leaves its x87 angle result. The operand order from `FPATAN` is
   `atan2(x2-x1, y2-y1)` (angle measured from the vertical axis).
4. **sub_004114D0 — table A setup.** Clears its 0x18-byte global control
   object, then registers `sub_00411500` as its cleanup callback.
5. **sub_004114E0 — table A initializer.** Clears six DWORDs at `0x00917728`.
6. **sub_004114F0 — table A callback registration.** Registers
   `sub_00411500` with the executable's callback dispatcher.
7. **sub_00411500 — table A cleanup.** Frees each record payload referenced by
   the first DWORD of each 0x10-byte record, frees the record array, and
   clears the count (`+4`), capacity (`+8`), and array pointer (`+0x14`).
8. **sub_00411510 — table B setup.** Clears its 0x18-byte global control
   object, then registers `sub_00411540` as its cleanup callback.
9. **sub_00411520 — table B initializer.** Clears six DWORDs at `0x00917748`.
10. **sub_00411530 — table B callback registration.** Registers
    `sub_00411540` with the executable's callback dispatcher.

The registered callback at `0x00411540` is the next function in address order
and remains in its generated form; it applies the same cleanup routine to the
second control object.

## Tests

The strict-C11 helper tests validate Euclidean distance and the x87
`FPATAN` operand order. The guest HLE tests cover configuration open/query/
close ordering, default-value forwarding, x87 result-stack updates, both table
initializers, callback registration targets, per-record freeing, table freeing,
and clearing only the recovered fields.
