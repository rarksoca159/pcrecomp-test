/* Live replacement for SpinWin.exe sub_0040E210. */
#include "win32hle.h"
#include "spinwin_mask_blit.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define SPINWIN_DDSURFACEDESC_SIZE UINT32_C(0x6C)
#define SPINWIN_DDERR_WASSTILLDRAWING UINT32_C(0x8876021C)
#define SPINWIN_DDSURFACEDESC_PITCH_OFFSET UINT32_C(0x10)
#define SPINWIN_DDSURFACEDESC_SURFACE_OFFSET UINT32_C(0x24)

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static size_t required_destination_bytes(int32_t width,
                                         int32_t height,
                                         size_t pitch_bytes,
                                         size_t pixel_size)
{
    size_t row_bytes;

    if (width <= 0 || height <= 0 || pixel_size == 0U ||
        (size_t)width > SIZE_MAX / pixel_size) {
        return 0U;
    }
    row_bytes = (size_t)width * pixel_size;
    if (pitch_bytes < row_bytes ||
        (size_t)(height - 1) > (SIZE_MAX - row_bytes) / pitch_bytes) {
        return 0U;
    }
    return (size_t)(height - 1) * pitch_bytes + row_bytes;
}

void sub_0040E210(void)
{
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp;
    uint32_t saved_ebx, saved_ebp, saved_esi, saved_edi;
    uint32_t resource_va = 0U;
    uint32_t mask_va = 0U;
    uint32_t destination_surface = 0U;
    uint32_t descriptor_va = 0U;
    uint32_t rectangle_va = 0U;
    uint32_t get_desc_va = 0U;
    uint32_t lock_va = 0U;
    uint32_t unlock_va = 0U;
    uint32_t bits_per_pixel = 0U;
    uint32_t mask_width = 0U;
    uint32_t mask_height = 0U;
    uint32_t mask_size = 0U;
    uint32_t locked_pixels_va = 0U;
    uint32_t lock_hresult = UINT32_C(0x80070057);
    uint32_t result = 0U;
    uint8_t *mask_pixels = NULL;
    uint8_t *destination_pixels = NULL;
    size_t destination_pitch_bytes = 0U;
    size_t destination_size = 0U;
    size_t pixel_size = 0U;
    SpinWinMaskBlitRequest request;
    SpinWinMaskBlitPlan plan;
    SpinWinMaskBlitPlanResult plan_result = SPINWIN_MASK_BLIT_PLAN_INVALID;
    SpinWinMaskBlitRenderResult render_result;

    RECOMP_ENTER(UINT32_C(0x0040E210));
    entry_esp = g_esp;
    saved_ebx = g_ebx;
    saved_ebp = g_ebp;
    saved_esi = g_esi;
    saved_edi = g_edi;

    mach_enter();
    if (hle_vm_accessible(entry_esp, UINT32_C(0x24)) &&
        hle_vm_accessible(SPINWIN_MASK_BLIT_DESTINATION_SURFACE_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_MASK_BLIT_CLIP_LEFT_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_MASK_BLIT_CLIP_RIGHT_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_MASK_BLIT_CLIP_TOP_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_MASK_BLIT_CLIP_BOTTOM_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_MASK_BLIT_DISPLAY_DEPTH_GLOBAL, 4U)) {
        resource_va = MEM32(entry_esp + 0x0CU);
        if (resource_va != 0U && hle_vm_accessible(resource_va, 0x38U)) {
            mask_width = MEM32(resource_va + 0x04U);
            mask_height = MEM32(resource_va + 0x08U);
            mask_va = MEM32(resource_va + SPINWIN_MASK_BLIT_RESOURCE_MASK_OFFSET);
            if (mask_va != 0U && mask_width != 0U && mask_height != 0U &&
                mask_width <= (uint32_t)INT32_MAX &&
                mask_height <= (uint32_t)INT32_MAX &&
                mask_width <= UINT32_MAX / mask_height) {
                mask_size = mask_width * mask_height;
                if (hle_vm_accessible(mask_va, mask_size)) {
                    memset(&request, 0, sizeof(request));
                    request.destination_x = signed_from_u32_bits(
                        MEM32(entry_esp + 4U));
                    request.destination_y = signed_from_u32_bits(
                        MEM32(entry_esp + 8U));
                    request.source_x = signed_from_u32_bits(
                        MEM32(entry_esp + 0x10U));
                    request.source_y = signed_from_u32_bits(
                        MEM32(entry_esp + 0x14U));
                    request.width = signed_from_u32_bits(
                        MEM32(entry_esp + 0x18U));
                    request.height = signed_from_u32_bits(
                        MEM32(entry_esp + 0x1CU));
                    request.adjust_source_when_clipped = signed_from_u32_bits(
                        MEM32(entry_esp + 0x20U));
                    request.secondary_surface_available =
                        MEM32(resource_va +
                              SPINWIN_MASK_BLIT_SECONDARY_SURFACE_OFFSET) != 0U;
                    request.mask_width = (int32_t)mask_width;
                    request.mask_height = (int32_t)mask_height;
                    request.clip_left = signed_from_u32_bits(
                        MEM32(SPINWIN_MASK_BLIT_CLIP_LEFT_GLOBAL));
                    request.clip_right = signed_from_u32_bits(
                        MEM32(SPINWIN_MASK_BLIT_CLIP_RIGHT_GLOBAL));
                    request.clip_top = signed_from_u32_bits(
                        MEM32(SPINWIN_MASK_BLIT_CLIP_TOP_GLOBAL));
                    request.clip_bottom = signed_from_u32_bits(
                        MEM32(SPINWIN_MASK_BLIT_CLIP_BOTTOM_GLOBAL));

                    plan_result = spinwin_mask_blit_plan(&request, &plan);
                    if (plan_result == SPINWIN_MASK_BLIT_PLAN_READY) {
                        destination_surface = MEM32(
                            SPINWIN_MASK_BLIT_DESTINATION_SURFACE_GLOBAL);
                        bits_per_pixel = MEM32(
                            SPINWIN_MASK_BLIT_DISPLAY_DEPTH_GLOBAL);
                        get_desc_va = hle_resolve(
                            "IDirectDrawSurface::GetSurfaceDesc");
                        lock_va = hle_resolve("IDirectDrawSurface::Lock");
                        unlock_va = hle_resolve("IDirectDrawSurface::Unlock");
                        descriptor_va = hle_va(hle_alloc(
                            SPINWIN_DDSURFACEDESC_SIZE));
                        rectangle_va = hle_va(hle_alloc(16U));

                        if (destination_surface != 0U &&
                            hle_vm_accessible(destination_surface, 12U) &&
                            get_desc_va != 0U && lock_va != 0U &&
                            unlock_va != 0U && descriptor_va != 0U &&
                            rectangle_va != 0U) {
                            uint32_t get_desc_args[2];
                            uint32_t lock_args[5];
                            uint32_t unlock_args[2];
                            int32_t signed_bpp = signed_from_u32_bits(bits_per_pixel);
                            int32_t pitch_bytes;
                            int32_t pitch_pixels = 0;
                            uint32_t bytes_per_pixel = 0U;

                            MEM32(descriptor_va) = SPINWIN_DDSURFACEDESC_SIZE;
                            get_desc_args[0] = destination_surface;
                            get_desc_args[1] = descriptor_va;
                            (void)hle_call_guest(get_desc_va, 2, get_desc_args);

                            pitch_bytes = signed_from_u32_bits(
                                MEM32(descriptor_va +
                                      SPINWIN_DDSURFACEDESC_PITCH_OFFSET));
                            if (signed_bpp > 0 && signed_bpp <= 32) {
                                bytes_per_pixel =
                                    ((uint32_t)signed_bpp + 7U) / 8U;
                            }
                            if (bytes_per_pixel != 0U && pitch_bytes > 0) {
                                pitch_pixels = pitch_bytes /
                                    (int32_t)bytes_per_pixel;
                            }
                            if (pitch_pixels > 0 && bytes_per_pixel != 0U &&
                                (size_t)pitch_pixels <=
                                    SIZE_MAX / (size_t)bytes_per_pixel) {
                                destination_pitch_bytes =
                                    (size_t)pitch_pixels *
                                    (size_t)bytes_per_pixel;
                            }

                            MEM32(rectangle_va) = (uint32_t)plan.destination_x;
                            MEM32(rectangle_va + 4U) = (uint32_t)plan.destination_y;
                            MEM32(rectangle_va + 8U) =
                                (uint32_t)plan.destination_x + (uint32_t)plan.width;
                            MEM32(rectangle_va + 12U) =
                                (uint32_t)plan.destination_y + (uint32_t)plan.height;
                            MEM32(descriptor_va) = SPINWIN_DDSURFACEDESC_SIZE;
                            lock_args[0] = destination_surface;
                            lock_args[1] = rectangle_va;
                            lock_args[2] = descriptor_va;
                            lock_args[3] = 0U;
                            lock_args[4] = 0U;
                            do {
                                lock_hresult = hle_call_guest(lock_va, 5,
                                                              lock_args);
                            } while (lock_hresult ==
                                     SPINWIN_DDERR_WASSTILLDRAWING);

                            if (lock_hresult == 0U) {
                                locked_pixels_va = MEM32(
                                    descriptor_va +
                                    SPINWIN_DDSURFACEDESC_SURFACE_OFFSET);
                                if (locked_pixels_va != 0U) {
                                    pixel_size = bytes_per_pixel;
                                    if (bits_per_pixel == 15U ||
                                        bits_per_pixel == 16U) {
                                        pixel_size = 2U;
                                    } else if (bits_per_pixel == 24U) {
                                        pixel_size = 3U;
                                    } else if (bits_per_pixel == 32U) {
                                        pixel_size = 4U;
                                    } else {
                                        pixel_size = 0U;
                                    }
                                    destination_size =
                                        required_destination_bytes(
                                            plan.width, plan.height,
                                            destination_pitch_bytes,
                                            pixel_size);
                                    if (destination_size != 0U &&
                                        destination_size <= UINT32_MAX &&
                                        hle_vm_accessible(locked_pixels_va,
                                                          (uint32_t)destination_size)) {
                                        mask_pixels = (uint8_t *)hle_ptr(mask_va);
                                        destination_pixels =
                                            (uint8_t *)hle_ptr(locked_pixels_va);
                                        render_result = spinwin_mask_blit_render(
                                            &plan, mask_pixels, mask_size,
                                            destination_pixels,
                                            destination_size,
                                            destination_pitch_bytes,
                                            bits_per_pixel, NULL);
                                        (void)render_result;
                                    }

                                    unlock_args[0] = destination_surface;
                                    unlock_args[1] = 0U;
                                    (void)hle_call_guest(unlock_va, 2,
                                                         unlock_args);
                                }
                            }
                            /* After clipping, the PE returns -1 whether Lock
                               succeeds or fails; it only returns zero before
                               this point for a null mask or an invisible rect. */
                            result = UINT32_MAX;
                        }
                    }
                }
            }
        }
    }

    if (rectangle_va != 0U) {
        hle_free(hle_ptr(rectangle_va));
    }
    if (descriptor_va != 0U) {
        hle_free(hle_ptr(descriptor_va));
    }
    mach_leave();

    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_eax = result;
    _flag_a = g_eax;
    _flag_b = g_eax;
    _flag_k = FK_TEST;
    _cf = 0U;
    RECOMP_FLAGS_OUT();
    g_esp = entry_esp + 4U;
}
