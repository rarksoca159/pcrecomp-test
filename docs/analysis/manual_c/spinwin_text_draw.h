#ifndef SPINWIN_TEXT_DRAW_H
#define SPINWIN_TEXT_DRAW_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_GLYPH_RECORD_SIZE 0x28U
#define SPINWIN_GLYPH_SOURCE_X_OFFSET 0x00U
#define SPINWIN_GLYPH_SOURCE_Y_OFFSET 0x04U
#define SPINWIN_GLYPH_SOURCE_WIDTH_OFFSET 0x08U
#define SPINWIN_GLYPH_SOURCE_HEIGHT_OFFSET 0x0CU
#define SPINWIN_GLYPH_DEST_X_OFFSET 0x10U
#define SPINWIN_GLYPH_DEST_Y_OFFSET 0x14U
#define SPINWIN_GLYPH_ADVANCE_OFFSET 0x18U

typedef struct SpinWinGlyphDrawRequest {
    const void *surface_record; /* Font resource object +0x1C. */
    uint32_t glyph_index;
    uint32_t source_x;
    uint32_t source_y;
    uint32_t source_width;
    uint32_t source_height;
    uint32_t destination_x; /* 32-bit x86 coordinate bit pattern. */
    uint32_t destination_y;
} SpinWinGlyphDrawRequest;

typedef void (*SpinWinGlyphDrawCallback)(
    void *context,
    const SpinWinGlyphDrawRequest *request);

/*
 * Reconstructs the centered-text wrapper sub_004122A0. It measures the text
 * with sub_004121B0, interprets the width as a signed x86 DWORD, divides by
 * two with truncation toward zero, subtracts that half-width from center_x,
 * then visits the glyphs through spinwin_visit_bitmap_glyph_draws.
 */
size_t spinwin_visit_centered_bitmap_glyph_draws(
    const char *text,
    const void *surface_record,
    const uint8_t *glyph_records,
    uint32_t glyph_count,
    int32_t character_base,
    float center_x,
    float y,
    int32_t letter_spacing,
    SpinWinGlyphDrawCallback callback,
    void *context);

/*
 * Reconstructs glyph selection, placement, and pen advancement in
 * sub_00412200. It emits requests rather than calling DirectDraw; the host
 * renderer performs the actual blit.
 *
 * glyph_records is a packed array of 0x28-byte records; glyph_count is the
 * font resource's +0x38 value. Fields used are source rectangle +0x00..+0x0C,
 * destination offsets +0x10/+0x14, and advance +0x18.
 *
 * Character lookup is signed_character_byte + character_base - 0x20.
 * Unmapped indices are skipped and do not advance the pen. Coordinates are
 * truncated toward zero before adding per-glyph offsets. The horizontal pen
 * advances by signed32(advance + letter_spacing), with x86 32-bit wrap.
 *
 * The callback is invoked synchronously; copy the request to retain it.
 * Returns the number of requests emitted, or zero for invalid/no-glyph input.
 * The caller supplies a NUL-terminated string and complete glyph records.
 */
size_t spinwin_visit_bitmap_glyph_draws(
    const char *text,
    const void *surface_record,
    const uint8_t *glyph_records,
    uint32_t glyph_count,
    int32_t character_base,
    float start_x,
    float start_y,
    int32_t letter_spacing,
    SpinWinGlyphDrawCallback callback,
    void *context);

#ifdef __cplusplus
}
#endif
#endif
