#ifndef SPINWIN_SURFACE_POOL_RELEASE_H
#define SPINWIN_SURFACE_POOL_RELEASE_H

#include "spinwin_surface_pool.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Reconstructs sub_0040DC80 and its per-record helper sub_0040DC60.
 * The pool is scanned in ascending order. A nonzero +0x00 marker causes a
 * Release callback for the interface token at +0x10, even if that token is
 * zero. After the callback, only +0x10 and +0x00 are cleared; the three
 * intermediate metadata words are preserved.
 *
 * The callback represents COM Release at vtable offset +0x08 and has no
 * HRESULT result because the guest ignores it.
 *
 * Returns the number of occupied records released. A null pool or callback
 * is rejected without changing any record.
 */
/* Reconstructs the unconditional one-record Release helper sub_0040DC60. */
int spinwin_release_surface_record(
    SpinWinSurfaceRecord *record,
    SpinWinReleaseSurfaceFn release_surface,
    void *context);

size_t spinwin_release_surface_pool(
    SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY],
    SpinWinReleaseSurfaceFn release_surface,
    void *context);

#ifdef __cplusplus
}
#endif

#endif
