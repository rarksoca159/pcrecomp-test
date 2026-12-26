#ifndef SPINWIN_EXTENDED_BLIT_H
#define SPINWIN_EXTENDED_BLIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_EXTENDED_BLIT_FUNCTION 0x0040E5E0u
#define SPINWIN_DIRECT_BLIT_FUNCTION 0x0040E0E0u
#define SPINWIN_EXTENDED_BLIT_WIDTH_GLOBAL 0x008ECBA8u
#define SPINWIN_EXTENDED_BLIT_HEIGHT_GLOBAL 0x008ECE84u
#define SPINWIN_EXTENDED_BLIT_MAX_PIECES 4u

#define SPINWIN_EXTENDED_BLIT_WRAP_X 0x01u
#define SPINWIN_EXTENDED_BLIT_WRAP_NEGATIVE_Y 0x02u
#define SPINWIN_EXTENDED_BLIT_WRAP_POSITIVE_Y 0x04u

typedef struct SpinWinExtendedBlitRequest {
    int32_t destination_x;
    int32_t destination_y;
    const void *surface_record;
    int32_t source_x;
    int32_t source_y;
    int32_t width;
    int32_t height;
    uint32_t flags;
} SpinWinExtendedBlitRequest;

typedef struct SpinWinBlitPiece {
    int32_t destination_x;
    int32_t destination_y;
    const void *surface_record;
    int32_t source_x;
    int32_t source_y;
    int32_t width;
    int32_t height;
} SpinWinBlitPiece;

typedef struct SpinWinExtendedBlitPlan {
    bool request_valid;
    bool horizontal_split;
    bool vertical_split;
    int32_t adjusted_destination_x;
    int32_t adjusted_destination_y;
    int32_t first_width;
    int32_t second_width;
    int32_t first_height;
    int32_t second_height;
    size_t piece_count;
    SpinWinBlitPiece pieces[SPINWIN_EXTENDED_BLIT_MAX_PIECES];
} SpinWinExtendedBlitPlan;

/*
 * Host-side geometry reconstruction of sub_0040E5E0. The dimensions are the
 * current values of guest globals 0x008ECBA8 (wrap width) and 0x008ECE84
 * (wrap height). Each returned piece is one call to sub_0040E0E0.
 */
SpinWinExtendedBlitPlan spinwin_extended_blit_plan(
    const SpinWinExtendedBlitRequest *request,
    int32_t wrap_width,
    int32_t wrap_height);

#ifdef __cplusplus
}
#endif

#endif
