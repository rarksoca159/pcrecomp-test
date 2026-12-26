# Spin & Win input-state reset (`sub_0040EED0`)

## Recovered operation

`sub_0040EED0` is a void reset routine. It preserves `EDI`, sets `EAX` to zero, and performs these writes in order:

1. `ECX = 0x40`, `EDI = 0x008ECD74`, then `rep stosd` with `EAX = 0`. This clears 64 DWORDs, exactly 256 bytes (`0x100`) beginning at `0x008ECD74`.
2. Writes a zero DWORD to each of these separate globals:

   - `0x008ECE7C`
   - `0x008EE678`
   - `0x008EEE90`
   - `0x008EE67C`
   - `0x008EEE94`
   - `0x008ED554`
   - `0x008ECEA8`
   - `0x008ECB84`
   - `0x008ECCB4`

3. Restores `EDI` and returns.

The 256-byte table is also accessed by the neighboring key-query routines as a byte array indexed by virtual-key code. Existing input code confirms the state convention: key-down writes `1`, the frame pass changes `1` to `2`, key-up changes a nonzero entry to `3`, and the frame pass changes `3` to `0`. This reset clears every entry, not just the currently recognized keyboard keys.

The nine additional globals are modeled by address only. This extraction does not assign semantic names to them because their exact meanings are not established by this routine alone.

## C reconstruction

`spinwin_input_reset` takes a host-side state view, clears the 256 key-state bytes, and zeros the nine address-named DWORD fields. It does not modify any other state. The null-pointer guard is a host-adapter safety behavior; the original guest routine writes to fixed mapped addresses.

The extraction is analysis-only. It is not wired into the Android runtime and does not change the generated recomp output.

## Evidence

- Original PE: Library `SpinWin.exe`, guest address `0x0040EED0`.
- Generated recomp translation: `recomp_0000_part06.c`, function `sub_0040EED0`.
- Neighboring input behavior: `sub_0040EE60`, `sub_0040EE90`, `sub_0040F000`, and the existing `spinwin_win32_input` / `spinwin_interaction` modules.
- The handwritten C mirrors the byte-count and all nine explicit DWORD writes; it intentionally does not give the globals speculative meanings.

## Test

Build with strict C11:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic \
  spinwin_input_reset.c test_spinwin_input_reset.c \
  -o test_spinwin_input_reset
./test_spinwin_input_reset
```
