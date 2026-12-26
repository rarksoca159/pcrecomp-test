#include "spinwin_sprite_render.h"

#include <string.h>

static void record_piece(SpinWinSpriteRenderResult *result,
                         const SpinWinBlitPiece *piece,
                         const SpinWinSpriteRenderRequest *request)
{
    SpinWinSpritePieceOutcome *piece_outcome;
    const SpinWinSurfaceRecord *surface_record;
    SpinWinBlitRect direct_request;

    if (result->piece_count >= SPINWIN_SPRITE_RENDER_MAX_PIECES)
        return;

    piece_outcome = &result->pieces[result->piece_count++];
    memset(piece_outcome, 0, sizeof(*piece_outcome));
    piece_outcome->requested_piece = *piece;

    surface_record = (const SpinWinSurfaceRecord *)piece->surface_record;
    direct_request.destination_x = piece->destination_x;
    direct_request.destination_y = piece->destination_y;
    direct_request.source_x = piece->source_x;
    direct_request.source_y = piece->source_y;
    direct_request.width = piece->width;
    direct_request.height = piece->height;

    piece_outcome->direct_blit_return = spinwin_direct_blit(
        &request->clip_bounds, &direct_request, surface_record,
        request->backend, &piece_outcome->direct_blit);

    if (piece_outcome->direct_blit.clip_result == 1)
        ++result->visible_piece_count;

    if (piece_outcome->direct_blit_return == -1) {
        ++result->successful_piece_count;
    } else {
        ++result->failed_piece_count;
    }

    if (piece_outcome->direct_blit.bltfast.restore_requested != 0)
        ++result->restore_request_count;
}

SpinWinSpriteRenderResult spinwin_sprite_render(
    const SpinWinSpriteRenderRequest *request)
{
    SpinWinSpriteRenderResult result = {0};
    const SpinWinSurfaceRecord *surface_record;
    SpinWinBlitPiece piece;
    SpinWinBlitRect source_rect;

    if (request == NULL)
        return result;

    result.draw_plan = spinwin_sprite_draw_plan(
        request->resource, request->frame_index,
        request->x, request->y, request->scale_x, request->scale_y,
        request->request_secondary_surface, request->blit_flags,
        request->global_origin_x, request->global_origin_y);

    if (!result.draw_plan.draw_requested)
        return result;

    if (result.draw_plan.selected_surface == SPINWIN_SPRITE_SURFACE_SECONDARY) {
        surface_record = request->secondary_surface_record;
    } else if (result.draw_plan.selected_surface == SPINWIN_SPRITE_SURFACE_PRIMARY) {
        surface_record = request->primary_surface_record;
    } else {
        surface_record = NULL;
    }

    if (surface_record == NULL)
        return result;

    result.surface_record_available = true;

    source_rect.destination_x = result.draw_plan.destination_x;
    source_rect.destination_y = result.draw_plan.destination_y;
    source_rect.source_x = result.draw_plan.rect_word_00;
    source_rect.source_y = result.draw_plan.rect_word_04;
    source_rect.width = result.draw_plan.rect_word_08;
    source_rect.height = result.draw_plan.rect_word_0c;

    if (!result.draw_plan.uses_extended_blit_helper) {
        piece.destination_x = source_rect.destination_x;
        piece.destination_y = source_rect.destination_y;
        piece.surface_record = surface_record;
        piece.source_x = source_rect.source_x;
        piece.source_y = source_rect.source_y;
        piece.width = source_rect.width;
        piece.height = source_rect.height;
        record_piece(&result, &piece, request);
        return result;
    }

    {
        SpinWinExtendedBlitRequest extended_request;

        extended_request.destination_x = source_rect.destination_x;
        extended_request.destination_y = source_rect.destination_y;
        extended_request.surface_record = surface_record;
        extended_request.source_x = source_rect.source_x;
        extended_request.source_y = source_rect.source_y;
        extended_request.width = source_rect.width;
        extended_request.height = source_rect.height;
        extended_request.flags = result.draw_plan.blit_flags;

        result.extended_plan = spinwin_extended_blit_plan(
            &extended_request, request->wrap_width, request->wrap_height);
        result.extended_plan_valid = result.extended_plan.request_valid;

        for (size_t i = 0; i < result.extended_plan.piece_count; ++i)
            record_piece(&result, &result.extended_plan.pieces[i], request);
    }

    return result;
}
