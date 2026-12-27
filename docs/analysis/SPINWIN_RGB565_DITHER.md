# Spin & Win RGB565 dithering

Recovered from SpinWin.exe at sub_00410CB0 (0x00410CB0), the six-argument cdecl sibling to the RGB555 converter at 0x00410890.

## Interface

Arguments are destination buffer, destination pitch in pixels, source RGB24 buffer, source pitch in pixels, width, and height. Source pixels are three-byte RGB triples. Destination pixels are little-endian RGB565 words.

## Recovered differences from RGB555

The routine retains the same two rolling padded channel rows, 12-bit fixed-point input, alternating left-to-right/right-to-left scan, clamp range 0..0xFF0, and 5/16 plus 3/16 error diffusion.

The red and blue channels remain five bits, quantized with mask 0xF80. The green channel is six bits, quantized with mask 0xFC0. The packed output is:
- Red: (red & 0xF80) << 4
- Green: (green & 0xFC0) >> 1
- Blue: (blue & 0xF80) >> 7

This produces the little-endian 5-6-5 layout. The reconstruction shares the common diffusion core with RGB555 while supplying the original green mask and output shifts.

## Integration

spinwin_rgb565_dither_entry.c replaces the guest entry at 0x00410CB0. It validates the six stack arguments and both guest-memory ranges, preserves EBX/EBP/ESI/EDI, and models the original ADD ESP, 0x18; RET cdecl epilogue.

The generated sub_00410CB0 body is replaced with a marker comment. Its internal continuation labels are retained.

## Tests

The strict-C11 tests cover red, green, blue and white channel packing, row padding, invalid pitches, and null input. Android device output has not yet been checked.
