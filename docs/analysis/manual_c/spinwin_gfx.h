#ifndef SPINWIN_GFX_H
#define SPINWIN_GFX_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_GFX_INFO_SIZE 32U
#define SPINWIN_GFX_PALETTE_SIZE 0x300U
#define SPINWIN_GFX_AUX_RECT_SIZE 0x28U
#define SPINWIN_GFX_AUX_RECT_DWORDS 10U

typedef enum SpinWinGfxResult {
    SPINWIN_GFX_OK = 0,
    SPINWIN_GFX_INVALID_ARGUMENT = 1,
    SPINWIN_GFX_NOT_SUPPORTED = 2,
    SPINWIN_GFX_TRUNCATED = 3,
    SPINWIN_GFX_MISSING_DATA = 4,
    SPINWIN_GFX_INVALID_CHUNK = 5,
    SPINWIN_GFX_OUT_OF_MEMORY = 6
} SpinWinGfxResult;

typedef struct SpinWinGfxInfo {
    uint32_t width;                 /* INFO DWORD 0 -> resource +0x04. */
    uint32_t height;                /* INFO DWORD 1 -> resource +0x08. */
    uint32_t bits_per_pixel;        /* INFO DWORD 2 -> resource +0x0C. */
    uint32_t metadata_2c;            /* INFO DWORD 3 -> resource +0x2C; meaning unknown. */
    uint32_t discarded_dword_4;     /* INFO DWORD 4 is read, then discarded. */
    uint32_t palette_bank_count;    /* INFO DWORD 5 controls CMAP allocation. */
    uint32_t skipped_dword_6;       /* INFO DWORD 6 is skipped by this loader path. */
    uint32_t skipped_dword_7;       /* INFO DWORD 7 is skipped by this loader path. */
} SpinWinGfxInfo;

typedef struct SpinWinGfxAuxiliaryRect {
    uint32_t fields[SPINWIN_GFX_AUX_RECT_DWORDS];
} SpinWinGfxAuxiliaryRect;

typedef struct SpinWinGfxResource {
    uint8_t info[SPINWIN_GFX_INFO_SIZE]; /* Raw INFO bytes, retained losslessly. */
    SpinWinGfxInfo info_fields;           /* Decoded little-endian INFO values. */
    uint8_t *image_data;                 /* Raw IMGE payload. */
    size_t image_size;
    uint8_t *palette_rgb;                /* One or more consecutive 768-byte banks. */
    size_t palette_size;
    size_t palette_bank_count;
    SpinWinGfxAuxiliaryRect *auxiliary_rects;
    size_t auxiliary_rect_count;
    int has_info;
    int has_image;
    int has_end_marker;
} SpinWinGfxResource;

/* The PE reads its magic DWORD in little-endian mode (numeric 0x47465831). */
int spinwin_probe_gfx(const uint8_t *file_data, size_t file_size);

/*
 * Partial readable reconstruction of sub_0040BF10.
 *
 * Parses the little-endian GFX chunk stream after the four-byte magic:
 * INFO is 32 bytes and is preserved both raw and as the observed fields in
 * SpinWinGfxInfo; IMGE is a byte buffer, each CMAP contributes 768 bytes,
 * CTBL begins with a record count followed by 0x28-byte / ten-DWORD records,
 * and ENDF terminates the stream. Unknown chunks are skipped by their
 * declared length. CMAP is optional here because source depths above 8 bpp
 * can pass through without palette data; the composed 8-bpp loader validates
 * the required bank count before expanding pixels. This function parses the
 * data containers but does not construct the complete 0x48-byte guest object.
 *
 * Additional length, allocation, and duplicate-chunk validation is applied
 * for safe host-side use.
 */
SpinWinGfxResult spinwin_load_gfx_chunks(const uint8_t *file_data,
                                         size_t file_size,
                                         SpinWinGfxResource *resource);

void spinwin_gfx_destroy(SpinWinGfxResource *resource);

#ifdef __cplusplus
}
#endif

#endif
