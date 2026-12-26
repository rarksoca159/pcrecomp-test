# Spin & Win — frame Flip wrapper

This reconstructs sub_0040E9C0, the frame-present path.

The wrapper first checks guest global 0x008ECE80. If it is zero, the routine
returns without presenting. Otherwise it reads the primary surface interface
from 0x008ECF18, loads the COM vtable, and calls the method at vtable offset
+0x2C with arguments (this, NULL, 0). In the IDirectDrawSurface vtable this is
Flip.

The HRESULT policy is exact:
- DD_OK (0) ends the loop successfully.
- DDERR_WASSTILLDRAWING (0x8876021C) retries the same Flip call.
- Any other HRESULT returns immediately and is not retried.

The native adapter uses hle_call_guest on the function pointer fetched from
the guest vtable, rather than calling the named shim directly. It preserves
the original guest dispatch path, reports the final HRESULT in EAX, and
recreates the TEST/CMP flags used by the original return.

## Verification

- Strict-C11 retry-policy tests cover success, still-drawing, and other
  HRESULTs.
- The DirectDraw HLE selftest constructs a front/back surface pair, invokes
  the wrapper through the actual guest vtable, and verifies pixel storage is
  swapped. It also checks a non-retry HRESULT and the null-backbuffer no-op.
- GitHub Actions runs the host-side selftests. No Android APK or device test
  is implied.
