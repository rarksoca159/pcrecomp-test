#ifndef SPINWIN_MASK_EXTENDED_BLIT_H
#define SPINWIN_MASK_EXTENDED_BLIT_H
#include "spinwin_extended_blit.h"
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SPINWIN_MASK_EXTENDED_BLIT_FUNCTION UINT32_C(0x0040E780)
/*
 * Reuses E5E0 wrap geometry for E780, then applies the masked-image mirror
 * rule. When reverse_horizontal_source is true, a horizontal split consumes
 * the right source segment for the left destination piece and the left source
 * segment for the right destination piece. E210 reverses pixels within each
 * selected segment. The caller sets this only when arg 8 and resource +0x34
 * are both nonzero.
 */
SpinWinExtendedBlitPlan spinwin_mask_extended_blit_plan(
    const SpinWinExtendedBlitRequest *request,
    int32_t wrap_width,
    int32_t wrap_height,
    bool reverse_horizontal_source);
#ifdef __cplusplus
}
#endif
#endif
