#ifndef SPINWIN_TEXT_METRICS_H
#define SPINWIN_TEXT_METRICS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_GLYPH_RECORD_STRIDE 0x28U
#define SPINWIN_GLYPH_ADVANCE_OFFSET 0x18U

/*
 * Reconstructs sub_004121B0, the bitmap-font string-width helper.
 *
 * Each glyph record is 0x28 bytes; its advance is a little-endian DWORD at
 * offset +0x18. glyph_count and glyph_records correspond to resource fields
 * +0x38 and +0x40. The glyph index for each signed input byte is:
 *
 *     signed_byte + character_base - 0x20
 *
 * Characters outside [0, glyph_count) are skipped. letter_spacing is added
 * only for mapped glyphs. The accumulator wraps as a 32-bit x86 DWORD.
 *
 * Returns zero for a NULL string, missing records for nonzero glyph_count, or
 * an unrepresentably large record table. The caller must supply a NUL-
 * terminated string and glyph_records storage for glyph_count records.
 */
uint32_t spinwin_measure_bitmap_text_width(const char *text,
                                           const uint8_t *glyph_records,
                                           size_t glyph_count,
                                           int32_t character_base,
                                           int32_t letter_spacing);

#ifdef __cplusplus
}
#endif

#endif
