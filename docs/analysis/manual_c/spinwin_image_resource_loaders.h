#ifndef SPINWIN_IMAGE_RESOURCE_LOADERS_H
#define SPINWIN_IMAGE_RESOURCE_LOADERS_H

#include "spinwin_bmp.h"
#include "spinwin_gfx_image.h"
#include "spinwin_ilbm.h"
#include "spinwin_image_resource.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Move a decoded format result into an empty common image resource.
 *
 * On success, the source result is reset and no longer owns the transferred
 * pixel buffer. The destination must be zero-initialized / empty before use.
 * On failure, both source and destination remain unchanged.
 */
SpinWinImageResourceResult spinwin_image_resource_take_bmp(
    SpinWinImageResource *resource,
    SpinWinBitmap *bitmap);

SpinWinImageResourceResult spinwin_image_resource_take_ilbm(
    SpinWinImageResource *resource,
    SpinWinIlbmBitmap *bitmap);

SpinWinImageResourceResult spinwin_image_resource_take_gfx(
    SpinWinImageResource *resource,
    SpinWinGfxLoadedImage *image);

#ifdef __cplusplus
}
#endif

#endif
