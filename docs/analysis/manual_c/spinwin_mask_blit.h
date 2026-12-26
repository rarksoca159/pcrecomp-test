#ifndef SPINWIN_MASK_BLIT_H
#define SPINWIN_MASK_BLIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_MASK_BLIT_RESOURCE_MASK_OFFSET UINT32_C(0x24)
#define SPINWIN_MASK_BLIT_SECONDARY_SURFACE_OFFSET UINT32_C(0x34)
#define SPINWIN_MASK_BLIT_DESTINATION_SURFACE_GLOBAL UINT32_C(0x008ECE80)
#define SPINWIN_MASK_BLIT_CLIP_LEFT_GLOBAL UINT32_C(0x008ECCC0)
#define SPINWIN_MASK_BLIT_CLIP_RIGHT_GLOBAL UINT32_C(0x008ECE78)
#define SPINWIN_MASK_BLIT_CLIP_TOP_GLOBAL UINT32_C(0x008ECF1C)
#define SPINWIN_MASK_BLIT_CLIP_BOTTOM_GLOBAL UINT32_C(0x008ECF40)
#define SPINWIN_MASK_BLIT_DISPLAY_DEPTH_GLOBAL UINT32_C(0x008ECCB0)
#define SPINWIN_MASK_BLIT_COLOR_RGB UINT32_C(0x00F0F0F0)

typedef struct SpinWinMaskBlitRequest {
    int32_t destination_x;
    int32_t destination_y;
    int32_t source_x;
    int32_t source_y;
    int32_t width;
    int32_t height;
    int32_t adjust_source_when_clipped;
    bool secondary_surface_available;
    int32_t mask_width;
    int32_t mask_height;
    int32_t clip_left;
    int32_t clip_right;
    int32_t clip_top;
    int32_t clip_bottom;
} SpinWinMaskBlitRequest;

typedef struct SpinWinMaskBlitPlan {
    int32_t destination_x;
    int32_t destination_y;
    int32_t source_x;
    int32_t source_y;
    int32_t width;
    int32_t height;
    int32_t mask_width;
    int32_t mask_height;
    bool reverse_source_columns;
} SpinWinMaskBlitPlan;

typedef enum SpinWinMaskBlitPlanResult {
    SPINWIN_MASK_BLIT_PLAN_INVALID = 0,
    SPINWIN_MASK_BLIT_PLAN_CLIPPED = 1,
    SPINWIN_MASK_BLIT_PLAN_READY = 2
} SpinWinMaskBlitPlanResult;

typedef enum SpinWinMaskBlitRenderResult {
    SPINWIN_MASK_BLIT_RENDER_OK = 0,
    SPINWIN_MASK_BLIT_RENDER_UNSUPPORTED_DEPTH = 1,
    SPINWIN_MASK_BLIT_RENDER_INVALID_ARGUMENT = 2,
    SPINWIN_MASK_BLIT_RENDER_BUFFER_TOO_SMALL = 3
} SpinWinMaskBlitRenderResult;

/*
 * Reconstructs sub_0040E210's rectangle clipping. Bounds are inclusive.
 * The eighth guest argument controls source-coordinate correction when the
 * destination is clipped. Actual right-to-left mask traversal additionally
 * requires resource +0x34 (the optional secondary surface) to be non-null.
 */
SpinWinMaskBlitPlanResult spinwin_mask_blit_plan(
    const SpinWinMaskBlitRequest *request,
    SpinWinMaskBlitPlan *plan);

/*
 * Paints RGB(240,240,240) into destination pixels wherever the source mask
 * byte is nonzero. Source rows use mask_width as their stride. The reverse
 * route scans each source row right-to-left while destination pixels are
 * still written left-to-right. Destination pitch and buffer sizes are bytes.
 */
SpinWinMaskBlitRenderResult spinwin_mask_blit_render(
    const SpinWinMaskBlitPlan *plan,
    const uint8_t *transparency_mask,
    size_t mask_size,
    uint8_t *destination,
    size_t destination_size,
    size_t destination_pitch_bytes,
    unsigned destination_bits_per_pixel,
    size_t *painted_pixels);

#ifdef __cplusplus
}
#endif
#endif
