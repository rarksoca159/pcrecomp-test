# Spin & Win window/startup reconstruction

Source: the Library copy of `SpinWin.exe`, image base `0x00400000`, plus the lifted
code at `recomp_0000_part06.c`.

## Recovered entries

- `sub_0040F630`: completes the display shutdown, displays the saved error buffer
  in a MessageBox titled `Error`, then posts `WM_QUIT`.
- `sub_0040F660`: the window procedure. It handles destroy, kill-focus,
  activation, paint, keyboard state transitions, the Escape exit gate, seven
  mouse messages, and the Android private touch-message range. Unhandled
  messages go to `DefWindowProcA`.
- `sub_0040F8A0`: constructs a 40-byte `WNDCLASSA`, loads the application icon
  and arrow cursor, registers it, adjusts the configured client rectangle,
  creates the window, shows/updates/focuses it, and hides the cursor in
  fullscreen mode.
- `sub_0040F9D0`: records the instance handle, loads optional startup settings,
  initializes timing and the game subsystems, creates the window, and starts
  the main loop.
- `sub_0040FA76`: is not an independent function prologue. It is the
  continuation of `WinMain` after its saved-register frame has been set up.
  Its readable C equivalent is `spinwin_run_message_loop()` inside the
  `sub_0040F9D0` replacement. The generated dispatch alias is intentionally
  left intact so code that enters the continuation still keeps the original
  stack-frame contract.

## Window procedure details

The keyboard array begins at `0x008ECD74`. WM_KEYDOWN and WM_SYSKEYDOWN set a byte to `1` and
reset the shared state word at `0x008ECE7C`; WM_KEYUP and WM_SYSKEYUP change
an existing state to `3`. Escape only initiates shutdown when the executable's gate at
`0x00424A14` is nonzero. The Android message IDs `0x8001` through `0x8003`
reuse the game's move/down/up pointer-control paths without synthesizing
Win32 mouse messages.

## Main loop details

The loop drains the Win32 message queue through Peek/Get/Translate/Dispatch.
When the application is inactive it waits for a message. Otherwise it runs the
original present/update sequence, then uses the high-resolution timer to keep
the frame interval at four milliseconds, sleeping only for the remaining
interval. A quit message returns its `wParam`; the game's exit flag performs
shutdown and closes the window.

## Validation

`spinwin_window_entry_selftest.c` covers message classification, the Escape
gate, and four-millisecond frame pacing, including timer wraparound. The
Android HLE source is included in the shared runtime build and CI selftest.
A physical Android device test is separate and is not implied by these tests.
