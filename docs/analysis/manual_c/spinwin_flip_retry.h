#ifndef SPINWIN_FLIP_RETRY_H
#define SPINWIN_FLIP_RETRY_H

#include <stdbool.h>
#include <stdint.h>

/* DirectDraw retries only this exact HRESULT in sub_0040E9C0. */
#define SPINWIN_FLIP_WAS_STILL_DRAWING UINT32_C(0x8876021C)

static inline bool spinwin_flip_should_retry(uint32_t hresult)
{
    return hresult == SPINWIN_FLIP_WAS_STILL_DRAWING;
}

#endif
