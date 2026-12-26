#include "spinwin_bltfast.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(SpinWinDirectDrawRect) == 0x10U,
               "DirectDraw RECT must contain four 32-bit LONG values");
_Static_assert(sizeof(SpinWinSurfaceRecord) == 0x14U,
               "SpinWin surface record must remain 0x14 bytes");
_Static_assert(offsetof(SpinWinSurfaceRecord, guest_surface_interface) == 0x10U,
               "DirectDraw surface interface must remain at record +0x10");

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int make_source_rect(const SpinWinBlitRect *blit,
                            SpinWinDirectDrawRect *source_rect)
{
    int64_t right;
    int64_t bottom;

    if (blit == NULL || source_rect == NULL) {
        return 0;
    }

    right = (int64_t)blit->source_x + (int64_t)blit->width;
    bottom = (int64_t)blit->source_y + (int64_t)blit->height;
    if (right < INT32_MIN || right > INT32_MAX ||
        bottom < INT32_MIN || bottom > INT32_MAX) {
        return 0;
    }

    source_rect->left = blit->source_x;
    source_rect->top = blit->source_y;
    source_rect->right = (int32_t)right;
    source_rect->bottom = (int32_t)bottom;
    return 1;
}


int32_t spinwin_direct_blit(
    const SpinWinClipBounds *bounds,
    const SpinWinBlitRect *requested_rect,
    const SpinWinSurfaceRecord *source_record,
    const SpinWinBltFastBackend *backend,
    SpinWinDirectBlitOutcome *outcome)
{
    return spinwin_direct_blit_with_flags(
        bounds, requested_rect, source_record, backend,
        SPINWIN_DDBLTFAST_SRCCOLORKEY, outcome);
}

int32_t spinwin_direct_blit_with_flags(
    const SpinWinClipBounds *bounds,
    const SpinWinBlitRect *requested_rect,
    const SpinWinSurfaceRecord *source_record,
    const SpinWinBltFastBackend *backend,
    uint32_t flags,
    SpinWinDirectBlitOutcome *outcome)
{
    SpinWinDirectBlitOutcome local_outcome = {0};
    SpinWinBlitRect clipped_rect;
    int32_t clip_result;
    int32_t blit_result;

    if (requested_rect == NULL) {
        local_outcome.clip_result = -1;
        if (outcome != NULL) {
            *outcome = local_outcome;
        }
        return 0;
    }

    clipped_rect = *requested_rect;
    clip_result = spinwin_clip_blit_rect(bounds, &clipped_rect);
    local_outcome.clip_result = clip_result;
    if (clip_result != 1) {
        if (outcome != NULL) {
            *outcome = local_outcome;
        }
        return 0;
    }

    local_outcome.clipped_rect = clipped_rect;
    blit_result = spinwin_execute_bltfast_with_flags(
        &clipped_rect, source_record, backend, flags,
        &local_outcome.bltfast);

    if (outcome != NULL) {
        *outcome = local_outcome;
    }
    return blit_result;
}

int32_t spinwin_execute_bltfast(
    const SpinWinBlitRect *clipped_rect,
    const SpinWinSurfaceRecord *source_record,
    const SpinWinBltFastBackend *backend,
    SpinWinBltFastOutcome *outcome)
{
    return spinwin_execute_bltfast_with_flags(
        clipped_rect, source_record, backend,
        SPINWIN_DDBLTFAST_SRCCOLORKEY, outcome);
}

int32_t spinwin_execute_bltfast_with_flags(
    const SpinWinBlitRect *clipped_rect,
    const SpinWinSurfaceRecord *source_record,
    const SpinWinBltFastBackend *backend,
    uint32_t flags,
    SpinWinBltFastOutcome *outcome)
{
    SpinWinDirectDrawRect source_rect;
    SpinWinBltFastOutcome local_outcome = {0U, 0U, 0};
    uint32_t hresult;

    if (outcome != NULL) {
        *outcome = local_outcome;
    }

    if (source_record == NULL || backend == NULL ||
        backend->destination_surface == 0U || backend->blt_fast == NULL ||
        backend->request_surface_restore == NULL ||
        source_record->guest_surface_interface == 0U ||
        !make_source_rect(clipped_rect, &source_rect)) {
        return 0;
    }

    for (;;) {
        hresult = backend->blt_fast(
            backend->context,
            backend->destination_surface,
            (uint32_t)clipped_rect->destination_x,
            (uint32_t)clipped_rect->destination_y,
            source_record->guest_surface_interface,
            &source_rect,
            flags);
        ++local_outcome.attempts;
        local_outcome.hresult = hresult;

        if (hresult == 0U) {
            if (outcome != NULL) {
                *outcome = local_outcome;
            }
            return -1;
        }

        if (hresult == SPINWIN_DDERR_WASSTILLDRAWING) {
            continue;
        }

        if (hresult == SPINWIN_DDERR_SURFACELOST) {
            backend->request_surface_restore(backend->context);
            local_outcome.restore_requested = 1;
        }

        if (outcome != NULL) {
            *outcome = local_outcome;
        }
        return 0;
    }
}

void spinwin_bltfast_glyph_renderer_init(
    SpinWinBltFastGlyphRenderer *renderer,
    const SpinWinBltFastBackend *backend)
{
    if (renderer == NULL) {
        return;
    }

    memset(renderer, 0, sizeof(*renderer));
    renderer->backend = backend;
}

void spinwin_bltfast_glyph_draw_callback(
    void *context,
    const SpinWinGlyphDrawRequest *request)
{
    SpinWinBltFastGlyphRenderer *renderer = context;
    const SpinWinSurfaceRecord *surface_record;
    SpinWinBlitRect rect;
    SpinWinBltFastOutcome outcome;
    int32_t result;

    if (renderer == NULL || request == NULL) {
        return;
    }

    ++renderer->draw_requests;
    surface_record = (const SpinWinSurfaceRecord *)request->surface_record;
    rect.destination_x = signed_from_u32_bits(request->destination_x);
    rect.destination_y = signed_from_u32_bits(request->destination_y);
    rect.source_x = signed_from_u32_bits(request->source_x);
    rect.source_y = signed_from_u32_bits(request->source_y);
    rect.width = signed_from_u32_bits(request->source_width);
    rect.height = signed_from_u32_bits(request->source_height);

    result = spinwin_execute_bltfast(
        &rect, surface_record, renderer->backend, &outcome);

    renderer->blit_attempts += outcome.attempts;
    renderer->last_hresult = outcome.hresult;
    renderer->last_result = result;
    if (outcome.restore_requested != 0) {
        ++renderer->restore_requests;
    }
    if (result == -1) {
        ++renderer->successful_blits;
    } else {
        ++renderer->failed_blits;
    }
}
