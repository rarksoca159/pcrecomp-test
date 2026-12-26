#ifndef SPINWIN_SPRITE_DRAW_H
#define SPINWIN_SPRITE_DRAW_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SPINWIN_SPRITE_FRAME_STRIDE 0x28u
#define SPINWIN_SPRITE_COUNT_OFFSET 0x38u
#define SPINWIN_SPRITE_FRAME_TABLE_OFFSET 0x40u
#define SPINWIN_SPRITE_PRIMARY_SURFACE_OFFSET 0x1Cu
#define SPINWIN_SPRITE_SECONDARY_SURFACE_OFFSET 0x34u
#define SPINWIN_SPRITE_ORIGIN_X_GLOBAL 0x008EDE60u
#define SPINWIN_SPRITE_ORIGIN_Y_GLOBAL 0x008EDE54u
#define SPINWIN_SPRITE_DRAW_FUNCTION 0x00413120u
#define SPINWIN_SPRITE_BLIT_FUNCTION 0x0040E0E0u
typedef struct SpinWinSpriteFrameRecord {
    int32_t rect_word_00;
    int32_t rect_word_04;
    int32_t rect_word_08;
    int32_t rect_word_0c;
    int32_t anchor_x;
    int32_t anchor_y;
    int32_t width;
    int32_t height;
    uint32_t opaque_word_20;
    uint32_t opaque_word_24;
} SpinWinSpriteFrameRecord;
typedef struct SpinWinSpriteResourceView {
    int32_t frame_count;
    const SpinWinSpriteFrameRecord *frames;
    bool has_primary_surface;
} SpinWinSpriteResourceView;
typedef struct SpinWinSpriteDrawPlan {
    bool draw_requested;
    bool frame_index_valid;
    bool primary_surface_available;
    int32_t frame_index;
    int32_t destination_x;
    int32_t destination_y;
    int32_t rect_word_00;
    int32_t rect_word_04;
    int32_t rect_word_08;
    int32_t rect_word_0c;
} SpinWinSpriteDrawPlan;
/* Analysis-only ordinary primary-surface branch; optional secondary path omitted. */
SpinWinSpriteDrawPlan spinwin_sprite_draw_primary_surface_plan(
    const SpinWinSpriteResourceView *resource, int32_t frame_index,
    float x, float y, float scale_x, float scale_y,
    int32_t global_origin_x, int32_t global_origin_y);
#ifdef __cplusplus
}
#endif
#endif
