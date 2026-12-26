#include "spinwin_directdraw_create_surface.h"
#include <stddef.h>
_Static_assert(sizeof(SpinWinCreateSurfaceDesc) == 0x6CU,
               "CreateSurface descriptor must remain 0x6C bytes");
_Static_assert(offsetof(SpinWinCreateSurfaceDesc, caps) == 0x68U,
               "DDSURFACEDESC.ddsCaps.dwCaps must remain at +0x68");
uint32_t spinwin_directdraw_create_surface_adapter(
    void *context, SpinWinCreateSurfaceDesc *descriptor,
    uint32_t *surface_interface_out)
{
    const SpinWinDirectDrawCreateSurfaceBackend *backend =
        (const SpinWinDirectDrawCreateSurfaceBackend *)context;
    if (backend == NULL || backend->directdraw_interface == 0U ||
        backend->invoke == NULL || descriptor == NULL ||
        surface_interface_out == NULL ||
        descriptor->size != sizeof(*descriptor))
        return SPINWIN_DDERR_INVALIDPARAMS;
    return backend->invoke(
        backend->context, backend->directdraw_interface,
        SPINWIN_IDIRECTDRAW_CREATESURFACE_VTABLE_OFFSET,
        descriptor, surface_interface_out, 0U);
}
