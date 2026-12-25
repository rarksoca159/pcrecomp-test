#include "spinwin_surface_access.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(SpinWinSurfaceRect) == 0x10U,
               "DirectDraw RECT must contain four 32-bit LONG values");
_Static_assert(sizeof(SpinWinSurfaceDesc) == 0x6CU,
               "SpinWin uses a 0x6C-byte DDSURFACEDESC");
_Static_assert(offsetof(SpinWinSurfaceDesc, pitch) == 0x10U,
               "DDSURFACEDESC.lPitch must remain at +0x10");
_Static_assert(offsetof(SpinWinSurfaceDesc, surface_memory) == 0x24U,
               "DDSURFACEDESC.lpSurface must remain at +0x24");

static int32_t add_i32_wrap(int32_t left, int32_t right)
{
    uint32_t bits = (uint32_t)left + (uint32_t)right;
    int32_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

uint32_t spinwin_lock_surface_rect(
    const SpinWinSurfaceRecord *record,
    int32_t x,
    int32_t y,
    int32_t width,
    int32_t height,
    const SpinWinSurfaceAccessBackend *backend,
    SpinWinSurfaceLockOutcome *outcome)
{
    SpinWinSurfaceLockOutcome local;
    SpinWinSurfaceRect rect;
    uint32_t hresult;

    memset(&local, 0, sizeof(local));
    local.desc.size = SPINWIN_DDSURFACEDESC_SIZE;
    if (outcome != NULL) {
        *outcome = local;
    }

    if (record == NULL || record->guest_surface_interface == 0U ||
        backend == NULL || backend->lock == NULL) {
        return 0U;
    }

    rect.left = x;
    rect.top = y;
    rect.right = add_i32_wrap(x, width);
    rect.bottom = add_i32_wrap(y, height);

    for (;;) {
        hresult = backend->lock(
            backend->context,
            record->guest_surface_interface,
            &rect,
            &local.desc,
            0U,
            0U);
        ++local.attempts;
        local.hresult = hresult;

        if (hresult == 0U) {
            if (outcome != NULL) {
                *outcome = local;
            }
            return local.desc.surface_memory;
        }

        if (hresult != SPINWIN_DDERR_WASSTILLDRAWING) {
            if (outcome != NULL) {
                *outcome = local;
            }
            return 0U;
        }
    }
}

int32_t spinwin_get_surface_pitch_pixels(
    const SpinWinSurfaceRecord *record,
    int32_t bits_per_pixel,
    const SpinWinSurfaceAccessBackend *backend,
    uint32_t *hresult)
{
    SpinWinSurfaceDesc desc;
    int32_t bytes_per_pixel;
    uint32_t result;

    if (hresult != NULL) {
        *hresult = UINT32_C(0x80070057);
    }
    if (record == NULL || record->guest_surface_interface == 0U ||
        backend == NULL || backend->get_surface_desc == NULL) {
        return 0;
    }

    memset(&desc, 0, sizeof(desc));
    desc.size = SPINWIN_DDSURFACEDESC_SIZE;
    result = backend->get_surface_desc(
        backend->context, record->guest_surface_interface, &desc);
    if (hresult != NULL) {
        *hresult = result;
    }

    /* The guest helper assumes a valid display depth and a successful desc. */
    if (bits_per_pixel > INT32_MAX - 7 || bits_per_pixel < 1) {
        return 0;
    }
    bytes_per_pixel = (bits_per_pixel + 7) / 8;
    if (bytes_per_pixel == 0) {
        return 0;
    }
    return desc.pitch / bytes_per_pixel;
}

void spinwin_unlock_surface(
    const SpinWinSurfaceRecord *record,
    const SpinWinSurfaceAccessBackend *backend)
{
    if (record == NULL || record->guest_surface_interface == 0U ||
        backend == NULL || backend->unlock == NULL) {
        return;
    }

    (void)backend->unlock(
        backend->context, record->guest_surface_interface, 0U);
}

void spinwin_set_source_color_key(
    const SpinWinSurfaceRecord *record,
    uint32_t packed_key,
    const SpinWinSurfaceAccessBackend *backend)
{
    SpinWinSurfaceColorKey key;

    if (record == NULL || record->guest_surface_interface == 0U ||
        backend == NULL || backend->set_color_key == NULL) {
        return;
    }

    key.low = packed_key;
    key.high = packed_key;
    (void)backend->set_color_key(
        backend->context,
        record->guest_surface_interface,
        SPINWIN_DDCKEY_SRCBLT,
        &key);
}
