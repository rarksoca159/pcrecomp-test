# Spin & Win text measurement: `sub_0040EB80`

## Recovered interface

```c
uint32_t sub_0040EB80(const char *text,
                      const char *font_face,
                      uint32_t point_size);
```

The routine measures text against the active DirectDraw backbuffer and returns
`SIZE.cx` (the text width) in EAX. It does not call `TextOutA` and does not
change backbuffer pixels.

## Recovered sequence

1. Read the active backbuffer at `0x008ECE80` and obtain its DC through the
   `IDirectDrawSurface::GetDC` vtable slot at `+0x44`.
2. Read vertical DPI using `GetDeviceCaps(hdc, LOGPIXELSY=90)`.
3. Calculate the pixel height as `MulDiv(point_size, dpi_y, 72)`.
4. Create a normal-weight font with `CreateFontA`: zero width/escapement/
   orientation, weight 400, no italic/underline/strikeout, charset 0,
   output precision 6, clip precision 0, quality 3, pitch/family 2, and the
   caller-supplied face name.
5. Select the font, calculate the NUL-terminated string length, and call
   `GetTextExtentPoint32A(hdc, text, length, &size)`.
6. Restore the previous font, delete the temporary font, and release the DC
   through the backbuffer's `ReleaseDC` vtable slot at `+0x68`.
7. Return `size.cx`. The original function uses cdecl stack cleanup: the
   caller removes its three arguments.

## Integration and test

The live HLE adapter is
`runtime/win32hle/spinwin_text_measure_entry.c`. The DirectDraw self-test
compares its return value with an independent sequence of the same GDI calls,
checks the DC release and cdecl stack result, and verifies that measurement
leaves surface pixels unchanged.
