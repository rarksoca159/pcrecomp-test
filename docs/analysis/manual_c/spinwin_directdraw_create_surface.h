#ifndef SPINWIN_DIRECTDRAW_CREATE_SURFACE_H
#define SPINWIN_DIRECTDRAW_CREATE_SURFACE_H
#include "spinwin_surface_pool.h"
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SPINWIN_IDIRECTDRAW_CREATESURFACE_VTABLE_OFFSET UINT32_C(0x18)
#define SPINWIN_DDERR_INVALIDPARAMS UINT32_C(0x80070057)
typedef uint32_t (*SpinWinDirectDrawVtableInvokeFn)(
    void *context, uint32_t this_interface, uint32_t vtable_byte_offset,
    const SpinWinCreateSurfaceDesc *descriptor,
    uint32_t *surface_interface_out, uint32_t outer_unknown);
typedef struct SpinWinDirectDrawCreateSurfaceBackend {
    uint32_t directdraw_interface;
    SpinWinDirectDrawVtableInvokeFn invoke;
    void *context;
} SpinWinDirectDrawCreateSurfaceBackend;
uint32_t spinwin_directdraw_create_surface_adapter(
    void *context, SpinWinCreateSurfaceDesc *descriptor,
    uint32_t *surface_interface_out);
#ifdef __cplusplus
}
#endif
#endif
