/*
 * ddraw_selftest.c - DirectDraw 4's surfaces, through the shims as a guest
 * calls them (hle_call_guest on their import VAs):
 *
 *   - each surface has its own uniqueness value: changing one, or locking
 *     it, leaves another's alone;
 *   - an attached z-buffer is let go of: DeleteAttachedSurface returns the
 *     reference AddAttachedSurface took, and so does a render target that
 *     goes (freeing the z-buffer when that was the last);
 *   - Direct3D's texture cache follows the surface: SetSurfaceDesc to a
 *     larger size gives a cache of the new size with the new pixels.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"
#include "host.h"
#include "d3d_raster.h"
#include "ddraw_bridge.h"
#include "spinwin_surface_restore.h"
#include "spinwin_rect_fill.h"
#include "spinwin_bltfast.h"

static int fails;
static void ok(const char *what, int cond) { if (!cond) { printf("FAIL %s\n", what); fails++; } }
static uint32_t call(const char *name, int n, const uint32_t *a) { return hle_call_guest(hle_resolve(name), n, a); }
#define A(p) hle_va(p)
#define SPINWIN_KEY_STATE UINT32_C(0x008ECD74)
#define SPINWIN_RANDOM_TABLE_BYTES UINT32_C(140)

const recomp_dispatch_entry_t recomp_dispatch_table[1];
const uint32_t recomp_dispatch_count = 0;

void sub_0040DDE0(void);
void sub_0040DE30(void);
void sub_0040DFB0(void);
void sub_0040E0E0(void);
void sub_0040E5E0(void);
void sub_0040E210(void);
void sub_0040ED90(void);
void sub_0040EE20(void);
void sub_0040EE30(void);
void sub_0040EE40(void);
void sub_0040EED0(void);
void sub_0040EFD0(void);
void sub_0040EF80(void);
void sub_0040EF10(void);
void sub_0040EE90(void);
void sub_0040EE60(void);
void sub_0040ED50(void);
void sub_0040F000(void);
void sub_0040F160(void);
void sub_0040F1F0(void);
void sub_0040F3A0(void);
void sub_0040F350(void);
void sub_0040F2B0(void);
void sub_0040F3B0(void);
void sub_0040F440(void);
void sub_0040F4B0(void);
void sub_0040F520(void);
void sub_0040F5D0(void);

static uint32_t g_dd;
static uint32_t g_dd4;

/* A DDSURFACEDESC2 for an offscreen 16-bit surface, or a 16-bit z-buffer. */
static uint32_t surface(int w, int h, int zbuffer) {
    uint8_t *d = (uint8_t *)hle_alloc(124);
    uint32_t *u = (uint32_t *)d;
    u[0] = 124;
    u[1] = 0x1 | 0x2 | 0x4 | 0x1000;                      /* CAPS HEIGHT WIDTH PIXELFORMAT */
    u[2] = (uint32_t)h, u[3] = (uint32_t)w;
    u[18] = 32;                                          /* the pixel format, at 72 */
    if (zbuffer) u[19] = 0x400, u[21] = 16, u[23] = 0xFFFF, u[26] = 0x20000;   /* ZBUFFER; DDSCAPS_ZBUFFER */
    else u[19] = 0x40, u[21] = 16, u[22] = 0xF800, u[23] = 0x07E0, u[24] = 0x001F, u[26] = 0x40 | 0x1000;
    uint32_t *out = (uint32_t *)hle_alloc(4);
    uint32_t a[4] = { g_dd4, A(d), A(out), 0 };
    ok("CreateSurface", call("IDirectDraw4::CreateSurface", 4, a) == 0 && *out);
    return *out;
}
static uint32_t uniqueness(uint32_t s) {
    uint32_t *v = (uint32_t *)hle_alloc(4);
    uint32_t a[2] = { s, A(v) };
    call("IDirectDrawSurface4::GetUniquenessValue", 2, a);
    return *v;
}
static uint32_t refs(uint32_t obj) { return MEM32(obj + 4); }

static uint32_t *make_rect(int left, int top, int right, int bottom) {
    uint32_t *r = (uint32_t *)hle_alloc(16);
    r[0] = (uint32_t)left, r[1] = (uint32_t)top;
    r[2] = (uint32_t)right, r[3] = (uint32_t)bottom;
    return r;
}

static uint16_t *pixel16(surf_t *s, int x, int y) {
    return (uint16_t *)(s->px + (size_t)y * (size_t)s->pitch + (size_t)x * 2U);
}

/* Exercise the real IDirectDrawSurface::BltFast shim and its software blit. */
static void test_bltfast_copy_and_source_colour_key(void) {
    uint32_t dst = surface(5, 3, 0), src = surface(3, 2, 0);
    surf_t *d = hle_dd_surf(dst), *s = hle_dd_surf(src);
    uint32_t *source_rect = make_rect(1, 0, 3, 2);
    uint32_t args[6] = { dst, 2, 1, src, A(source_rect), 0 };
    uint32_t generation = d->gen;

    for (int y = 0; y < s->h; ++y)
        for (int x = 0; x < s->w; ++x)
            *pixel16(s, x, y) = (uint16_t)(1 + y * s->w + x);
    memset(d->px, 0xAA, (size_t)d->pitch * (size_t)d->h);

    ok("BltFast returns DD_OK for a software copy",
       call("IDirectDrawSurface::BltFast", 6, args) == 0);
    ok("BltFast copies the requested source rectangle",
       *pixel16(d, 2, 1) == 2 && *pixel16(d, 3, 1) == 3 &&
       *pixel16(d, 2, 2) == 5 && *pixel16(d, 3, 2) == 6);
    ok("BltFast leaves pixels outside the destination rectangle alone",
       *pixel16(d, 1, 1) == 0xAAAA && *pixel16(d, 4, 2) == 0xAAAA);
    ok("BltFast marks the destination surface changed", d->gen == generation + 1);

    /* The 16-bit source key is inclusive; a keyed texel leaves the destination. */
    uint32_t key_src = surface(3, 1, 0), key_dst = surface(3, 1, 0);
    surf_t *ks = hle_dd_surf(key_src), *kd = hle_dd_surf(key_dst);
    uint32_t *key = (uint32_t *)hle_alloc(8);
    uint32_t *key_rect = make_rect(0, 0, 3, 1);
    uint32_t set_key[3] = { key_src, 0x8, A(key) };
    uint32_t key_args[6] = { key_dst, 0, 0, key_src, A(key_rect), 0x1 };
    key[0] = key[1] = 0xF81F;
    *pixel16(ks, 0, 0) = 0x1234;
    *pixel16(ks, 1, 0) = 0xF81F;
    *pixel16(ks, 2, 0) = 0x5678;
    for (int x = 0; x < 3; ++x) *pixel16(kd, x, 0) = 0xAAAA;

    ok("SetColorKey configures the BltFast source key",
       call("IDirectDrawSurface::SetColorKey", 3, set_key) == 0);
    ok("BltFast succeeds with DDBLTFAST_SRCCOLORKEY",
       call("IDirectDrawSurface::BltFast", 6, key_args) == 0);
    ok("BltFast skips the inclusive source-colour-key value",
       *pixel16(kd, 0, 0) == 0x1234 &&
       *pixel16(kd, 1, 0) == 0xAAAA &&
       *pixel16(kd, 2, 0) == 0x5678);
}

static void test_bltfast_overlapping_self_copy_and_validation(void) {
    uint32_t same = surface(4, 1, 0);
    surf_t *s = hle_dd_surf(same);
    uint32_t *rect = make_rect(0, 0, 3, 1);
    uint32_t args[6] = { same, 1, 0, same, A(rect), 0 };

    for (int x = 0; x < 4; ++x) *pixel16(s, x, 0) = (uint16_t)(x + 1);
    ok("BltFast accepts an overlapping self-copy",
       call("IDirectDrawSurface::BltFast", 6, args) == 0);
    ok("BltFast snapshots source pixels before an overlapping self-copy",
       *pixel16(s, 0, 0) == 1 && *pixel16(s, 1, 0) == 1 &&
       *pixel16(s, 2, 0) == 2 && *pixel16(s, 3, 0) == 3);

    uint32_t tiny = surface(2, 1, 0), target = surface(4, 1, 0);
    surf_t *t = hle_dd_surf(target);
    uint32_t *bad_rect = make_rect(0, 0, 3, 1);
    uint32_t bad_args[6] = { target, 0, 0, tiny, A(bad_rect), 0 };
    *pixel16(t, 0, 0) = 0x7777;
    ok("BltFast rejects a source rectangle outside its surface",
       call("IDirectDrawSurface::BltFast", 6, bad_args) == 0x80070057u);
    ok("BltFast leaves the destination unchanged after rejection",
       *pixel16(t, 0, 0) == 0x7777);
}

/* sf_Blt shares blit(): this verifies the nearest-neighbour scaled path. */

static void test_lock_unlock_and_surface_desc_rebind(void) {
    uint32_t handle = surface(3, 2, 0);
    surf_t *state = hle_dd_surf(handle);
    uint8_t *lock_desc = (uint8_t *)hle_alloc(124);
    uint32_t *rect = make_rect(1, 1, 2, 2);
    uint32_t lock_args[5] = { handle, A(rect), A(lock_desc), 0, 0 };
    uint8_t *original_pixels = state->px;
    uint8_t *owned_pixels = state->own_px;
    uint32_t generation = state->gen;
    uint32_t *lock_words = (uint32_t *)lock_desc;

    lock_words[0] = 124;
    ok("Lock returns DD_OK", call("IDirectDrawSurface::Lock", 5, lock_args) == 0);
    ok("Lock reports descriptor dimensions and pitch",
       lock_words[2] == 2U && lock_words[3] == 3U && lock_words[4] == 8U);
    ok("Lock returns the requested rectangle's first pixel",
       lock_words[9] == A(original_pixels + state->pitch + 2));
    ok("Lock increments lock count and surface generation",
       state->locks == 1 && state->gen == generation + 1U);
    *(uint16_t *)hle_ptr(lock_words[9]) = 0xBEEFU;

    uint32_t unlock_args[2] = { handle, 0 };
    ok("Unlock returns DD_OK", call("IDirectDrawSurface::Unlock", 2, unlock_args) == 0);
    ok("Unlock drops lock count and marks pixels changed",
       state->locks == 0 && state->gen == generation + 2U);
    ok("Writes through the locked pointer persist",
       *pixel16(state, 1, 1) == 0xBEEFU);

    /* SetSurfaceDesc can rebind the surface to memory owned by the guest. */
    uint8_t *external_pixels = (uint8_t *)hle_alloc(24);
    uint8_t *set_desc = (uint8_t *)hle_alloc(124);
    uint32_t *set_words = (uint32_t *)set_desc;
    uint32_t set_args[3] = { handle, A(set_desc), 0 };
    set_words[0] = 124;
    set_words[1] = 0x2U | 0x4U | 0x8U | 0x800U; /* HEIGHT WIDTH PITCH LPSURFACE */
    set_words[2] = 2U;
    set_words[3] = 4U;
    set_words[4] = 12U;
    set_words[9] = A(external_pixels);

    generation = state->gen;
    ok("SetSurfaceDesc returns DD_OK",
       call("IDirectDrawSurface3::SetSurfaceDesc", 3, set_args) == 0);
    ok("SetSurfaceDesc rebinds game-owned pixels and metadata",
       state->px == external_pixels && state->w == 4 &&
       state->h == 2 && state->pitch == 12);
    ok("SetSurfaceDesc keeps the HLE-owned allocation for final cleanup",
       state->own_px == owned_pixels);
    ok("SetSurfaceDesc increments the surface generation",
       state->gen == generation + 1U);

    /* The second Lock must use the replacement pointer and new pitch. */
    uint8_t *second_desc = (uint8_t *)hle_alloc(124);
    uint32_t *second_words = (uint32_t *)second_desc;
    uint32_t *second_rect = make_rect(2, 1, 3, 2);
    uint32_t second_lock[5] = {
        handle, A(second_rect), A(second_desc), 0, 0
    };
    second_words[0] = 124;
    ok("Lock after SetSurfaceDesc returns DD_OK",
       call("IDirectDrawSurface::Lock", 5, second_lock) == 0);
    ok("Lock after SetSurfaceDesc uses the new pitch and pixel base",
       second_words[4] == 12U &&
       second_words[9] == A(external_pixels + 12U + 4U));
    call("IDirectDrawSurface::Unlock", 2, unlock_args);
}

static void test_blt_uses_nearest_neighbour_scaling(void) {
    uint32_t dst = surface(4, 2, 0), src = surface(2, 1, 0);
    surf_t *d = hle_dd_surf(dst), *s = hle_dd_surf(src);
    uint32_t *destination_rect = make_rect(0, 0, 4, 2);
    uint32_t *source_rect = make_rect(0, 0, 2, 1);
    uint32_t args[6] = {
        dst, A(destination_rect), src, A(source_rect), 0, 0
    };

    *pixel16(s, 0, 0) = 0x1111;
    *pixel16(s, 1, 0) = 0x2222;
    memset(d->px, 0, (size_t)d->pitch * (size_t)d->h);

    ok("Blt accepts a source-to-destination size change",
       call("IDirectDrawSurface::Blt", 6, args) == 0);
    ok("Blt scales by nearest neighbour",
       *pixel16(d, 0, 0) == 0x1111 && *pixel16(d, 1, 0) == 0x1111 &&
       *pixel16(d, 2, 0) == 0x2222 && *pixel16(d, 3, 0) == 0x2222 &&
       *pixel16(d, 0, 1) == 0x1111 && *pixel16(d, 3, 1) == 0x2222);
}

static void test_host_create_surface_bridge(void)
{
    uint32_t descriptor[27] = {0};
    uint32_t surface_interface = UINT32_C(0xDEADBEEF);
    uint8_t *pixels = NULL;
    int width = 0, height = 0, pitch = 0, bpp = 0;
    uint32_t hr;

    descriptor[0] = 0x6CU;
    descriptor[1] = 0x0FU;
    descriptor[2] = 9U;
    descriptor[3] = 17U;
    descriptor[26] = 0x40U;

    hr = hle_ddraw_create_surface_invoke(
        NULL, g_dd, HLE_DDRAW_CREATESURFACE_VTABLE_OFFSET,
        descriptor, &surface_interface, 0U);
    ok("host bridge calls the real HLE CreateSurface shim",
       hr == 0U && surface_interface != 0U);
    ok("host bridge obtains aligned pitch through GetSurfaceDesc",
       surface_interface != 0U &&
       hle_dd_surface_pixels(surface_interface, &pixels,
                             &width, &height, &pitch, &bpp) &&
       width == 17 && height == 9 && pitch > 0 &&
       descriptor[4] == (uint32_t)pitch &&
       pitch == ((width * (bpp / 8) + 3) & ~3));

    if (surface_interface != 0U) {
        const uint32_t release_args[1] = { surface_interface };
        (void)call("IDirectDrawSurface::Release", 1, release_args);
    }

    surface_interface = UINT32_C(0xDEADBEEF);
    hr = hle_ddraw_create_surface_invoke(
        NULL, g_dd, HLE_DDRAW_CREATESURFACE_VTABLE_OFFSET + 4U,
        descriptor, &surface_interface, 0U);
    ok("host bridge rejects a different DirectDraw vtable slot",
       hr == UINT32_C(0x80070057) && surface_interface == 0U);

    descriptor[3] = 0U;
    surface_interface = UINT32_C(0xDEADBEEF);
    hr = hle_ddraw_create_surface_invoke(
        NULL, g_dd, HLE_DDRAW_CREATESURFACE_VTABLE_OFFSET,
        descriptor, &surface_interface, 0U);
    ok("host bridge propagates the HLE CreateSurface failure",
       hr == UINT32_C(0x80070057) && surface_interface == 0U);
}

extern void sub_0040DBB0(void);
extern void sub_0040DC60(void);
extern void sub_0040DC80(void);

static uint32_t run_surface_pool_entry(uint32_t *guest_stack,
                                       uint32_t width,
                                       uint32_t height)
{
    const uint32_t stack_va = hle_va(guest_stack) + 512U;

    MEM32(stack_va) = UINT32_C(0xDEADC0DE);
    MEM32(stack_va + 4U) = width;
    MEM32(stack_va + 8U) = height;
    g_esp = stack_va;
    sub_0040DBB0();
    ok("sub_0040DBB0 preserves its cdecl argument cleanup",
       g_esp == stack_va + 4U);
    return g_eax;
}

static void test_guest_surface_pool_entry(void)
{
    const uint32_t pool_va = UINT32_C(0x008ED050);
    const uint32_t ddraw_global_va = UINT32_C(0x008ECBA0);
    const uint32_t pool_bytes = 64U * 0x14U;
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000),
                                         UINT32_C(0x2000));
    uint32_t *guest_stack;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t first, second, failed;
    uint8_t *pixels = NULL;
    int width = 0, height = 0, pitch = 0, bpp = 0;

    ok("reserve the original guest DirectDraw globals and surface pool",
       base == UINT32_C(0x008E0000));
    if (base == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(1024U);
    ok("allocate a guest stack frame for the original cdecl call",
       guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    memset(hle_ptr(pool_va), 0, pool_bytes);
    MEM32(ddraw_global_va) = g_dd;

    first = run_surface_pool_entry(guest_stack, 17U, 9U);
    ok("live entry returns the first guest pool record",
       first == pool_va);
    ok("first record stores occupied, width, height and pitch-plus-width",
       MEM32(pool_va) == UINT32_MAX &&
       MEM32(pool_va + 4U) == 17U &&
       MEM32(pool_va + 8U) == 9U &&
       MEM32(pool_va + 0x0CU) == 53U);
    ok("first record contains a created HLE surface token",
       MEM32(pool_va + 0x10U) != 0U);
    ok("first token addresses the 17x9 software DirectDraw surface",
       hle_dd_surface_pixels(MEM32(pool_va + 0x10U), &pixels,
                             &width, &height, &pitch, &bpp) &&
       width == 17 && height == 9 && pitch == 36 && bpp == 16);

    second = run_surface_pool_entry(guest_stack, 3U, 2U);
    ok("live entry skips the occupied first record",
       second == pool_va + 0x14U &&
       MEM32(pool_va + 0x14U) == UINT32_MAX &&
       MEM32(pool_va + 0x18U) == 3U &&
       MEM32(pool_va + 0x1CU) == 2U &&
       MEM32(pool_va + 0x20U) == 11U &&
       MEM32(pool_va + 0x24U) != 0U);

    failed = run_surface_pool_entry(guest_stack, 0U, 2U);
    ok("failed CreateSurface returns NULL without occupying the next slot",
       failed == 0U &&
       MEM32(pool_va + 0x28U) == 0U &&
       MEM32(pool_va + 0x38U) == 0U);

    if (MEM32(pool_va + 0x10U) != 0U) {
        const uint32_t release_args[1] = { MEM32(pool_va + 0x10U) };
        (void)call("IDirectDrawSurface::Release", 1, release_args);
    }
    if (MEM32(pool_va + 0x24U) != 0U) {
        const uint32_t release_args[1] = { MEM32(pool_va + 0x24U) };
        (void)call("IDirectDrawSurface::Release", 1, release_args);
    }

    memset(hle_ptr(pool_va), 0, pool_bytes);
    for (uint32_t i = 0U; i < 64U; ++i)
        MEM32(pool_va + i * 0x14U) = UINT32_MAX;
    failed = run_surface_pool_entry(guest_stack, 1U, 1U);
    ok("a full 64-slot guest pool returns NULL",
       failed == 0U && MEM32(pool_va) == UINT32_MAX &&
       MEM32(pool_va + 63U * 0x14U) == UINT32_MAX);
    memset(hle_ptr(pool_va), 0, pool_bytes);

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}

static void test_single_surface_pool_record_release_entry(void)
{
    const uint32_t pool_va = UINT32_C(0x008ED050);
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t token;
    uint8_t *pixels = NULL;
    int width = 0, height = 0, pitch = 0, bpp = 0;

    ok("reserve guest memory for one-record release entry", base == UINT32_C(0x008E0000));
    if (base == 0U) return;
    guest_stack = (uint32_t *)hle_alloc(1024U);
    ok("allocate guest stack for one-record release", guest_stack != NULL);
    if (guest_stack == NULL) { hle_vm_release(base, UINT32_C(0x2000)); return; }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;
    memset(hle_ptr(pool_va), 0, 64U * 0x14U);
    token = surface(13, 7, 0);
    ok("one-record release test creates its source surface",
       token != 0U && hle_dd_surface_pixels(token, &pixels, &width, &height, &pitch, &bpp));
    if (token != 0U) {
        const uint32_t record_va = pool_va + 2U * 0x14U;
        const uint32_t stack_va = hle_va(guest_stack) + 512U;
        MEM32(record_va) = UINT32_MAX;
        MEM32(record_va + 4U) = 13U;
        MEM32(record_va + 8U) = 7U;
        MEM32(record_va + 0x0CU) = 39U;
        MEM32(record_va + 0x10U) = token;
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        MEM32(stack_va + 4U) = record_va;
        g_esp = stack_va;
        sub_0040DC60();
        ok("single-record helper preserves cdecl stack cleanup", g_esp == stack_va + 4U);
        ok("single-record helper returns the Release reference count", g_eax == 0U);
        ok("single-record helper clears marker and token but preserves metadata",
           MEM32(record_va) == 0U && MEM32(record_va + 0x10U) == 0U &&
           MEM32(record_va + 4U) == 13U && MEM32(record_va + 8U) == 7U &&
           MEM32(record_va + 0x0CU) == 39U);
        ok("single-record helper releases the real HLE surface",
           !hle_dd_surface_pixels(token, &pixels, &width, &height, &pitch, &bpp));
    }
    memset(hle_ptr(pool_va), 0, 64U * 0x14U);
    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}

static void test_surface_pool_release_entry_scans_all_64_records(void)
{
    const uint32_t pool_va = UINT32_C(0x008ED050);
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t first, last, skipped, old_esi;
    uint8_t *pixels = NULL;
    int width = 0, height = 0, pitch = 0, bpp = 0;

    ok("reserve guest memory for the 64-record release scan", base == UINT32_C(0x008E0000));
    if (base == 0U) return;
    guest_stack = (uint32_t *)hle_alloc(1024U);
    ok("allocate guest stack for 64-record release", guest_stack != NULL);
    if (guest_stack == NULL) { hle_vm_release(base, UINT32_C(0x2000)); return; }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;
    memset(hle_ptr(pool_va), 0, 64U * 0x14U);
    first = surface(5, 3, 0);
    last = surface(9, 4, 0);
    MEM32(pool_va + 1U * 0x14U) = UINT32_MAX;
    MEM32(pool_va + 1U * 0x14U + 4U) = 5U;
    MEM32(pool_va + 1U * 0x14U + 8U) = 3U;
    MEM32(pool_va + 1U * 0x14U + 0x0CU) = 15U;
    MEM32(pool_va + 1U * 0x14U + 0x10U) = first;
    MEM32(pool_va + 63U * 0x14U) = 1U;
    MEM32(pool_va + 63U * 0x14U + 4U) = 9U;
    MEM32(pool_va + 63U * 0x14U + 8U) = 4U;
    MEM32(pool_va + 63U * 0x14U + 0x0CU) = 27U;
    MEM32(pool_va + 63U * 0x14U + 0x10U) = last;

    skipped = UINT32_C(0xDEADBEEF);
    MEM32(pool_va + 7U * 0x14U + 0x10U) = skipped;
    old_esi = g_esi;
    g_esi = UINT32_C(0x12345678);
    {
        const uint32_t stack_va = hle_va(guest_stack) + 512U;
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        g_esp = stack_va;
        sub_0040DC80();
        ok("64-record scan preserves cdecl stack and ESI",
           g_esp == stack_va + 4U && g_esi == UINT32_C(0x12345678));
    }
    g_esi = old_esi;

    ok("64-record scan clears first occupied record and preserves metadata",
       MEM32(pool_va + 1U * 0x14U) == 0U &&
       MEM32(pool_va + 1U * 0x14U + 0x10U) == 0U &&
       MEM32(pool_va + 1U * 0x14U + 4U) == 5U &&
       MEM32(pool_va + 1U * 0x14U + 8U) == 3U &&
       MEM32(pool_va + 1U * 0x14U + 0x0CU) == 15U);
    ok("64-record scan reaches the last record and preserves its metadata",
       MEM32(pool_va + 63U * 0x14U) == 0U &&
       MEM32(pool_va + 63U * 0x14U + 0x10U) == 0U &&
       MEM32(pool_va + 63U * 0x14U + 4U) == 9U &&
       MEM32(pool_va + 63U * 0x14U + 8U) == 4U &&
       MEM32(pool_va + 63U * 0x14U + 0x0CU) == 27U);
    ok("64-record scan skips unoccupied records even when they have a token",
       MEM32(pool_va + 7U * 0x14U) == 0U &&
       MEM32(pool_va + 7U * 0x14U + 0x10U) == skipped);
    ok("64-record scan releases both real software surfaces",
       !hle_dd_surface_pixels(first, &pixels, &width, &height, &pitch, &bpp) &&
       !hle_dd_surface_pixels(last, &pixels, &width, &height, &pitch, &bpp));

    memset(hle_ptr(pool_va), 0, 64U * 0x14U);
    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}


static void test_surface_restore_entry_uses_live_hle_surfaces(void)
{
    const uint32_t pool_va = UINT32_C(0x008ED050);
    const uint32_t pending_va = UINT32_C(0x008ED550);
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t display_a, display_b, pool_first, pool_last, skipped;
    uint32_t old_esi;
    uint8_t *pixels = NULL;
    int width = 0, height = 0, pitch = 0, bpp = 0;

    ok("reserve guest globals for the restore pass",
       base == UINT32_C(0x008E0000));
    if (base == 0U) return;
    guest_stack = (uint32_t *)hle_alloc(1024U);
    ok("allocate guest stack for the restore pass", guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    memset(hle_ptr(pool_va), 0, 64U * 0x14U);
    display_a = surface(11, 7, 0);
    display_b = surface(9, 5, 0);
    pool_first = surface(7, 4, 0);
    pool_last = surface(13, 6, 0);
    skipped = surface(3, 2, 0);

    MEM32(UINT32_C(0x008ECF18)) = display_a;
    MEM32(UINT32_C(0x008ECE80)) = display_b;

    MEM32(pool_va) = UINT32_MAX;
    MEM32(pool_va + 0x10U) = pool_first;
    MEM32(pool_va + 0x14U) = 0U;
    MEM32(pool_va + 0x14U + 0x10U) = skipped;
    MEM32(pool_va + 2U * 0x14U) = 1U;
    MEM32(pool_va + 2U * 0x14U + 0x10U) = 0U;
    MEM32(pool_va + 63U * 0x14U) = 1U;
    MEM32(pool_va + 63U * 0x14U + 0x10U) = pool_last;
    MEM32(pending_va) = UINT32_MAX;

    ok("Restore COM method resolves through DirectDraw HLE",
       hle_resolve("IDirectDrawSurface::Restore") != 0U);

    old_esi = g_esi;
    g_esi = UINT32_C(0x13572468);
    {
        const uint32_t stack_va = hle_va(guest_stack) + 512U;
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        g_esp = stack_va;
        sub_0040DDE0();
        ok("restore pass uses cdecl stack cleanup and preserves ESI",
           g_esp == stack_va + 4U && g_esi == UINT32_C(0x13572468));
    }
    g_esi = old_esi;

    ok("restore pass clears pending only after completing the scan",
       MEM32(pending_va) == 0U);
    ok("final eligible pool record supplies the Restore HRESULT to EAX",
       g_eax == 0U);
    ok("restore pass leaves final loop comparison flags",
       g_flag_k == FK_CMP &&
       g_flag_a == UINT32_C(0x008ED560) &&
       g_flag_b == UINT32_C(0x008ED560) &&
       g_flag_cf == 0U);
    ok("standalone display surfaces remain valid after Restore",
       hle_dd_surface_pixels(display_a, &pixels, &width, &height, &pitch, &bpp) &&
       hle_dd_surface_pixels(display_b, &pixels, &width, &height, &pitch, &bpp));
    ok("eligible pool surfaces remain valid after Restore",
       hle_dd_surface_pixels(pool_first, &pixels, &width, &height, &pitch, &bpp) &&
       hle_dd_surface_pixels(pool_last, &pixels, &width, &height, &pitch, &bpp));
    ok("ineligible record's nonzero token is left intact",
       MEM32(pool_va + 0x14U) == 0U &&
       MEM32(pool_va + 0x14U + 0x10U) == skipped);

    MEM32(UINT32_C(0x008ECF18)) = 0U;
    MEM32(UINT32_C(0x008ECE80)) = 0U;
    memset(hle_ptr(pool_va), 0, 64U * 0x14U);
    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}


static void test_rect_fill_entry_clips_and_fills_real_backbuffer(void)
{
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t backbuffer;
    surf_t *fb;
    uint32_t *args;

    ok("reserve guest display bounds for rectangle fill",
       base == UINT32_C(0x008E0000));
    if (base == 0U) return;
    guest_stack = (uint32_t *)hle_alloc(1024U);
    ok("allocate guest stack for rectangle fill", guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    backbuffer = surface(8, 6, 0);
    fb = hle_dd_surf(backbuffer);
    ok("create the 8x6 backbuffer surface", fb != NULL);
    if (fb == NULL) {
        g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
        g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
        g_edi = saved_edi; g_ebp = saved_ebp;
        g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
        g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
        mach_leave();
        hle_free(guest_stack);
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }
    for (int y = 0; y < fb->h; ++y)
        for (int x = 0; x < fb->w; ++x)
            *pixel16(fb, x, y) = UINT16_C(0xAAAA);

    MEM32(UINT32_C(0x008ECE80)) = backbuffer;
    MEM32(UINT32_C(0x008ECCC0)) = 0U;
    MEM32(UINT32_C(0x008ECE78)) = 7U;
    MEM32(UINT32_C(0x008ECF1C)) = 0U;
    MEM32(UINT32_C(0x008ECF40)) = 5U;
    MEM32(UINT32_C(0x008ED550)) = 0U;

    g_esi = UINT32_C(0x11112222);
    g_edi = UINT32_C(0x33334444);
    g_ebx = UINT32_C(0x55556666);
    g_ebp = UINT32_C(0x77778888);

    args = guest_stack + 128;
    {
        const uint32_t stack_va = hle_va(args);
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        MEM32(stack_va + 4U) = (uint32_t)-2;
        MEM32(stack_va + 8U) = 1U;
        MEM32(stack_va + 0x0CU) = 5U;
        MEM32(stack_va + 0x10U) = 3U;
        MEM32(stack_va + 0x14U) = UINT32_C(0x1234);
        g_esp = stack_va;
        sub_0040DE30();
        ok("rectangle fill returns true and preserves callee-saved registers",
           g_eax == UINT32_MAX && g_esp == stack_va + 4U &&
           g_esi == UINT32_C(0x11112222) &&
           g_edi == UINT32_C(0x33334444) &&
           g_ebx == UINT32_C(0x55556666) &&
           g_ebp == UINT32_C(0x77778888));
    }

    ok("rectangle fill clips negative x and paints exactly the visible area",
       *pixel16(fb, 0, 1) == UINT16_C(0x1234) &&
       *pixel16(fb, 1, 1) == UINT16_C(0x1234) &&
       *pixel16(fb, 2, 3) == UINT16_C(0x1234) &&
       *pixel16(fb, 3, 1) == UINT16_C(0xAAAA) &&
       *pixel16(fb, 0, 0) == UINT16_C(0xAAAA) &&
       *pixel16(fb, 2, 4) == UINT16_C(0xAAAA));

    MEM32(hle_va(args) + 4U) = 10U;
    MEM32(hle_va(args) + 8U) = 1U;
    MEM32(hle_va(args) + 0x0CU) = 3U;
    MEM32(hle_va(args) + 0x10U) = 2U;
    MEM32(hle_va(args) + 0x14U) = UINT32_C(0x5678);
    g_esp = hle_va(args);
    sub_0040DE30();
    ok("fully clipped rectangle returns false without changing pixels",
       g_eax == 0U && *pixel16(fb, 0, 1) == UINT16_C(0x1234));

    MEM32(hle_va(args) + 4U) = 7U;
    MEM32(hle_va(args) + 8U) = 5U;
    MEM32(hle_va(args) + 0x0CU) = 2U;
    MEM32(hle_va(args) + 0x10U) = 2U;
    MEM32(hle_va(args) + 0x14U) = UINT32_C(0x7777);
    g_esp = hle_va(args);
    sub_0040DE30();
    ok("right and bottom clipping includes the final visible pixel",
       g_eax == UINT32_MAX && *pixel16(fb, 7, 5) == UINT16_C(0x7777));

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(UINT32_C(0x008ECCC0)) = 0U;
    MEM32(UINT32_C(0x008ECE78)) = 0U;
    MEM32(UINT32_C(0x008ECF1C)) = 0U;
    MEM32(UINT32_C(0x008ECF40)) = 0U;

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}

static void test_clipped_bltfast_entry_points(void)
{
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack, *source_record, *color_key, *args;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t backbuffer, source_surface;
    surf_t *dst, *src;

    ok("reserve guest display bounds for opaque BltFast", base == UINT32_C(0x008E0000));
    if (base == 0U) return;
    guest_stack = (uint32_t *)hle_alloc(1024U);
    source_record = (uint32_t *)hle_alloc(SPINWIN_SURFACE_RECORD_SIZE);
    color_key = (uint32_t *)hle_alloc(8U);
    ok("allocate opaque BltFast guest data",
       guest_stack != NULL && source_record != NULL && color_key != NULL);
    if (guest_stack == NULL || source_record == NULL || color_key == NULL) {
        if (color_key != NULL) hle_free(color_key);
        if (source_record != NULL) hle_free(source_record);
        if (guest_stack != NULL) hle_free(guest_stack);
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    backbuffer = surface(8, 6, 0);
    source_surface = surface(4, 3, 0);
    dst = hle_dd_surf(backbuffer);
    src = hle_dd_surf(source_surface);
    ok("create opaque BltFast surfaces", dst != NULL && src != NULL);
    if (dst == NULL || src == NULL) {
        g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
        g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
        g_edi = saved_edi; g_ebp = saved_ebp;
        g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
        g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
        mach_leave();
        hle_free(color_key);
        hle_free(source_record);
        hle_free(guest_stack);
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    for (int y = 0; y < dst->h; ++y)
        for (int x = 0; x < dst->w; ++x)
            *pixel16(dst, x, y) = UINT16_C(0xAAAA);
    for (int y = 0; y < src->h; ++y)
        for (int x = 0; x < src->w; ++x)
            *pixel16(src, x, y) = (uint16_t)(0x4000U + (uint32_t)(y * src->w + x));

    /* Source pixel (1, 0) is transparent according to its color key. */
    *pixel16(src, 0, 0) = UINT16_C(0x1111);
    *pixel16(src, 1, 0) = UINT16_C(0x1234);
    *pixel16(src, 2, 0) = UINT16_C(0x2222);
    *pixel16(src, 3, 0) = UINT16_C(0x3333);
    color_key[0] = UINT32_C(0x1234);
    color_key[1] = UINT32_C(0x1234);
    {
        uint32_t key_args[3] = { source_surface, 8U, A(color_key) };
        ok("set source color key for opaque BltFast",
           call("IDirectDrawSurface::SetColorKey", 3, key_args) == 0U);
    }

    memset(source_record, 0, SPINWIN_SURFACE_RECORD_SIZE);
    source_record[4] = source_surface; /* surface-record interface at +0x10 */

    MEM32(UINT32_C(0x008ECE80)) = backbuffer;
    MEM32(UINT32_C(0x008ECCC0)) = 0U;
    MEM32(UINT32_C(0x008ECE78)) = 7U;
    MEM32(UINT32_C(0x008ECF1C)) = 0U;
    MEM32(UINT32_C(0x008ECF40)) = 5U;
    MEM32(UINT32_C(0x008ED550)) = 0U;

    g_esi = UINT32_C(0x11112222);
    g_edi = UINT32_C(0x33334444);
    g_ebx = UINT32_C(0x55556666);
    g_ebp = UINT32_C(0x77778888);

    args = guest_stack + 128;
    {
        const uint32_t stack_va = hle_va(args);
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        MEM32(stack_va + 4U) = UINT32_MAX; /* destination x = -1 */
        MEM32(stack_va + 8U) = 1U;
        MEM32(stack_va + 0x0CU) = hle_va(source_record);
        MEM32(stack_va + 0x10U) = 0U;
        MEM32(stack_va + 0x14U) = 0U;
        MEM32(stack_va + 0x18U) = 4U;
        MEM32(stack_va + 0x1CU) = 2U;
        g_esp = stack_va;
        sub_0040DFB0();
        ok("opaque BltFast clips and preserves callee-saved registers",
           g_eax == UINT32_MAX && g_esp == stack_va + 4U &&
           g_esi == UINT32_C(0x11112222) &&
           g_edi == UINT32_C(0x33334444) &&
           g_ebx == UINT32_C(0x55556666) &&
           g_ebp == UINT32_C(0x77778888));
    }
    ok("flags=0 copies a source color-key pixel instead of skipping it",
       *pixel16(dst, 0, 1) == UINT16_C(0x1234) &&
       *pixel16(dst, 1, 1) == UINT16_C(0x2222) &&
       *pixel16(dst, 2, 1) == UINT16_C(0x3333) &&
       *pixel16(dst, 3, 1) == UINT16_C(0xAAAA));

    memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
    {
        const uint32_t stack_va = hle_va(args);
        g_esp = stack_va;
        sub_0040E0E0();
        ok("keyed BltFast clips and preserves callee-saved registers",
           g_eax == UINT32_MAX && g_esp == stack_va + 4U &&
           g_esi == UINT32_C(0x11112222) &&
           g_edi == UINT32_C(0x33334444) &&
           g_ebx == UINT32_C(0x55556666) &&
           g_ebp == UINT32_C(0x77778888));
    }
    ok("flags=1 skips the inclusive source color-key value",
       *pixel16(dst, 0, 1) == UINT16_C(0xAAAA) &&
       *pixel16(dst, 1, 1) == UINT16_C(0x2222) &&
       *pixel16(dst, 2, 1) == UINT16_C(0x3333) &&
       *pixel16(dst, 3, 1) == UINT16_C(0xAAAA));

    {
        const uint32_t stack_va = hle_va(args);
        MEM32(stack_va + 4U) = 20U;
        g_esp = stack_va;
        sub_0040DFB0();
        ok("fully clipped BltFast returns false without changing pixels",
           g_eax == 0U && *pixel16(dst, 0, 1) == UINT16_C(0xAAAA));
    }

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(UINT32_C(0x008ECCC0)) = 0U;
    MEM32(UINT32_C(0x008ECE78)) = 0U;
    MEM32(UINT32_C(0x008ECF1C)) = 0U;
    MEM32(UINT32_C(0x008ECF40)) = 0U;
    MEM32(UINT32_C(0x008ED550)) = 0U;

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();
    hle_free(color_key);
    hle_free(source_record);
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}


static void test_masked_backbuffer_blit_entry(void)
{
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000),
                                         UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint8_t *mask = NULL;
    uint32_t *resource = NULL;
    uint32_t backbuffer = 0U;
    uint32_t resource_va;
    uint32_t *args;
    uint32_t stack_va;
    surf_t *dst = NULL;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    static const uint8_t forward_mask[12] = {
        0U, 0xFFU, 0xFFU, 0U,
        0xFFU, 0U, 0xFFU, 0U,
        0xFFU, 0xFFU, 0U, 0U
    };
    static const uint8_t reverse_mask[12] = {
        0xFFU, 0U, 0U, 0U,
        0U, 0U, 0xFFU, 0U,
        0xFFU, 0U, 0U, 0U
    };

    ok("reserve guest globals for masked backbuffer draw",
       base == UINT32_C(0x008E0000));
    if (base == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(1024U);
    mask = (uint8_t *)hle_alloc(12U);
    resource = (uint32_t *)hle_alloc(0x48U);
    ok("allocate masked blit guest inputs",
       guest_stack != NULL && mask != NULL && resource != NULL);
    if (guest_stack == NULL || mask == NULL || resource == NULL) {
        if (resource != NULL) hle_free(resource);
        if (mask != NULL) hle_free(mask);
        if (guest_stack != NULL) hle_free(guest_stack);
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    memset(resource, 0, 0x48U);
    memcpy(mask, forward_mask, sizeof(forward_mask));
    resource[1] = 4U;                 /* mask width, guest +0x04 */
    resource[2] = 3U;                 /* mask height, guest +0x08 */
    resource[9] = A(mask);            /* transparency mask, guest +0x24 */
    resource_va = A(resource);

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    backbuffer = surface(8, 6, 0);
    dst = hle_dd_surf(backbuffer);
    ok("create 16-bit masked-blit backbuffer",
       backbuffer != 0U && dst != NULL);
    if (dst != NULL) {
        MEM32(UINT32_C(0x008ECE80)) = backbuffer;
        MEM32(UINT32_C(0x008ECCB0)) = 16U;
        MEM32(UINT32_C(0x008ECCC0)) = 0U;
        MEM32(UINT32_C(0x008ECE78)) = 7U;
        MEM32(UINT32_C(0x008ECF1C)) = 0U;
        MEM32(UINT32_C(0x008ECF40)) = 5U;
        MEM32(UINT32_C(0x008ED550)) = 0U;
        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);

        args = guest_stack + 128;
        stack_va = A(args);
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        MEM32(stack_va + 4U) = UINT32_MAX;       /* destination x = -1 */
        MEM32(stack_va + 8U) = 1U;
        MEM32(stack_va + 0x0CU) = resource_va;
        MEM32(stack_va + 0x10U) = 0U;            /* source x */
        MEM32(stack_va + 0x14U) = 0U;            /* source y */
        MEM32(stack_va + 0x18U) = 3U;            /* width */
        MEM32(stack_va + 0x1CU) = 2U;            /* height */
        MEM32(stack_va + 0x20U) = 0U;            /* primary/forward mode */

        g_esi = UINT32_C(0x11112222);
        g_edi = UINT32_C(0x33334444);
        g_ebx = UINT32_C(0x55556666);
        g_ebp = UINT32_C(0x77778888);
        g_esp = stack_va;
        sub_0040E210();
        ok("masked draw clips, locks, unlocks and preserves registers",
           g_eax == UINT32_MAX && g_esp == stack_va + 4U &&
           g_esi == UINT32_C(0x11112222) &&
           g_edi == UINT32_C(0x33334444) &&
           g_ebx == UINT32_C(0x55556666) &&
           g_ebp == UINT32_C(0x77778888) && dst->locks == 0);
        ok("zero mask pixels preserve backbuffer and opaque mask pixels paint light gray",
           *pixel16(dst, 0, 1) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 1, 1) == UINT16_C(0xF79E) &&
           *pixel16(dst, 0, 2) == UINT16_C(0xF79E) &&
           *pixel16(dst, 1, 2) == UINT16_C(0xAAAA));

        /* A non-null secondary surface plus a nonzero eighth argument
           reverses the mask source within each row. */
        memcpy(mask, reverse_mask, sizeof(reverse_mask));
        resource[13] = 1U;             /* optional secondary surface, +0x34 */
        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
        MEM32(stack_va + 4U) = 0U;
        MEM32(stack_va + 8U) = 3U;
        MEM32(stack_va + 0x18U) = 3U;
        MEM32(stack_va + 0x1CU) = 2U;
        MEM32(stack_va + 0x20U) = 1U;
        g_esp = stack_va;
        sub_0040E210();
        ok("secondary-surface mode traverses mask pixels right-to-left",
           g_eax == UINT32_MAX && g_esp == stack_va + 4U &&
           dst->locks == 0 &&
           *pixel16(dst, 0, 3) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 1, 3) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 2, 3) == UINT16_C(0xF79E) &&
           *pixel16(dst, 0, 4) == UINT16_C(0xF79E) &&
           *pixel16(dst, 1, 4) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 2, 4) == UINT16_C(0xAAAA));

        MEM32(stack_va + 4U) = 20U;     /* wholly to the right of the clip */
        MEM32(stack_va + 0x20U) = 0U;
        g_esp = stack_va;
        sub_0040E210();
        ok("fully clipped masked draw returns zero without leaving a lock",
           g_eax == 0U && g_esp == stack_va + 4U && dst->locks == 0);
    }

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(UINT32_C(0x008ECCB0)) = 0U;
    MEM32(UINT32_C(0x008ECCC0)) = 0U;
    MEM32(UINT32_C(0x008ECE78)) = 0U;
    MEM32(UINT32_C(0x008ECF1C)) = 0U;
    MEM32(UINT32_C(0x008ECF40)) = 0U;
    MEM32(UINT32_C(0x008ED550)) = 0U;
    if (backbuffer != 0U) {
        const uint32_t release_args[1] = { backbuffer };
        (void)call("IDirectDrawSurface::Release", 1, release_args);
    }

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(resource);
    hle_free(mask);
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}


static void test_extended_blit_entry_wraps_real_backbuffer(void)
{
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL, *source_record = NULL, *color_key = NULL;
    uint32_t *args, stack_va, destination_surface = 0U, source_surface = 0U;
    surf_t *dst = NULL, *src = NULL;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;

    ok("reserve guest globals for extended blit entry", base == UINT32_C(0x008E0000));
    if (base == 0U) return;
    guest_stack = (uint32_t *)hle_alloc(1024U);
    source_record = (uint32_t *)hle_alloc(SPINWIN_SURFACE_RECORD_SIZE);
    color_key = (uint32_t *)hle_alloc(8U);
    ok("allocate extended blit guest data",
       guest_stack != NULL && source_record != NULL && color_key != NULL);
    if (guest_stack == NULL || source_record == NULL || color_key == NULL) {
        if (color_key != NULL) hle_free(color_key);
        if (source_record != NULL) hle_free(source_record);
        if (guest_stack != NULL) hle_free(guest_stack);
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    destination_surface = surface(8, 6, 0);
    source_surface = surface(6, 4, 0);
    dst = hle_dd_surf(destination_surface);
    src = hle_dd_surf(source_surface);
    ok("create extended blit source and destination surfaces", dst != NULL && src != NULL);
    if (dst != NULL && src != NULL) {
        for (int y = 0; y < src->h; ++y)
            for (int x = 0; x < src->w; ++x)
                *pixel16(src, x, y) =
                    (uint16_t)(UINT16_C(0x1000) + (uint32_t)(y * src->w + x));

        color_key[0] = color_key[1] = UINT32_C(0xF81F);
        {
            const uint32_t key_args[3] = { source_surface, 8U, A(color_key) };
            ok("configure source key for extended blit",
               call("IDirectDrawSurface::SetColorKey", 3, key_args) == 0U);
        }
        memset(source_record, 0, SPINWIN_SURFACE_RECORD_SIZE);
        source_record[4] = source_surface;
        MEM32(UINT32_C(0x008ECE80)) = destination_surface;
        MEM32(UINT32_C(0x008ECBA8)) = 8U;
        MEM32(UINT32_C(0x008ECE84)) = 6U;
        MEM32(UINT32_C(0x008ECCB0)) = 16U;
        MEM32(UINT32_C(0x008ECCC0)) = 0U;
        MEM32(UINT32_C(0x008ECE78)) = 7U;
        MEM32(UINT32_C(0x008ECF1C)) = 0U;
        MEM32(UINT32_C(0x008ECF40)) = 5U;
        MEM32(UINT32_C(0x008ED550)) = 0U;

        args = guest_stack + 128;
        stack_va = A(args);
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        MEM32(stack_va + 4U) = 6U;
        MEM32(stack_va + 8U) = 4U;
        MEM32(stack_va + 0x0CU) = A(source_record);
        MEM32(stack_va + 0x10U) = 0U;
        MEM32(stack_va + 0x14U) = 0U;
        MEM32(stack_va + 0x18U) = 4U;
        MEM32(stack_va + 0x1CU) = 3U;
        MEM32(stack_va + 0x20U) = 5U;              /* horizontal + positive-Y wrap */

        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
        g_ecx = UINT32_C(0xA1A2A3A4);
        g_esi = UINT32_C(0x11112222);
        g_edi = UINT32_C(0x33334444);
        g_ebx = UINT32_C(0x55556666);
        g_ebp = UINT32_C(0x77778888);
        g_esp = stack_va;
        sub_0040E5E0();
        ok("four-piece wrap submits every rectangle and restores callee-saved registers",
           g_esp == stack_va + 4U && g_ecx == UINT32_C(0xA1A2A3A4) &&
           g_esi == UINT32_C(0x11112222) && g_edi == UINT32_C(0x33334444) &&
           g_ebx == UINT32_C(0x55556666) && g_ebp == UINT32_C(0x77778888) &&
           dst->locks == 0);
        ok("four-piece wrap copies upper-left and upper-right source pieces",
           *pixel16(dst, 6, 4) == UINT16_C(0x1000) &&
           *pixel16(dst, 7, 4) == UINT16_C(0x1001) &&
           *pixel16(dst, 0, 4) == UINT16_C(0x1002) &&
           *pixel16(dst, 1, 4) == UINT16_C(0x1003) &&
           *pixel16(dst, 6, 5) == UINT16_C(0x1006) &&
           *pixel16(dst, 7, 5) == UINT16_C(0x1007) &&
           *pixel16(dst, 0, 5) == UINT16_C(0x1008) &&
           *pixel16(dst, 1, 5) == UINT16_C(0x1009));
        ok("four-piece wrap copies both lower pieces and preserves outside pixels",
           *pixel16(dst, 6, 0) == UINT16_C(0x100C) &&
           *pixel16(dst, 7, 0) == UINT16_C(0x100D) &&
           *pixel16(dst, 0, 0) == UINT16_C(0x100E) &&
           *pixel16(dst, 1, 0) == UINT16_C(0x100F) &&
           *pixel16(dst, 2, 4) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 2, 0) == UINT16_C(0xAAAA));

        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
        MEM32(stack_va + 4U) = 2U;
        MEM32(stack_va + 8U) = UINT32_MAX;
        MEM32(stack_va + 0x14U) = 1U;
        MEM32(stack_va + 0x18U) = 2U;
        MEM32(stack_va + 0x1CU) = 2U;
        MEM32(stack_va + 0x20U) = 2U;
        g_esp = stack_va;
        sub_0040E5E0();
        ok("negative-Y correction adds one screen height then splits",
           g_esp == stack_va + 4U && dst->locks == 0 &&
           *pixel16(dst, 2, 5) == UINT16_C(0x1006) &&
           *pixel16(dst, 3, 5) == UINT16_C(0x1007) &&
           *pixel16(dst, 2, 0) == UINT16_C(0x100C) &&
           *pixel16(dst, 3, 0) == UINT16_C(0x100D));

        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
        MEM32(stack_va + 4U) = UINT32_MAX;
        MEM32(stack_va + 8U) = 1U;
        MEM32(stack_va + 0x14U) = 0U;
        MEM32(stack_va + 0x18U) = 3U;
        MEM32(stack_va + 0x1CU) = 1U;
        MEM32(stack_va + 0x20U) = 1U;
        g_esp = stack_va;
        sub_0040E5E0();
        ok("negative-X correction normalizes once then emits two pieces",
           g_esp == stack_va + 4U &&
           *pixel16(dst, 7, 1) == UINT16_C(0x1000) &&
           *pixel16(dst, 0, 1) == UINT16_C(0x1001) &&
           *pixel16(dst, 1, 1) == UINT16_C(0x1002) &&
           *pixel16(dst, 2, 1) == UINT16_C(0xAAAA));

        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
        MEM32(stack_va + 4U) = 6U;
        MEM32(stack_va + 8U) = 1U;
        MEM32(stack_va + 0x18U) = 2U;
        g_esp = stack_va;
        sub_0040E5E0();
        ok("exact horizontal boundary remains a single in-range copy",
           *pixel16(dst, 6, 1) == UINT16_C(0x1000) &&
           *pixel16(dst, 7, 1) == UINT16_C(0x1001) &&
           *pixel16(dst, 0, 1) == UINT16_C(0xAAAA));
    }

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(UINT32_C(0x008ECBA8)) = 0U;
    MEM32(UINT32_C(0x008ECE84)) = 0U;
    MEM32(UINT32_C(0x008ECCB0)) = 0U;
    MEM32(UINT32_C(0x008ECCC0)) = 0U;
    MEM32(UINT32_C(0x008ECE78)) = 0U;
    MEM32(UINT32_C(0x008ECF1C)) = 0U;
    MEM32(UINT32_C(0x008ECF40)) = 0U;
    MEM32(UINT32_C(0x008ED550)) = 0U;
    if (source_surface != 0U) {
        const uint32_t release_args[1] = { source_surface };
        (void)call("IDirectDrawSurface::Release", 1, release_args);
    }
    if (destination_surface != 0U) {
        const uint32_t release_args[1] = { destination_surface };
        (void)call("IDirectDrawSurface::Release", 1, release_args);
    }

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();
    hle_free(color_key);
    hle_free(source_record);
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}

extern void sub_0040E780(void);

static void test_mask_extended_blit_entry_wraps_real_backbuffer(void)
{
    const uint32_t base = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint8_t *mask = NULL;
    uint32_t *resource = NULL;
    uint32_t backbuffer = 0U, resource_va = 0U, stack_va = 0U;
    surf_t *dst = NULL;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    static const uint8_t split_mask[12] = {
        0U, 0xFFU, 0xFFU, 0U,
        0xFFU, 0U, 0U, 0xFFU,
        0xFFU, 0xFFU, 0U, 0U
    };
    static const uint8_t reverse_mask[12] = {
        0xFFU, 0U, 0U, 0xFFU,
        0U, 0U, 0U, 0U,
        0U, 0U, 0U, 0U
    };

    ok("reserve guest globals for masked extended blit", base == UINT32_C(0x008E0000));
    if (base == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(1024U);
    mask = (uint8_t *)hle_alloc(12U);
    resource = (uint32_t *)hle_alloc(0x48U);
    ok("allocate masked extended-blit guest inputs",
       guest_stack != NULL && mask != NULL && resource != NULL);
    if (guest_stack == NULL || mask == NULL || resource == NULL) {
        if (resource != NULL) hle_free(resource);
        if (mask != NULL) hle_free(mask);
        if (guest_stack != NULL) hle_free(guest_stack);
        hle_vm_release(base, UINT32_C(0x2000));
        return;
    }

    memset(resource, 0, 0x48U);
    resource[1] = 4U;
    resource[2] = 3U;
    resource[9] = A(mask);
    resource_va = A(resource);

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    backbuffer = surface(8, 6, 0);
    dst = hle_dd_surf(backbuffer);
    ok("create 16-bit masked extended-blit backbuffer", backbuffer != 0U && dst != NULL);
    if (dst != NULL) {
        MEM32(UINT32_C(0x008ECE80)) = backbuffer;
        MEM32(UINT32_C(0x008ECBA8)) = 8U;
        MEM32(UINT32_C(0x008ECE84)) = 6U;
        MEM32(UINT32_C(0x008ECCB0)) = 16U;
        MEM32(UINT32_C(0x008ECCC0)) = 0U;
        MEM32(UINT32_C(0x008ECE78)) = 7U;
        MEM32(UINT32_C(0x008ECF1C)) = 0U;
        MEM32(UINT32_C(0x008ECF40)) = 5U;
        MEM32(UINT32_C(0x008ED550)) = 0U;

        uint32_t *args = guest_stack + 128;
        stack_va = A(args);
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        MEM32(stack_va + 4U) = 6U;
        MEM32(stack_va + 8U) = 4U;
        MEM32(stack_va + 0x0CU) = resource_va;
        MEM32(stack_va + 0x10U) = 0U;
        MEM32(stack_va + 0x14U) = 0U;
        MEM32(stack_va + 0x18U) = 4U;
        MEM32(stack_va + 0x1CU) = 3U;
        MEM32(stack_va + 0x20U) = 0U; /* sub_0040E210 source-adjustment argument */
        MEM32(stack_va + 0x24U) = 5U; /* horizontal + positive-Y wrap */

        memcpy(mask, split_mask, sizeof(split_mask));
        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
        g_esi = UINT32_C(0x11112222);
        g_edi = UINT32_C(0x33334444);
        g_ebx = UINT32_C(0x55556666);
        g_ebp = UINT32_C(0x77778888);
        g_esp = stack_va;
        sub_0040E780();
        ok("four-piece masked wrap preserves registers, stack and lock state",
           g_eax == UINT32_MAX && g_esp == stack_va + 4U &&
           g_esi == UINT32_C(0x11112222) &&
           g_edi == UINT32_C(0x33334444) &&
           g_ebx == UINT32_C(0x55556666) &&
           g_ebp == UINT32_C(0x77778888) && dst->locks == 0);
        ok("four-piece masked wrap paints the expected source-mask quadrants",
           *pixel16(dst, 6, 4) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 7, 4) == UINT16_C(0xF79E) &&
           *pixel16(dst, 0, 4) == UINT16_C(0xF79E) &&
           *pixel16(dst, 1, 4) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 6, 5) == UINT16_C(0xF79E) &&
           *pixel16(dst, 7, 5) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 0, 5) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 1, 5) == UINT16_C(0xF79E) &&
           *pixel16(dst, 6, 0) == UINT16_C(0xF79E) &&
           *pixel16(dst, 7, 0) == UINT16_C(0xF79E) &&
           *pixel16(dst, 0, 0) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 1, 0) == UINT16_C(0xAAAA));

        /* With a secondary surface and arg 8 set, horizontal pieces consume
           the source ranges from right to left while each range is reversed. */
        memcpy(mask, reverse_mask, sizeof(reverse_mask));
        resource[13] = 1U;
        memset(dst->px, 0xAA, (size_t)dst->pitch * (size_t)dst->h);
        MEM32(stack_va + 4U) = 6U;
        MEM32(stack_va + 8U) = 2U;
        MEM32(stack_va + 0x18U) = 4U;
        MEM32(stack_va + 0x1CU) = 1U;
        MEM32(stack_va + 0x20U) = 1U;
        MEM32(stack_va + 0x24U) = 1U; /* horizontal wrap only */
        g_esp = stack_va;
        sub_0040E780();
        ok("mirrored horizontal wrap reverses source segments across the seam",
           g_eax == UINT32_MAX && g_esp == stack_va + 4U && dst->locks == 0 &&
           *pixel16(dst, 6, 2) == UINT16_C(0xF79E) &&
           *pixel16(dst, 7, 2) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 0, 2) == UINT16_C(0xAAAA) &&
           *pixel16(dst, 1, 2) == UINT16_C(0xF79E));
    }

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(UINT32_C(0x008ECBA8)) = 0U;
    MEM32(UINT32_C(0x008ECE84)) = 0U;
    MEM32(UINT32_C(0x008ECCB0)) = 0U;
    MEM32(UINT32_C(0x008ECCC0)) = 0U;
    MEM32(UINT32_C(0x008ECE78)) = 0U;
    MEM32(UINT32_C(0x008ECF1C)) = 0U;
    MEM32(UINT32_C(0x008ECF40)) = 0U;
    MEM32(UINT32_C(0x008ED550)) = 0U;
    if (backbuffer != 0U) {
        const uint32_t release_args[1] = { backbuffer };
        (void)call("IDirectDrawSurface::Release", 1, release_args);
    }

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(resource);
    hle_free(mask);
    hle_free(guest_stack);
    hle_vm_release(base, UINT32_C(0x2000));
}

extern void sub_0040E9C0(void);

static void test_frame_flip_entry_dispatches_primary_vtable(void)
{
    const uint32_t globals = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t *private_vtable = NULL;
    uint32_t front = 0U, back = 0U, stack_va = 0U;
    uint32_t original_vtable = 0U, error_flip_va = 0U;
    surf_t *front_state = NULL, *back_state = NULL;
    uint16_t *front_pixels = NULL, *back_pixels = NULL;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t attach_args[2];

    ok("reserve guest globals for frame Flip", globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;
    guest_stack = (uint32_t *)hle_alloc(1024U);
    ok("allocate frame Flip guest stack", guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(globals, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    front = surface(3, 2, 0);
    back = surface(3, 2, 0);
    front_state = hle_dd_surf(front);
    back_state = hle_dd_surf(back);
    ok("create primary and attached back surfaces",
       front != 0U && back != 0U && front_state != NULL && back_state != NULL);
    if (front_state != NULL && back_state != NULL) {
        attach_args[0] = front;
        attach_args[1] = back;
        ok("attach back surface for Flip",
           call("IDirectDrawSurface::AddAttachedSurface", 2, attach_args) == 0U);

        *pixel16(front_state, 0, 0) = UINT16_C(0x1234);
        *pixel16(back_state, 0, 0) = UINT16_C(0xABCD);
        front_pixels = (uint16_t *)front_state->px;
        back_pixels = (uint16_t *)back_state->px;

        stack_va = A(guest_stack + 128);
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        MEM32(UINT32_C(0x008ECE80)) = back;
        MEM32(UINT32_C(0x008ECF18)) = front;
        g_esp = stack_va;
        sub_0040E9C0();
        ok("frame Flip calls vtable slot +0x2C and returns DD_OK",
           g_eax == 0U && g_esp == stack_va + 4U);
        ok("successful frame Flip exchanges front/back pixel storage",
           front_state->px == (uint8_t *)back_pixels &&
           back_state->px == (uint8_t *)front_pixels &&
           *pixel16(front_state, 0, 0) == UINT16_C(0xABCD) &&
           *pixel16(back_state, 0, 0) == UINT16_C(0x1234));

        /* A private vtable copy lets the error path be exercised without
           altering the shared DirectDraw surface vtable used by other tests. */
        original_vtable = MEM32(front);
        private_vtable = (uint32_t *)hle_alloc(12U * sizeof(uint32_t));
        error_flip_va = hle_resolve("IDirectDrawSurface::GetColorKey");
        ok("allocate private vtable and resolve an error-returning method",
           private_vtable != NULL && original_vtable != 0U && error_flip_va != 0U);
        if (private_vtable != NULL && original_vtable != 0U && error_flip_va != 0U) {
            memcpy(private_vtable, hle_ptr(original_vtable),
                   12U * sizeof(uint32_t));
            private_vtable[11] = error_flip_va;
            MEM32(front) = A(private_vtable);
            front_pixels = (uint16_t *)front_state->px;
            back_pixels = (uint16_t *)back_state->px;
            g_esp = stack_va;
            sub_0040E9C0();
            ok("frame Flip propagates a non-retry HRESULT without swapping surfaces",
               g_eax == UINT32_C(0x887600D7) &&
               g_flag_k == FK_CMP && g_esp == stack_va + 4U &&
               front_state->px == (uint8_t *)front_pixels &&
               back_state->px == (uint8_t *)back_pixels);
            MEM32(front) = original_vtable;
        }

        /* A zero backbuffer global skips the vtable call altogether. */
        front_pixels = (uint16_t *)front_state->px;
        back_pixels = (uint16_t *)back_state->px;
        MEM32(UINT32_C(0x008ECE80)) = 0U;
        g_esp = stack_va;
        sub_0040E9C0();
        ok("frame Flip is a no-op when the backbuffer global is null",
           g_eax == 0U && g_flag_k == FK_TEST &&
           g_esp == stack_va + 4U &&
           front_state->px == (uint8_t *)front_pixels &&
           back_state->px == (uint8_t *)back_pixels);
    }

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(UINT32_C(0x008ECF18)) = 0U;
    if (front != 0U) {
        const uint32_t args[1] = { front };
        (void)call("IDirectDrawSurface::Release", 1, args);
    }
    if (back != 0U) {
        const uint32_t args[1] = { back };
        (void)call("IDirectDrawSurface::Release", 1, args);
        (void)call("IDirectDrawSurface::Release", 1, args);
    }

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    if (private_vtable != NULL) hle_free(private_vtable);
    hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}

extern void sub_0040E9F0(void);

static uint32_t g_windowed_present_blt_args[6];
static uint32_t g_windowed_present_blt_calls;

static void test_windowed_present_blt_capture(void)
{
    for (int i = 0; i < 6; ++i)
        g_windowed_present_blt_args[i] = A32(i);
    g_windowed_present_blt_calls++;
    RET(UINT32_C(0x12345678), 6);
}



static void test_windowed_present_entry_blits_backbuffer_to_client_rect(void)
{
    const uint32_t globals = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    const uint32_t iat_page = hle_vm_reserve(UINT32_C(0x0041D000), UINT32_C(0x1000));
    uint32_t *guest_stack = NULL;
    uint32_t *private_vtable = NULL;
    uint8_t *title = NULL;
    uint32_t front = 0U, back = 0U, window = 0U, stack_va = 0U;
    uint32_t original_vtable = 0U, capture_blt = 0U;
    surf_t *front_state = NULL, *back_state = NULL;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    static const win32hle_shim test_shims[] = {
        { "SpinWinTest::BltCapture", test_windowed_present_blt_capture },
        { 0, 0 }
    };

    ok("reserve guest globals for windowed present", globals == UINT32_C(0x008E0000));
    ok("reserve the game's User32 import slots (64-KB allocation base)", iat_page == UINT32_C(0x00410000));
    if (globals == 0U || iat_page == 0U) {
        if (globals != 0U) hle_vm_release(globals, UINT32_C(0x2000));
        if (iat_page != 0U) hle_vm_release(iat_page, UINT32_C(0x1000));
        return;
    }

    guest_stack = (uint32_t *)hle_alloc(1024U);
    title = (uint8_t *)hle_alloc(32U);
    ok("allocate windowed-present guest data", guest_stack != NULL && title != NULL);
    if (guest_stack == NULL || title == NULL) goto cleanup_unlocked;
    strcpy((char *)title, "present-test");

    ok("register a Blt argument-capture shim", win32hle_register(test_shims) == 1);
    capture_blt = hle_resolve("SpinWinTest::BltCapture");
    ok("resolve the Blt capture shim", capture_blt != 0U);

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    front = surface(24, 20, 0);
    back = surface(4, 3, 0);
    front_state = hle_dd_surf(front);
    back_state = hle_dd_surf(back);

    {
        const uint32_t create_args[12] = {
            0U, UINT32_C(0x82), A(title), 0U,
            7U, 9U, 4U, 3U, 0U, 0U, 0U, 0U
        };
        window = call("CreateWindowExA", 12, create_args);
    }
    ok("create test window with a nonzero screen origin", window != 0U);
    ok("create primary and backbuffer surfaces",
       front != 0U && back != 0U && front_state != NULL && back_state != NULL);

    if (window != 0U && front_state != NULL && back_state != NULL &&
        capture_blt != 0U) {
        for (int y = 0; y < front_state->h; ++y)
            for (int x = 0; x < front_state->w; ++x)
                *pixel16(front_state, x, y) = UINT16_C(0xAAAA);
        for (int y = 0; y < back_state->h; ++y)
            for (int x = 0; x < back_state->w; ++x)
                *pixel16(back_state, x, y) =
                    (uint16_t)(UINT16_C(0x5000) + (uint16_t)(y * back_state->w + x));

        MEM32(UINT32_C(0x008ECBA4)) = window;
        MEM32(UINT32_C(0x008ECE80)) = back;
        MEM32(UINT32_C(0x008ECF18)) = front;
        MEM32(UINT32_C(0x0041D158)) = hle_resolve("GetClientRect");
        MEM32(UINT32_C(0x0041D134)) = hle_resolve("ClientToScreen");

        stack_va = A(guest_stack + 128);
        MEM32(stack_va) = UINT32_C(0xDEADC0DE);
        g_esp = stack_va;
        sub_0040E9F0();

        {
            int copied = 1;
            for (int y = 0; y < back_state->h; ++y)
                for (int x = 0; x < back_state->w; ++x) {
                    const uint16_t expected =
                        (uint16_t)(UINT16_C(0x5000) + (uint16_t)(y * back_state->w + x));
                    if (*pixel16(front_state, x + 7, y + 9) != expected)
                        copied = 0;
                }
            ok("windowed present Blt copies backbuffer at the screen-space client origin",
               copied);
        }
        ok("windowed present leaves pixels outside the client rectangle untouched",
           *pixel16(front_state, 6, 9) == UINT16_C(0xAAAA) &&
           *pixel16(front_state, 11, 9) == UINT16_C(0xAAAA) &&
           *pixel16(front_state, 7, 8) == UINT16_C(0xAAAA) &&
           *pixel16(front_state, 7, 12) == UINT16_C(0xAAAA));
        ok("windowed present returns Blt's HRESULT and the original ret-4 stack shape",
           g_eax == 0U && g_esp == stack_va + 4U && g_flag_k == FK_ADD);

        /* Replace only slot +0x14 on a private vtable copy to verify the exact
           destination RECT and all six arguments passed by the recovered code. */
        original_vtable = MEM32(front);
        private_vtable = (uint32_t *)hle_alloc(12U * sizeof(uint32_t));
        ok("allocate a private primary-surface vtable",
           private_vtable != NULL && original_vtable != 0U);
        if (private_vtable != NULL && original_vtable != 0U) {
            memcpy(private_vtable, hle_ptr(original_vtable),
                   12U * sizeof(uint32_t));
            private_vtable[5] = capture_blt;
            MEM32(front) = A(private_vtable);
            g_windowed_present_blt_calls = 0U;
            g_esp = stack_va;
            sub_0040E9F0();

            {
                const uint32_t rect = g_windowed_present_blt_args[1];
                ok("windowed present dispatches Blt through vtable slot +0x14",
                   g_windowed_present_blt_calls == 1U &&
                   g_windowed_present_blt_args[0] == front &&
                   g_windowed_present_blt_args[2] == back);
                ok("windowed present passes screen RECT, NULL source RECT, DDBLT_WAIT and NULL effects",
                   rect != 0U &&
                   MEM32(rect) == 7U && MEM32(rect + 4U) == 9U &&
                   MEM32(rect + 8U) == 11U && MEM32(rect + 12U) == 12U &&
                   g_windowed_present_blt_args[3] == 0U &&
                   g_windowed_present_blt_args[4] == UINT32_C(0x01000000) &&
                   g_windowed_present_blt_args[5] == 0U);
            }
            ok("windowed present propagates the Blt return value",
               g_eax == UINT32_C(0x12345678) && g_esp == stack_va + 4U);
            MEM32(front) = original_vtable;
        }
    }

    MEM32(UINT32_C(0x008ECBA4)) = 0U;
    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(UINT32_C(0x008ECF18)) = 0U;
    MEM32(UINT32_C(0x0041D158)) = 0U;
    MEM32(UINT32_C(0x0041D134)) = 0U;
    if (window != 0U) {
        const uint32_t args[1] = { window };
        (void)call("DestroyWindow", 1, args);
    }
    if (front != 0U) {
        const uint32_t args[1] = { front };
        (void)call("IDirectDrawSurface::Release", 1, args);
    }
    if (back != 0U) {
        const uint32_t args[1] = { back };
        (void)call("IDirectDrawSurface::Release", 1, args);
    }

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

cleanup_unlocked:
    if (private_vtable != NULL) hle_free(private_vtable);
    if (title != NULL) hle_free(title);
    if (guest_stack != NULL) hle_free(guest_stack);
    hle_vm_release(iat_page, UINT32_C(0x1000));
    hle_vm_release(globals, UINT32_C(0x2000));
}

extern void sub_0040EAA0(void);
extern void sub_0040EB80(void);

static uint32_t g_text_release_surface;
static uint32_t g_text_release_hdc;
static uint32_t g_text_release_calls;

static void test_text_release_dc_capture(void)
{
    const uint32_t args[2] = { A32(0), A32(1) };
    g_text_release_surface = args[0];
    g_text_release_hdc = args[1];
    g_text_release_calls++;
    RET(call("IDirectDrawSurface::ReleaseDC", 2, args), 2);
}

static void test_backbuffer_text_renderer_uses_surface_dc(void)
{
    const uint32_t globals = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t *private_vtable = NULL;
    char *text = NULL, *face = NULL;
    uint32_t back = 0U, stack_va = 0U;
    uint32_t original_vtable = 0U, capture_release = 0U;
    surf_t *state = NULL;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t before_generation = 0U;
    uint32_t changed_pixels = 0U;
    static const win32hle_shim test_shims[] = {
        { "SpinWinTest::ReleaseDC", test_text_release_dc_capture },
        { 0, 0 }
    };

    ok("reserve guest globals for backbuffer text", globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(1024U);
    text = (char *)hle_alloc(16U);
    face = (char *)hle_alloc(32U);
    ok("allocate text-renderer guest arguments",
       guest_stack != NULL && text != NULL && face != NULL);
    if (guest_stack == NULL || text == NULL || face == NULL) goto cleanup_unlocked;
    strcpy(text, "SpinWin");
    strcpy(face, "Arial");

    ok("register a ReleaseDC observation shim", win32hle_register(test_shims) == 1);
    capture_release = hle_resolve("SpinWinTest::ReleaseDC");
    ok("resolve the ReleaseDC observation shim", capture_release != 0U);

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    back = surface(96, 40, 0);
    state = hle_dd_surf(back);
    ok("create backbuffer for GDI text", back != 0U && state != NULL);
    if (back != 0U && state != NULL && capture_release != 0U) {
        for (int y = 0; y < state->h; ++y)
            for (int x = 0; x < state->w; ++x)
                *pixel16(state, x, y) = UINT16_C(0x001F);

        original_vtable = MEM32(back);
        private_vtable = (uint32_t *)hle_alloc(27U * sizeof(uint32_t));
        ok("allocate a private backbuffer vtable",
           private_vtable != NULL && original_vtable != 0U);
        if (private_vtable != NULL && original_vtable != 0U) {
            memcpy(private_vtable, hle_ptr(original_vtable),
                   27U * sizeof(uint32_t));
            private_vtable[26] = capture_release; /* ReleaseDC, vtable +0x68 */
            MEM32(back) = A(private_vtable);

            before_generation = state->gen;
            g_text_release_surface = 0U;
            g_text_release_hdc = 0U;
            g_text_release_calls = 0U;
            MEM32(UINT32_C(0x008ECE80)) = back;

            stack_va = A(guest_stack + 128);
            MEM32(stack_va) = UINT32_C(0xDEADC0DE);
            MEM32(stack_va + 4U) = A(text);
            MEM32(stack_va + 8U) = 5U;
            MEM32(stack_va + 12U) = 5U;
            MEM32(stack_va + 16U) = A(face);
            MEM32(stack_va + 20U) = 10U; /* MulDiv(10, 96, 72) -> 13 px */
            g_esp = stack_va;
            sub_0040EAA0();

            for (int y = 0; y < state->h; ++y)
                for (int x = 0; x < state->w; ++x)
                    if (*pixel16(state, x, y) != UINT16_C(0x001F))
                        changed_pixels++;

            ok("text renderer dispatches ReleaseDC through backbuffer vtable +0x68",
               g_text_release_calls == 1U &&
               g_text_release_surface == back &&
               g_text_release_hdc != 0U);
            ok("text renderer returns the ReleaseDC HRESULT with cdecl ret",
               g_eax == 0U && g_esp == stack_va + 4U &&
               g_edx == g_text_release_hdc);
            ok("ReleaseDC marks the backbuffer as modified",
               state->gen > before_generation);
            if (changed_pixels != 0U)
                ok("GDI TextOut draws visible glyph pixels", 1);
            else
                printf("(no TrueType font available; glyph-pixel check skipped)\n");

            {
                const uint32_t caps_args[2] = { g_text_release_hdc, 90U };
                const uint32_t bk_args[2] = { g_text_release_hdc, 1U };
                ok("LOGPIXELSY reports the standard 96-DPI baseline",
                   call("GetDeviceCaps", 2, caps_args) == 96U);
                ok("the temporary surface DC is released after drawing",
                   call("SetBkMode", 2, bk_args) == 2U);
            }
            ok("text renderer leaves pixels away from the text untouched",
               *pixel16(state, 0, 0) == UINT16_C(0x001F) &&
               *pixel16(state, 95, 39) == UINT16_C(0x001F));
            MEM32(back) = original_vtable;
        }
    }

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    if (back != 0U) {
        const uint32_t args[1] = { back };
        (void)call("IDirectDrawSurface::Release", 1, args);
    }
    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

cleanup_unlocked:
    if (private_vtable != NULL) hle_free(private_vtable);
    if (face != NULL) hle_free(face);
    if (text != NULL) hle_free(text);
    if (guest_stack != NULL) hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}


static void test_backbuffer_text_measure_returns_gdi_text_width(void)
{
    const uint32_t globals = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t *private_vtable = NULL;
    uint32_t *hdc_out = NULL;
    uint32_t *size_out = NULL;
    char *text = NULL, *face = NULL;
    uint32_t back = 0U, stack_va = 0U, reference_hdc = 0U;
    uint32_t original_vtable = 0U, get_dc = 0U, capture_release = 0U;
    uint32_t expected_width = 0U, before_generation = 0U;
    surf_t *state = NULL;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;

    ok("reserve guest globals for text measurement",
       globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(1024U);
    hdc_out = (uint32_t *)hle_alloc(4U);
    size_out = (uint32_t *)hle_alloc(8U);
    text = (char *)hle_alloc(32U);
    face = (char *)hle_alloc(32U);
    ok("allocate text-measure guest arguments",
       guest_stack != NULL && hdc_out != NULL && size_out != NULL &&
       text != NULL && face != NULL);
    if (guest_stack == NULL || hdc_out == NULL || size_out == NULL ||
        text == NULL || face == NULL)
        goto cleanup_unlocked;

    strcpy(text, "SpinWin");
    strcpy(face, "Arial");

    back = surface(160, 48, 0);
    state = hle_dd_surf(back);
    ok("create a backbuffer for text measurement",
       back != 0U && state != NULL);
    if (back == 0U || state == NULL) goto cleanup_unlocked;

    for (int y = 0; y < state->h; ++y)
        for (int x = 0; x < state->w; ++x)
            *pixel16(state, x, y) = UINT16_C(0x001F);

    original_vtable = MEM32(back);
    private_vtable = (uint32_t *)hle_alloc(27U * sizeof(uint32_t));
    ok("allocate a private measurement surface vtable",
       private_vtable != NULL && original_vtable != 0U);
    if (private_vtable == NULL || original_vtable == 0U)
        goto cleanup_surface;

    memcpy(private_vtable, hle_ptr(original_vtable),
           27U * sizeof(uint32_t));
    MEM32(back) = A(private_vtable);
    capture_release = hle_resolve("SpinWinTest::ReleaseDC");
    ok("reuse the ReleaseDC observer from the text-renderer test",
       capture_release != 0U);
    if (capture_release == 0U) goto cleanup_surface;
    private_vtable[26] = capture_release;

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    /* Establish the expected width through the same GDI APIs, independently
     * of the adapter being tested. */
    get_dc = private_vtable[0x44U / 4U];
    {
        const uint32_t args[2] = { back, A(hdc_out) };
        (void)hle_call_guest(get_dc, 2, args);
        reference_hdc = *hdc_out;
    }
    if (reference_hdc != 0U) {
        uint32_t dpi = 0U, scaled_height = 0U, font = 0U, old_font = 0U;
        const uint32_t caps_args[2] = { reference_hdc, 90U };
        dpi = call("GetDeviceCaps", 2, caps_args);
        {
            const uint32_t args[3] = { 10U, dpi, 72U };
            scaled_height = call("MulDiv", 3, args);
        }
        {
            const uint32_t args[14] = {
                0U - scaled_height, 0U, 0U, 0U,
                400U, 0U, 0U, 0U, 0U, 6U, 0U, 3U, 2U, A(face)
            };
            font = call("CreateFontA", 14, args);
        }
        {
            const uint32_t args[2] = { reference_hdc, font };
            old_font = call("SelectObject", 2, args);
        }
        {
            const uint32_t args[4] = {
                reference_hdc, A(text), (uint32_t)strlen(text), A(size_out)
            };
            (void)call("GetTextExtentPoint32A", 4, args);
            expected_width = size_out[0];
        }
        {
            const uint32_t args[2] = { reference_hdc, old_font };
            (void)call("SelectObject", 2, args);
        }
        {
            const uint32_t args[1] = { font };
            (void)call("DeleteObject", 1, args);
        }
        {
            const uint32_t args[2] = { back, reference_hdc };
            (void)hle_call_guest(private_vtable[0x68U / 4U], 2, args);
        }
    }

    before_generation = state->gen;
    g_text_release_surface = 0U;
    g_text_release_hdc = 0U;
    g_text_release_calls = 0U;
    MEM32(UINT32_C(0x008ECE80)) = back;

    stack_va = A(guest_stack + 128);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);
    MEM32(stack_va + 4U) = A(text);
    MEM32(stack_va + 8U) = A(face);
    MEM32(stack_va + 12U) = 10U;
    g_esp = stack_va;
    sub_0040EB80();

    ok("text measurement returns the GDI width in EAX",
       expected_width != 0U && g_eax == expected_width);
    ok("text measurement uses cdecl stack cleanup",
       g_esp == stack_va + 4U);
    ok("text measurement releases its backbuffer DC exactly once",
       g_text_release_calls == 1U &&
       g_text_release_surface == back &&
       g_text_release_hdc != 0U);
    ok("text measurement preserves the last HDC in EDX",
       g_edx == g_text_release_hdc);
    ok("releasing the measurement DC marks the backbuffer dirty",
       state->gen > before_generation);
    ok("measurement does not modify backbuffer pixels",
       *pixel16(state, 0, 0) == UINT16_C(0x001F) &&
       *pixel16(state, 80, 24) == UINT16_C(0x001F) &&
       *pixel16(state, 159, 47) == UINT16_C(0x001F));
    {
        const uint32_t bk_args[2] = { g_text_release_hdc, 1U };
        ok("the measurement DC is no longer live after ReleaseDC",
           call("SetBkMode", 2, bk_args) == 2U);
    }

    MEM32(UINT32_C(0x008ECE80)) = 0U;
    MEM32(back) = original_vtable;
    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

cleanup_surface:
    if (back != 0U) {
        const uint32_t args[1] = { back };
        (void)call("IDirectDrawSurface::Release", 1, args);
    }
    if (private_vtable != NULL) hle_free(private_vtable);
cleanup_unlocked:
    if (face != NULL) hle_free(face);
    if (text != NULL) hle_free(text);
    if (size_out != NULL) hle_free(size_out);
    if (hdc_out != NULL) hle_free(hdc_out);
    if (guest_stack != NULL) hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}


extern void sub_0040EC40(void);

static int g_cursor_delta_hook_calls;
static int g_cursor_delta_hook_x[4];
static int g_cursor_delta_hook_y[4];

static void cursor_delta_test_hook(int x, int y)
{
    const int index = g_cursor_delta_hook_calls;
    if (index < 4) {
        g_cursor_delta_hook_x[index] = x;
        g_cursor_delta_hook_y[index] = y;
    }
    g_cursor_delta_hook_calls++;
}

static void test_cursor_delta_helper_updates_and_clamps_targets(void)
{
    const uint32_t globals =
        hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    int32_t *integer_target = NULL;
    float *float_target = NULL;
    uint32_t stack_va = 0U;
    void (*old_cursor_hook)(int x, int y) = hle_cursor_hook;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;

    ok("reserve globals for cursor-delta helper",
       globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(256U);
    integer_target = (int32_t *)hle_alloc(sizeof *integer_target);
    float_target = (float *)hle_alloc(sizeof *float_target);
    ok("allocate cursor-delta guest storage",
       guest_stack != NULL && integer_target != NULL &&
       float_target != NULL);
    if (guest_stack == NULL || integer_target == NULL ||
        float_target == NULL)
        goto cleanup_unlocked;

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    /* The integer branch adds horizontal displacement times an integer
     * scale, then clamps the resulting value to its configured limits. */
    MEM32(UINT32_C(0x008ECEF8)) = A(integer_target);
    MEM32(UINT32_C(0x008ECF38)) = 0U;
    MEM32(UINT32_C(0x008ECBA8)) = 800U;
    MEM32(UINT32_C(0x008ECE84)) = 600U;
    MEM32(UINT32_C(0x008ECF24)) = 2U;
    MEM32(UINT32_C(0x008ECCBC)) = (uint32_t)-50;
    MEM32(UINT32_C(0x008ECF28)) = 50U;
    *integer_target = 10;
    hle_cursor_hook = NULL;
    {
        const uint32_t seed[2] = { 450U, 320U };
        (void)call("SetCursorPos", 2, seed);
    }
    hle_cursor_hook = cursor_delta_test_hook;
    g_cursor_delta_hook_calls = 0;
    stack_va = A(guest_stack + 32);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);
    g_esp = stack_va;
    sub_0040EC40();
    ok("integer cursor delta is accumulated and clamped",
       *integer_target == 50);
    ok("integer-only path recenters the cursor once",
       g_cursor_delta_hook_calls == 1 &&
       g_cursor_delta_hook_x[0] == 400 &&
       g_cursor_delta_hook_y[0] == 300);
    ok("integer-only path leaves EAX zero and returns cdecl",
       g_eax == 0U && g_esp == stack_va + 4U);

    /* The floating branch uses its own scale and float bounds. */
    MEM32(UINT32_C(0x008ECEF8)) = 0U;
    MEM32(UINT32_C(0x008ECF38)) = A(float_target);
    {
        const float start = 1.0f, scale = 0.25f;
        const float minimum = -5.0f, maximum = 5.0f;
        memcpy(float_target, &start, sizeof start);
        memcpy(hle_ptr(UINT32_C(0x008ECF3C)), &scale, sizeof scale);
        memcpy(hle_ptr(UINT32_C(0x008ECCB8)), &minimum, sizeof minimum);
        memcpy(hle_ptr(UINT32_C(0x008ECCAC)), &maximum, sizeof maximum);
    }
    hle_cursor_hook = NULL;
    {
        const uint32_t seed[2] = { 460U, 300U };
        (void)call("SetCursorPos", 2, seed);
    }
    hle_cursor_hook = cursor_delta_test_hook;
    g_cursor_delta_hook_calls = 0;
    g_esp = stack_va;
    sub_0040EC40();
    ok("floating cursor delta is accumulated and clamped",
       *float_target == 5.0f);
    ok("floating path recenters cursor and returns SetCursorPos",
       g_cursor_delta_hook_calls == 1 &&
       g_cursor_delta_hook_x[0] == 400 &&
       g_cursor_delta_hook_y[0] == 300 &&
       g_eax == 1U && g_esp == stack_va + 4U);

    /* Both pointers can be active. The integer branch centers the cursor
     * first, so the following float read sees zero horizontal displacement. */
    MEM32(UINT32_C(0x008ECEF8)) = A(integer_target);
    *integer_target = 0;
    MEM32(UINT32_C(0x008ECF24)) = 1U;
    MEM32(UINT32_C(0x008ECCBC)) = (uint32_t)-1000;
    MEM32(UINT32_C(0x008ECF28)) = 1000U;
    {
        const float start = 1.0f;
        memcpy(float_target, &start, sizeof start);
    }
    hle_cursor_hook = NULL;
    {
        const uint32_t seed[2] = { 450U, 330U };
        (void)call("SetCursorPos", 2, seed);
    }
    hle_cursor_hook = cursor_delta_test_hook;
    g_cursor_delta_hook_calls = 0;
    g_esp = stack_va;
    sub_0040EC40();
    ok("both active branches preserve their original sequential recentering",
       *integer_target == 50 && *float_target == 1.0f &&
       g_cursor_delta_hook_calls == 2 &&
       g_cursor_delta_hook_x[0] == 400 &&
       g_cursor_delta_hook_y[0] == 300 &&
       g_cursor_delta_hook_x[1] == 400 &&
       g_cursor_delta_hook_y[1] == 300 &&
       g_eax == 1U && g_esp == stack_va + 4U);

    hle_cursor_hook = old_cursor_hook;
    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

cleanup_unlocked:
    if (float_target != NULL) hle_free(float_target);
    if (integer_target != NULL) hle_free(integer_target);
    if (guest_stack != NULL) hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}



static int g_cursor_release_hook_calls;
static int g_cursor_release_hook_x;
static int g_cursor_release_hook_y;

static void cursor_release_test_hook(int x, int y)
{
    g_cursor_release_hook_calls++;
    g_cursor_release_hook_x = x;
    g_cursor_release_hook_y = y;
}

static int32_t cursor_release_show_count(void)
{
    const uint32_t show = 1U, hide = 0U;
    (void)call("ShowCursor", 1, &show);
    return (int32_t)call("ShowCursor", 1, &hide);
}

static void cursor_release_set_show_count(int32_t target)
{
    int32_t current = cursor_release_show_count();
    const uint32_t show = 1U, hide = 0U;
    while (current < target) {
        (void)call("ShowCursor", 1, &show);
        current++;
    }
    while (current > target) {
        (void)call("ShowCursor", 1, &hide);
        current--;
    }
}

static void test_cursor_release_entry_restores_saved_pointer(void)
{
    const uint32_t globals =
        hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t stack_va = 0U;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t saved_integer_target, saved_float_target, saved_capture_refs;
    uint32_t saved_restore_x, saved_restore_y, saved_capture;
    int32_t saved_show_count, saved_cursor_x, saved_cursor_y;
    void (*old_cursor_hook)(int x, int y) = hle_cursor_hook;
    const uint32_t fake_capture = UINT32_C(0x12345678);

    ok("reserve globals for cursor-release helper",
       globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(256U);
    ok("allocate cursor-release guest stack", guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(globals, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    saved_integer_target = MEM32(UINT32_C(0x008ECEF8));
    saved_float_target = MEM32(UINT32_C(0x008ECF38));
    saved_capture_refs = MEM32(UINT32_C(0x008ECF44));
    saved_restore_x = MEM32(UINT32_C(0x008ECE8C));
    saved_restore_y = MEM32(UINT32_C(0x008ECE90));
    saved_capture = call("GetCapture", 0, NULL);
    saved_show_count = cursor_release_show_count();
    hle_input_position(&saved_cursor_x, &saved_cursor_y);
    stack_va = A(guest_stack + 32);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);

    /* No active consumer means the routine is a true no-op. */
    MEM32(UINT32_C(0x008ECEF8)) = 0U;
    MEM32(UINT32_C(0x008ECF38)) = 0U;
    MEM32(UINT32_C(0x008ECF44)) = 3U;
    cursor_release_set_show_count(-1);
    (void)call("SetCapture", 1, &fake_capture);
    hle_cursor_hook = cursor_release_test_hook;
    g_cursor_release_hook_calls = 0;
    g_esp = stack_va;
    sub_0040ED50();
    ok("inactive cursor targets leave capture, visibility and count unchanged",
       call("GetCapture", 0, NULL) == fake_capture &&
       cursor_release_show_count() == -1 &&
       MEM32(UINT32_C(0x008ECF44)) == 3U &&
       g_cursor_release_hook_calls == 0 &&
       g_eax == 0U && g_esp == stack_va + 4U);

    /* A remaining reference keeps capture, but still restores and shows. */
    MEM32(UINT32_C(0x008ECEF8)) = 1U;
    MEM32(UINT32_C(0x008ECF38)) = 0U;
    MEM32(UINT32_C(0x008ECE8C)) = 321U;
    MEM32(UINT32_C(0x008ECE90)) = (uint32_t)-45;
    MEM32(UINT32_C(0x008ECF44)) = 2U;
    cursor_release_set_show_count(-1);
    (void)call("SetCapture", 1, &fake_capture);
    g_cursor_release_hook_calls = 0;
    g_esp = stack_va;
    sub_0040ED50();
    ok("active integer target is cleared and the saved point is restored",
       MEM32(UINT32_C(0x008ECEF8)) == 0U &&
       MEM32(UINT32_C(0x008ECF38)) == 0U &&
       g_cursor_release_hook_calls == 1 &&
       g_cursor_release_hook_x == 321 &&
       g_cursor_release_hook_y == -45);
    ok("positive capture reference is decremented without releasing capture",
       MEM32(UINT32_C(0x008ECF44)) == 1U &&
       call("GetCapture", 0, NULL) == fake_capture);
    ok("cursor is made visible and cdecl return is preserved",
       cursor_release_show_count() == 0 &&
       hle_cursor_shown() &&
       g_eax == 1U && g_ecx == 321U && g_esp == stack_va + 4U);

    /* The float target also activates the routine. A final reference releases. */
    MEM32(UINT32_C(0x008ECEF8)) = 0U;
    MEM32(UINT32_C(0x008ECF38)) = 1U;
    MEM32(UINT32_C(0x008ECE8C)) = 640U;
    MEM32(UINT32_C(0x008ECE90)) = 480U;
    MEM32(UINT32_C(0x008ECF44)) = 1U;
    cursor_release_set_show_count(-1);
    (void)call("SetCapture", 1, &fake_capture);
    g_cursor_release_hook_calls = 0;
    g_esp = stack_va;
    sub_0040ED50();
    ok("active float target restores the saved position",
       MEM32(UINT32_C(0x008ECEF8)) == 0U &&
       MEM32(UINT32_C(0x008ECF38)) == 0U &&
       g_cursor_release_hook_calls == 1 &&
       g_cursor_release_hook_x == 640 &&
       g_cursor_release_hook_y == 480);
    ok("last capture reference calls ReleaseCapture and clamps the count to zero",
       MEM32(UINT32_C(0x008ECF44)) == 0U &&
       call("GetCapture", 0, NULL) == 0U);
    ok("final release also shows the cursor and returns cdecl",
       cursor_release_show_count() == 0 &&
       hle_cursor_shown() &&
       g_eax == 1U && g_esp == stack_va + 4U);

    /* Restore every process-global input value for the remaining suites. */
    hle_cursor_hook = old_cursor_hook;
    {
        const uint32_t restore_position[2] = {
            (uint32_t)saved_cursor_x, (uint32_t)saved_cursor_y
        };
        (void)call("SetCursorPos", 2, restore_position);
    }
    cursor_release_set_show_count(saved_show_count);
    if (saved_capture != 0U)
        (void)call("SetCapture", 1, &saved_capture);
    else
        (void)call("ReleaseCapture", 0, NULL);

    MEM32(UINT32_C(0x008ECEF8)) = saved_integer_target;
    MEM32(UINT32_C(0x008ECF38)) = saved_float_target;
    MEM32(UINT32_C(0x008ECF44)) = saved_capture_refs;
    MEM32(UINT32_C(0x008ECE8C)) = saved_restore_x;
    MEM32(UINT32_C(0x008ECE90)) = saved_restore_y;

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}



static void test_cursor_recenter_entry_tracks_delta_and_recenters(void)
{
    const uint32_t globals =
        hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t stack_va = 0U;
    uint32_t class_va = 0U, title_va = 0U, hwnd = 0U;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t saved_enabled, saved_window, saved_width, saved_height;
    uint32_t saved_delta_x, saved_delta_y;
    int saved_cursor_x = 0, saved_cursor_y = 0;

    ok("reserve globals for cursor-recenter helper",
       globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(128U);
    class_va = hle_guest_strdup("Static");
    title_va = hle_guest_strdup("SpinWin cursor test");
    ok("allocate cursor-recenter guest storage",
       guest_stack != NULL && class_va != 0U && title_va != 0U);
    if (guest_stack == NULL || class_va == 0U || title_va == 0U)
        goto cleanup_unlocked;

    {
        const uint32_t create_args[12] = {
            0U, class_va, title_va, UINT32_C(0x80000000),
            120U, 80U, 320U, 240U, 0U, 0U, 0U, 0U
        };
        hwnd = call("CreateWindowExA", 12, create_args);
    }
    ok("create borderless HLE window for coordinate conversion", hwnd != 0U);
    if (hwnd == 0U) goto cleanup_unlocked;

    hle_input_position(&saved_cursor_x, &saved_cursor_y);
    saved_enabled = MEM32(UINT32_C(0x008ECE88));
    saved_window = MEM32(UINT32_C(0x008ECBA4));
    saved_width = MEM32(UINT32_C(0x008ECBA8));
    saved_height = MEM32(UINT32_C(0x008ECE84));
    saved_delta_x = MEM32(UINT32_C(0x008ECF34));
    saved_delta_y = MEM32(UINT32_C(0x008ECF30));

    /* The function has no arguments. Leave a recognizable return address
     * at entry ESP and verify the original eight-byte local frame is removed. */
    stack_va = A(guest_stack + 16);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    MEM32(UINT32_C(0x008ECBA4)) = hwnd;
    MEM32(UINT32_C(0x008ECBA8)) = 320U;
    MEM32(UINT32_C(0x008ECE84)) = 240U;
    MEM32(UINT32_C(0x008ECF34)) = UINT32_C(0xAABBCCDD);
    MEM32(UINT32_C(0x008ECF30)) = UINT32_C(0x11223344);

    /* With the gate clear, the original function must not touch the cursor
     * or the two output deltas. */
    MEM32(UINT32_C(0x008ECE88)) = 0U;
    {
        const uint32_t seed[2] = { 45U, 55U };
        (void)call("SetCursorPos", 2, seed);
    }
    g_esp = stack_va;
    sub_0040ED90();
    {
        int x = 0, y = 0;
        hle_input_position(&x, &y);
        ok("disabled cursor tracking leaves pointer and outputs untouched",
           x == 45 && y == 55 &&
           MEM32(UINT32_C(0x008ECF34)) == UINT32_C(0xAABBCCDD) &&
           MEM32(UINT32_C(0x008ECF30)) == UINT32_C(0x11223344) &&
           g_eax == 0U && g_esp == stack_va + 4U);
    }

    /* The window origin is (120,80). Screen (340,230) therefore becomes
     * client (220,150), 60 pixels right and 30 down from its midpoint. */
    MEM32(UINT32_C(0x008ECE88)) = 1U;
    {
        const uint32_t seed[2] = { 340U, 230U };
        (void)call("SetCursorPos", 2, seed);
    }
    g_esp = stack_va;
    sub_0040ED90();
    {
        int x = 0, y = 0;
        hle_input_position(&x, &y);
        ok("cursor displacement is measured from the client midpoint",
           MEM32(UINT32_C(0x008ECF34)) == 60U &&
           MEM32(UINT32_C(0x008ECF30)) == 30U);
        ok("cursor is moved to the client midpoint in screen coordinates",
           x == 280 && y == 200 &&
           g_eax == 1U && g_ecx == 160U && g_edx == 200U &&
           g_esp == stack_va + 4U);
    }

    /* A point above and left of the midpoint checks signed negative deltas. */
    {
        const uint32_t seed[2] = { 130U, 85U };
        (void)call("SetCursorPos", 2, seed);
    }
    g_esp = stack_va;
    sub_0040ED90();
    ok("negative cursor displacements retain their x86 signed bit patterns",
       MEM32(UINT32_C(0x008ECF34)) == (uint32_t)-150 &&
       MEM32(UINT32_C(0x008ECF30)) == (uint32_t)-115);

    /* Restore register state, guest globals and cursor before other tests. */
    {
        const uint32_t restore_position[2] = {
            (uint32_t)saved_cursor_x, (uint32_t)saved_cursor_y
        };
        (void)call("SetCursorPos", 2, restore_position);
    }
    MEM32(UINT32_C(0x008ECE88)) = saved_enabled;
    MEM32(UINT32_C(0x008ECBA4)) = saved_window;
    MEM32(UINT32_C(0x008ECBA8)) = saved_width;
    MEM32(UINT32_C(0x008ECE84)) = saved_height;
    MEM32(UINT32_C(0x008ECF34)) = saved_delta_x;
    MEM32(UINT32_C(0x008ECF30)) = saved_delta_y;

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    (void)call("DestroyWindow", 1, &hwnd);

cleanup_unlocked:
    if (title_va != 0U) hle_free(hle_ptr(title_va));
    if (class_va != 0U) hle_free(hle_ptr(class_va));
    if (guest_stack != NULL) hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}



static void test_context_state_sentinel_sets_all_bits(void)
{
    const uint32_t globals =
        hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t stack_va = 0U;
    uint32_t saved_state;
    uint32_t saved_mask;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;

    ok("reserve globals for context-state sentinel",
       globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(128U);
    ok("allocate context-state guest stack", guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(globals, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;
    saved_state = MEM32(UINT32_C(0x008ECB80));
    saved_mask = MEM32(UINT32_C(0x008ECE7C));

    stack_va = A(guest_stack + 16);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);
    MEM32(UINT32_C(0x008ECB80)) = 0U;

    g_eax = UINT32_C(0x11223344);
    g_ecx = UINT32_C(0x22334455);
    g_edx = UINT32_C(0x33445566);
    g_ebx = UINT32_C(0x44556677);
    g_esi = UINT32_C(0x55667788);
    g_edi = UINT32_C(0x66778899);
    g_ebp = UINT32_C(0x778899AA);
    g_flag_k = FK_TEST;
    g_flag_a = UINT32_C(0x89ABCDEF);
    g_flag_b = UINT32_C(0x10293847);
    g_flag_cf = 1U;
    g_esp = stack_va;

    sub_0040EE20();
    ok("context sentinel stores 0xFFFFFFFF",
       MEM32(UINT32_C(0x008ECB80)) == UINT32_MAX);
    ok("setter preserves general registers and flags",
       g_eax == UINT32_C(0x11223344) &&
       g_ecx == UINT32_C(0x22334455) &&
       g_edx == UINT32_C(0x33445566) &&
       g_ebx == UINT32_C(0x44556677) &&
       g_esi == UINT32_C(0x55667788) &&
       g_edi == UINT32_C(0x66778899) &&
       g_ebp == UINT32_C(0x778899AA) &&
       g_flag_k == FK_TEST &&
       g_flag_a == UINT32_C(0x89ABCDEF) &&
       g_flag_b == UINT32_C(0x10293847) &&
       g_flag_cf == 1U);
    ok("setter uses a plain cdecl return",
       g_esp == stack_va + 4U);

    /* Calling it again is idempotent and still does not perturb the flags. */
    g_esp = stack_va;
    sub_0040EE20();
    ok("repeated calls leave the sentinel set",
       MEM32(UINT32_C(0x008ECB80)) == UINT32_MAX &&
       g_esp == stack_va + 4U &&
       g_eax == UINT32_C(0x11223344) &&
       g_flag_k == FK_TEST &&
       g_flag_a == UINT32_C(0x89ABCDEF) &&
       g_flag_b == UINT32_C(0x10293847) &&
       g_flag_cf == 1U);

    /* The companion setter clears the word without touching the caller's
     * register file or flag snapshots either. */
    g_esp = stack_va;
    sub_0040EE30();
    ok("context-state clearer stores zero",
       MEM32(UINT32_C(0x008ECB80)) == 0U);
    ok("clearer preserves general registers and flags",
       g_eax == UINT32_C(0x11223344) &&
       g_ecx == UINT32_C(0x22334455) &&
       g_edx == UINT32_C(0x33445566) &&
       g_ebx == UINT32_C(0x44556677) &&
       g_esi == UINT32_C(0x55667788) &&
       g_edi == UINT32_C(0x66778899) &&
       g_ebp == UINT32_C(0x778899AA) &&
       g_flag_k == FK_TEST &&
       g_flag_a == UINT32_C(0x89ABCDEF) &&
       g_flag_b == UINT32_C(0x10293847) &&
       g_flag_cf == 1U);
    ok("clearer uses a plain cdecl return",
       g_esp == stack_va + 4U);

    /* Zero is also stable when the clearer is called more than once. */
    g_esp = stack_va;
    sub_0040EE30();
    ok("repeated clear leaves state zero",
       MEM32(UINT32_C(0x008ECB80)) == 0U &&
       g_esp == stack_va + 4U &&
       g_eax == UINT32_C(0x11223344) &&
       g_flag_k == FK_TEST &&
       g_flag_a == UINT32_C(0x89ABCDEF) &&
       g_flag_b == UINT32_C(0x10293847) &&
       g_flag_cf == 1U);

    /* sub_0040EE40 exposes the configured input mask only while the
     * context-state sentinel is clear. It returns the mask in EAX, reloads
     * ECX with that mask, and publishes the final AND flags.
     */
    {
        const uint32_t input_mask = UINT32_C(0xA5A50F0F);

        MEM32(UINT32_C(0x008ECE7C)) = input_mask;
        MEM32(UINT32_C(0x008ECB80)) = 0U;
        g_eax = UINT32_C(0x11112222);
        g_ecx = UINT32_C(0x33334444);
        g_edx = UINT32_C(0x55556666);
        g_ebx = UINT32_C(0x77778888);
        g_esi = UINT32_C(0x9999AAAA);
        g_edi = UINT32_C(0xBBBBCCCC);
        g_ebp = UINT32_C(0xDDDDEEEE);
        g_esp = stack_va;

        sub_0040EE40();
        ok("input mask is returned while context sentinel is clear",
           g_eax == input_mask && g_ecx == input_mask);
        ok("input-mask query preserves other registers and uses plain RET",
           g_edx == UINT32_C(0x55556666) &&
           g_ebx == UINT32_C(0x77778888) &&
           g_esi == UINT32_C(0x9999AAAA) &&
           g_edi == UINT32_C(0xBBBBCCCC) &&
           g_ebp == UINT32_C(0xDDDDEEEE) &&
           g_esp == stack_va + 4U);
        ok("input-mask query publishes AND flags",
           g_flag_k == FK_TEST &&
           g_flag_a == UINT32_MAX &&
           g_flag_b == input_mask &&
           g_flag_cf == 0U);

        /* Any nonzero context-state value gates the mask, not just -1. */
        MEM32(UINT32_C(0x008ECB80)) = UINT32_C(0x00000080);
        g_esp = stack_va;
        sub_0040EE40();
        ok("nonzero context state suppresses the input mask",
           g_eax == 0U && g_ecx == input_mask);
        ok("suppressed result publishes zero-result AND flags",
           g_flag_k == FK_TEST &&
           g_flag_a == 0U &&
           g_flag_b == input_mask &&
           g_flag_cf == 0U &&
           g_esp == stack_va + 4U);
    }

    MEM32(UINT32_C(0x008ECB80)) = saved_state;
    MEM32(UINT32_C(0x008ECE7C)) = saved_mask;
    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}



static void test_spinwin_input_state_queries_and_reset(void)
{
    const uint32_t globals =
        hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t stack_va = 0U;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    const uint32_t state_base = UINT32_C(0x008ECD74);
    const uint32_t context_gate = UINT32_C(0x008ECB80);
    const uint32_t active_gate = UINT32_C(0x008ED564);
    const uint32_t clear_words[] = {
        UINT32_C(0x008ECE7C), UINT32_C(0x008EE678),
        UINT32_C(0x008EEE90), UINT32_C(0x008EE67C),
        UINT32_C(0x008EEE94), UINT32_C(0x008ED554),
        UINT32_C(0x008ECEA8), UINT32_C(0x008ECB84),
        UINT32_C(0x008ECCB4)
    };

    ok("reserve globals for SpinWin input-state tests",
       globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(128U);
    ok("allocate input-state guest stack", guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(globals, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    stack_va = A(guest_stack + 16);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);
    MEM32(stack_va + 4U) = 7U;
    MEM32(context_gate) = 0U;
    MEM32(active_gate) = 0U;
    MEM8(state_base + 7U) = 1U;

    g_ecx = UINT32_C(0x12345678);
    g_esp = stack_va;
    sub_0040EE60();
    ok("EE60 returns -1 for state byte 1",
       g_eax == UINT32_MAX && g_ecx == UINT32_C(0x12345678));
    ok("EE60 state-1 path preserves DEC/NEG flags and cdecl stack",
       g_flag_k == FK_DEC && g_flag_a == 0U &&
       g_flag_b == 1U && g_flag_cf == 0U &&
       g_esp == stack_va + 4U);

    MEM8(state_base + 7U) = 0U;
    g_esp = stack_va;
    sub_0040EE60();
    ok("EE60 rejects state byte 0",
       g_eax == 0U && g_flag_k == FK_DEC &&
       g_flag_a == 1U && g_flag_b == 1U &&
       g_flag_cf == 1U && g_esp == stack_va + 4U);

    MEM8(state_base + 7U) = 2U;
    g_esp = stack_va;
    sub_0040EE60();
    ok("EE60 rejects state byte 2",
       g_eax == 0U && g_flag_k == FK_DEC &&
       g_flag_a == 1U && g_flag_b == 1U && g_flag_cf == 1U);

    MEM8(state_base + 7U) = 1U;
    MEM32(context_gate) = 1U;
    g_esp = stack_va;
    sub_0040EE60();
    ok("EE60 is disabled by nonzero context-state gate",
       g_eax == 0U && g_flag_k == FK_TEST &&
       g_flag_a == 0U && g_flag_b == 0U && g_flag_cf == 0U);

    MEM32(context_gate) = 0U;
    MEM32(active_gate) = UINT32_C(0x100);
    g_esp = stack_va;
    sub_0040EE60();
    ok("EE60 is disabled by nonzero active-state gate",
       g_eax == 0U && g_flag_k == FK_TEST &&
       g_flag_a == 0U && g_flag_b == 0U && g_flag_cf == 0U);

    MEM32(active_gate) = 0U;
    g_ecx = UINT32_C(0x87654321);
    MEM8(state_base + 7U) = 1U;
    g_esp = stack_va;
    sub_0040EE90();
    ok("EE90 accepts state byte 1",
       g_eax == UINT32_MAX && g_ecx == UINT32_C(0x87654321) &&
       g_flag_k == FK_TEST && g_flag_a == UINT32_MAX &&
       g_flag_b == UINT32_MAX && g_flag_cf == 0U);

    MEM8(state_base + 7U) = 2U;
    g_esp = stack_va;
    sub_0040EE90();
    ok("EE90 also accepts state byte 2",
       g_eax == UINT32_MAX && g_flag_k == FK_TEST &&
       g_flag_a == UINT32_MAX && g_flag_b == UINT32_MAX);

    MEM8(state_base + 7U) = 3U;
    g_esp = stack_va;
    sub_0040EE90();
    ok("EE90 rejects state byte 3",
       g_eax == 0U && g_flag_k == FK_TEST &&
       g_flag_a == 0U && g_flag_b == 0U && g_flag_cf == 0U);

    MEM8(state_base + 7U) = 0U;
    g_esp = stack_va;
    sub_0040EE90();
    ok("EE90 rejects state byte 0", g_eax == 0U);

    MEM8(state_base + 7U) = 1U;
    MEM32(context_gate) = 1U;
    g_esp = stack_va;
    sub_0040EE90();
    ok("EE90 is disabled by nonzero context-state gate",
       g_eax == 0U && g_flag_a == 0U && g_flag_b == 0U);

    MEM32(context_gate) = 0U;
    MEM32(active_gate) = 1U;
    g_esp = stack_va;
    sub_0040EE90();
    ok("EE90 is disabled by nonzero active-state gate",
       g_eax == 0U && g_flag_a == 0U && g_flag_b == 0U);

    /* EED0 clears exactly 64 DWORDs (256 bytes), then nine state words. */
    MEM32(context_gate) = UINT32_MAX;
    MEM32(active_gate) = UINT32_MAX;
    for (uint32_t i = 0U; i < UINT32_C(0x100); ++i)
        MEM8(state_base + i) = UINT8_C(0xA5);
    for (size_t i = 0U; i < sizeof clear_words / sizeof clear_words[0]; ++i)
        MEM32(clear_words[i]) = UINT32_C(0xA5A5A5A5);

    g_eax = UINT32_C(0x11111111);
    g_ecx = UINT32_C(0x22222222);
    g_edx = UINT32_C(0x33333333);
    g_ebx = UINT32_C(0x44444444);
    g_esi = UINT32_C(0x55555555);
    g_edi = UINT32_C(0x66666666);
    g_ebp = UINT32_C(0x77777777);
    g_flag_k = FK_DEC;
    g_flag_a = UINT32_C(0x88888888);
    g_flag_b = UINT32_C(0x99999999);
    g_flag_cf = 1U;
    g_esp = stack_va;
    sub_0040EED0();

    {
        int array_zero = 1;
        int words_zero = 1;
        for (uint32_t i = 0U; i < UINT32_C(0x100); ++i)
            if (MEM8(state_base + i) != 0U) array_zero = 0;
        for (size_t i = 0U; i < sizeof clear_words / sizeof clear_words[0]; ++i)
            if (MEM32(clear_words[i]) != 0U) words_zero = 0;

        ok("EED0 clears all 256 input-state bytes", array_zero);
        ok("EED0 clears all nine related state words", words_zero);
    }
    ok("EED0 returns EAX and ECX as zero",
       g_eax == 0U && g_ecx == 0U);
    ok("EED0 restores EDI and preserves other GPRs",
       g_edx == UINT32_C(0x33333333) &&
       g_ebx == UINT32_C(0x44444444) &&
       g_esi == UINT32_C(0x55555555) &&
       g_edi == UINT32_C(0x66666666) &&
       g_ebp == UINT32_C(0x77777777));
    ok("EED0 uses a plain cdecl return",
       g_esp == stack_va + 4U);
    ok("EED0 leaves the XOR arithmetic flags",
       g_flag_k == FK_TEST && g_flag_a == 0U &&
       g_flag_b == 0U && g_flag_cf == 0U);

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}


static uint32_t g_text_test_callback_calls;
static uint32_t g_text_test_callback_argument;

static void spinwin_text_test_callback(void)
{
    g_text_test_callback_calls++;
    g_text_test_callback_argument = MEM32(g_esp + 4U);
    g_eax = UINT32_C(0x0000C0DE);
    g_flag_k = FK_TEST;
    g_flag_a = UINT32_C(0x12345678);
    g_flag_b = UINT32_C(0x87654321);
    g_flag_cf = 1U;
    g_esp += 4U; /* cdecl RET */
}

static const win32hle_shim spinwin_text_test_shims[] = {
    { "SpinWinSelftestTextCallback", spinwin_text_test_callback },
    { NULL, NULL }
};

static void test_spinwin_text_input_entries(void)
{
    const uint32_t globals =
        hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
    uint32_t *guest_stack = NULL;
    uint32_t stack_va = 0U;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    const uint32_t state_base = UINT32_C(0x008ECD74);
    const uint32_t clear_words[] = {
        UINT32_C(0x008ECE7C), UINT32_C(0x008EE678),
        UINT32_C(0x008EEE90), UINT32_C(0x008EE67C),
        UINT32_C(0x008EEE94), UINT32_C(0x008ED554),
        UINT32_C(0x008ECEA8), UINT32_C(0x008ECB84),
        UINT32_C(0x008ECCB4)
    };

    ok("reserve globals for text-input entry tests",
       globals == UINT32_C(0x008E0000));
    if (globals == 0U) return;

    guest_stack = (uint32_t *)hle_alloc(256U);
    ok("allocate text-input guest stack", guest_stack != NULL);
    if (guest_stack == NULL) {
        hle_vm_release(globals, UINT32_C(0x2000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    stack_va = A(guest_stack + 32U);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);

    /* Translate a committed host text character through the actual USER32
     * GetKeyboardState / MapVirtualKeyExA / ToAsciiEx HLE shims.
     */
    hle_input_text("A");
    MEM32(stack_va + 4U) = (uint32_t)'A';
    g_esi = UINT32_C(0x11223344);
    g_edi = UINT32_C(0x55667788);
    g_esp = stack_va;
    sub_0040EF10();
    ok("EF10 translates a queued key to one ANSI byte",
       g_eax == (uint32_t)'A');
    ok("EF10 preserves ESI and EDI and returns with cdecl stack",
       g_esi == UINT32_C(0x11223344) &&
       g_edi == UINT32_C(0x55667788) &&
       g_esp == stack_va + 4U);
    ok("EF10 publishes its final ADD ESP flags",
       g_flag_k == FK_ADD &&
       g_flag_a == stack_va - UINT32_C(0x104) &&
       g_flag_b == UINT32_C(0x104) &&
       g_flag_cf == (stack_va < UINT32_C(0x104) ? 1U : 0U));

    MEM32(stack_va + 4U) = UINT32_C(0x70);
    g_esp = stack_va;
    sub_0040EF10();
    ok("EF10 returns zero for a key with no character",
       g_eax == 0U && g_esp == stack_va + 4U);

    {
        const uint32_t text_buffer = UINT32_C(0x008EAF00);
        const char initial_text[] = "Hello";
        for (size_t i = 0U; i < sizeof initial_text; ++i)
            MEM8(text_buffer + (uint32_t)i) = (uint8_t)initial_text[i];

        MEM32(stack_va + 4U) = text_buffer;
        MEM32(stack_va + 8U) = 12U;
        MEM32(stack_va + 0x0CU) = hle_resolve("SpinWinSelftestTextCallback");
        MEM32(stack_va + 0x10U) = UINT32_C(0xFF);
        MEM32(stack_va + 0x14U) = UINT32_C(0x1234);
        g_esi = UINT32_C(0x22334455);
        g_edi = UINT32_C(0x66778899);
        g_esp = stack_va;

        sub_0040EF80();
        ok("EF80 activates text input and stores its buffer and length",
           MEM32(UINT32_C(0x008ED564)) == UINT32_MAX &&
           MEM32(UINT32_C(0x008ECF48)) == text_buffer &&
           MEM32(UINT32_C(0x008ECE74)) == 12U &&
           MEM32(UINT32_C(0x008ECEF0)) == 5U);
        ok("EF80 stores callback, character limit and mouse option",
           MEM32(UINT32_C(0x008ECEF4)) ==
               hle_resolve("SpinWinSelftestTextCallback") &&
           MEM32(UINT32_C(0x008ECEEC)) == UINT32_C(0xFF) &&
           MEM32(UINT32_C(0x008ECF2C)) == UINT32_C(0x1234));
        ok("EF80 returns option and callback values in EAX/ECX/EDX",
           g_eax == UINT32_C(0x1234) &&
           g_ecx == hle_resolve("SpinWinSelftestTextCallback") &&
           g_edx == UINT32_C(0xFF));
        ok("EF80 preserves ESI/EDI and uses cdecl return",
           g_esi == UINT32_C(0x22334455) &&
           g_edi == UINT32_C(0x66778899) &&
           g_esp == stack_va + 4U);
        ok("EF80 exposes the final NOT/DEC length flags",
           g_flag_k == FK_DEC && g_flag_a == 6U &&
           g_flag_b == 1U && g_flag_cf == 0U);
    }

    {
        const uint32_t callback_argument = UINT32_C(0xFFFFFFFE);
        for (uint32_t i = 0U; i < UINT32_C(0x100); ++i)
            MEM8(state_base + i) = UINT8_C(0xA5);
        for (size_t i = 0U; i < sizeof clear_words / sizeof clear_words[0]; ++i)
            MEM32(clear_words[i]) = UINT32_C(0xA5A5A5A5);

        MEM32(UINT32_C(0x008ED564)) = UINT32_MAX;
        MEM32(UINT32_C(0x008ECEF4)) =
            hle_resolve("SpinWinSelftestTextCallback");
        MEM32(stack_va + 4U) = callback_argument;
        g_esp = stack_va;
        sub_0040EFD0();

        {
            int state_zero = 1;
            int words_zero = 1;
            for (uint32_t i = 0U; i < UINT32_C(0x100); ++i)
                if (MEM8(state_base + i) != 0U) state_zero = 0;
            for (size_t i = 0U; i < sizeof clear_words / sizeof clear_words[0]; ++i)
                if (MEM32(clear_words[i]) != 0U) words_zero = 0;
            ok("EFD0 clears the active flag and all key-state bytes",
               MEM32(UINT32_C(0x008ED564)) == 0U && state_zero);
            ok("EFD0 clears the nine input-state DWORDs", words_zero);
        }
        ok("EFD0 invokes callback once with the supplied result",
           g_text_test_callback_calls == 1U &&
           g_text_test_callback_argument == callback_argument);
        ok("EFD0 returns callback EAX and restores ECX argument",
           g_eax == UINT32_C(0x0000C0DE) &&
           g_ecx == callback_argument);
        ok("EFD0 preserves callback flags and uses cdecl return",
           g_flag_k == FK_TEST &&
           g_flag_a == UINT32_C(0x12345678) &&
           g_flag_b == UINT32_C(0x87654321) &&
           g_flag_cf == 1U &&
           g_esp == stack_va + 4U);
    }

    {
        const uint32_t untouched_state = UINT32_C(0x5A);
        MEM32(UINT32_C(0x008ED564)) = 0U;
        MEM32(UINT32_C(0x008ECEF4)) =
            hle_resolve("SpinWinSelftestTextCallback");
        MEM8(state_base + 3U) = (uint8_t)untouched_state;
        MEM32(stack_va + 4U) = UINT32_C(0x87654321);
        g_ecx = UINT32_C(0xABCDEF01);
        g_esp = stack_va;
        sub_0040EFD0();
        ok("inactive EFD0 leaves the input table and callback untouched",
           MEM8(state_base + 3U) == untouched_state &&
           g_text_test_callback_calls == 1U);
        ok("inactive EFD0 returns zero without changing ECX",
           g_eax == 0U && g_ecx == UINT32_C(0xABCDEF01) &&
           g_esp == stack_va + 4U);
        ok("inactive EFD0 leaves its initial TEST flags",
           g_flag_k == FK_TEST && g_flag_a == 0U &&
           g_flag_b == 0U && g_flag_cf == 0U);
    }

    MEM32(UINT32_C(0x008ED564)) = UINT32_MAX;
    MEM32(UINT32_C(0x008ECEF4)) = 0U;
    MEM8(state_base + 9U) = UINT8_C(0xCC);
    g_esp = stack_va;
    sub_0040EFD0();
    ok("EFD0 resets an active session with no callback",
       MEM32(UINT32_C(0x008ED564)) == 0U &&
       MEM8(state_base + 9U) == 0U &&
       g_text_test_callback_calls == 1U &&
       g_eax == 0U && g_ecx == 0U &&
       g_flag_k == FK_TEST && g_flag_a == 0U &&
       g_flag_b == 0U && g_flag_cf == 0U &&
       g_esp == stack_va + 4U);

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(guest_stack);
    hle_vm_release(globals, UINT32_C(0x2000));
}


static uint32_t g_frame_cursor_success;
static uint32_t g_frame_cursor_x;
static uint32_t g_frame_cursor_y;
static uint32_t g_frame_screen_calls;
static uint32_t g_frame_client_dx;
static uint32_t g_frame_client_dy;

static uint32_t g_joy_status;
static uint32_t g_joy_x;
static uint32_t g_joy_y;
static uint32_t g_joy_buttons;
static uint32_t g_joy_last_id;

static void spinwin_frame_test_get_cursor_pos(void)
{
    const uint32_t point = A32(0);
    if (g_frame_cursor_success != 0U && point != 0U) {
        MEM32(point) = g_frame_cursor_x;
        MEM32(point + 4U) = g_frame_cursor_y;
    }
    RET(g_frame_cursor_success, 1);
}

static void spinwin_frame_test_screen_to_client(void)
{
    const uint32_t hwnd = A32(0);
    const uint32_t point = A32(1);
    if (point != 0U && hwnd == UINT32_C(0x12345678)) {
        MEM32(point) -= g_frame_client_dx;
        MEM32(point + 4U) -= g_frame_client_dy;
        ++g_frame_screen_calls;
    }
    RET(1U, 2);
}

static void spinwin_joy_test_get_pos(void)
{
    const uint32_t output = A32(1);
    g_joy_last_id = A32(0);
    if (g_joy_status == 0U && output != 0U) {
        MEM32(output) = g_joy_x;
        MEM32(output + 4U) = g_joy_y;
        MEM32(output + 8U) = UINT32_C(0xFFFFFFFF);
        MEM32(output + 12U) = g_joy_buttons;
    }
    RET(g_joy_status, 2);
}

static const win32hle_shim spinwin_frame_joystick_test_shims[] = {
    { "SpinWinSelftestGetCursorPos", spinwin_frame_test_get_cursor_pos },
    { "SpinWinSelftestScreenToClient", spinwin_frame_test_screen_to_client },
    { "SpinWinSelftestJoyGetPos", spinwin_joy_test_get_pos },
    { NULL, NULL }
};

static void test_spinwin_frame_joystick_random_entries(void)
{
    uint32_t iat_page = 0U;
    uint32_t globals = 0U;
    int own_iat_page = 0;
    int own_globals = 0;
    uint32_t *guest_stack = (uint32_t *)hle_alloc(1024U);
    uint32_t stack_va = 0U;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint16_t saved_fpu_cw;
    uint32_t old_get_cursor_pos = 0U;
    uint32_t old_screen_to_client = 0U;
    uint32_t old_joy_get_pos = 0U;
    const uint32_t key_state = UINT32_C(0x008ECD74);
    const uint32_t text_buffer = UINT32_C(0x008EAF00);
    static const uint32_t expected_random_words[34] = {
        UINT32_C(0x84560B00), UINT32_C(0x4B03DA40),
        UINT32_C(0xDF5F1200), UINT32_C(0x7CBF9040),
        UINT32_C(0x56919480), UINT32_C(0xDAB453C0),
        UINT32_C(0xFE57BDC0), UINT32_C(0xDF483A00),
        UINT32_C(0x96217480), UINT32_C(0xDE793480),
        UINT32_C(0xA1C959A0), UINT32_C(0xBFDDE200),
        UINT32_C(0x7B1AE800), UINT32_C(0x397B4400),
        UINT32_C(0xC293B380), UINT32_C(0x6753F8C0),
        UINT32_C(0xE12A3E00), UINT32_C(0xE28C3D80),
        UINT32_C(0x22543D80), UINT32_C(0x578B4700),
        UINT32_C(0xA5522E00), UINT32_C(0xE30AB300),
        UINT32_C(0xB7C74D40), UINT32_C(0x3B89F840),
        UINT32_C(0xAECCCA00), UINT32_C(0x45369C00),
        UINT32_C(0x4A5A8080), UINT32_C(0xF0BC5880),
        UINT32_C(0xBE0D6940), UINT32_C(0xECEC3200),
        UINT32_C(0x3BCF2F80), UINT32_C(0xE6F258C0),
        UINT32_C(0x0105E300), UINT32_C(0x88754200)
    };

    /* Earlier selftests may already have reserved the 64 KB regions that
     * contain these PE addresses. Reuse live mappings; reserve only missing
     * regions and release only those this test owns. */
    if (!hle_vm_accessible(UINT32_C(0x0041D000), UINT32_C(0x1000))) {
        iat_page = hle_vm_reserve(UINT32_C(0x0041D000), UINT32_C(0x1000));
        own_iat_page = iat_page != 0U;
    }
    if (!hle_vm_accessible(UINT32_C(0x008EC000), UINT32_C(0x2000))) {
        globals = hle_vm_reserve(UINT32_C(0x008EC000), UINT32_C(0x2000));
        own_globals = globals != 0U;
    }

    ok("frame/joystick import addresses are mapped",
       hle_vm_accessible(UINT32_C(0x0041D000), UINT32_C(0x1000)));
    ok("frame/joystick guest globals are mapped",
       hle_vm_accessible(UINT32_C(0x008EC000), UINT32_C(0x2000)));
    ok("allocate frame/joystick guest stack", guest_stack != NULL);
    if (!hle_vm_accessible(UINT32_C(0x0041D000), UINT32_C(0x1000)) ||
        !hle_vm_accessible(UINT32_C(0x008EC000), UINT32_C(0x2000)) ||
        guest_stack == NULL) {
        if (guest_stack != NULL) hle_free(guest_stack);
        if (own_globals) hle_vm_release(globals, UINT32_C(0x10000));
        if (own_iat_page) hle_vm_release(iat_page, UINT32_C(0x10000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;
    saved_fpu_cw = g_fpu_cw;

    stack_va = A(guest_stack + 32U);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);
    old_get_cursor_pos = MEM32(UINT32_C(0x0041D140));
    old_screen_to_client = MEM32(UINT32_C(0x0041D148));
    old_joy_get_pos = MEM32(UINT32_C(0x0041D1B8));
    MEM32(UINT32_C(0x0041D140)) =
        hle_resolve("SpinWinSelftestGetCursorPos");
    MEM32(UINT32_C(0x0041D148)) =
        hle_resolve("SpinWinSelftestScreenToClient");
    MEM32(UINT32_C(0x0041D1B8)) =
        hle_resolve("SpinWinSelftestJoyGetPos");

    /* F000 polls the screen cursor, converts to client coordinates only in
     * windowed mode, then advances the 256-byte key-state transition table. */
    g_frame_cursor_success = 1U;
    g_frame_cursor_x = 320U;
    g_frame_cursor_y = 240U;
    g_frame_client_dx = 40U;
    g_frame_client_dy = 50U;
    g_frame_screen_calls = 0U;
    MEM32(UINT32_C(0x008ECBA4)) = UINT32_C(0x12345678);
    MEM32(UINT32_C(0x008ED55C)) = 0U;
    MEM32(UINT32_C(0x008ED564)) = 0U;
    MEM32(UINT32_C(0x008ECE7C)) = UINT32_MAX;
    MEM8(key_state + 65U) = 1U;
    MEM8(key_state + 66U) = 3U;
    MEM8(key_state + 67U) = 2U;
    MEM8(key_state + 68U) = 0U;
    g_esi = UINT32_C(0x11223344);
    g_ebx = UINT32_C(0x55667788);
    g_esp = stack_va;
    sub_0040F000();
    ok("F000 converts the cursor to client coordinates in windowed mode",
       MEM32(UINT32_C(0x008ECB88)) == 280U &&
       MEM32(UINT32_C(0x008ECB8C)) == 190U &&
       g_frame_screen_calls == 1U);
    ok("F000 advances key down/release states and clears the changed flag",
       MEM8(key_state + 65U) == 2U &&
       MEM8(key_state + 66U) == 0U &&
       MEM8(key_state + 67U) == 2U &&
       MEM8(key_state + 68U) == 0U &&
       MEM32(UINT32_C(0x008ECE7C)) == 0U);
    ok("F000 preserves EBX/ESI and returns with cdecl stack",
       g_ebx == UINT32_C(0x55667788) &&
       g_esi == UINT32_C(0x11223344) &&
       g_esp == stack_va + 4U);
    ok("F000 exposes final ADD ESP,8 flags",
       g_flag_k == FK_ADD && g_flag_b == 8U &&
       g_flag_a == stack_va - 8U);

    /* Fullscreen keeps the screen-space point. A failed GetCursorPos leaves
     * the previous coordinates untouched. */
    MEM32(UINT32_C(0x008ED55C)) = UINT32_MAX;
    g_frame_cursor_x = 700U;
    g_frame_cursor_y = 600U;
    g_esp = stack_va;
    sub_0040F000();
    ok("F000 keeps screen coordinates in fullscreen mode",
       MEM32(UINT32_C(0x008ECB88)) == 700U &&
       MEM32(UINT32_C(0x008ECB8C)) == 600U &&
       g_frame_screen_calls == 1U);
    g_frame_cursor_success = 0U;
    MEM32(UINT32_C(0x008ECB88)) = 123U;
    MEM32(UINT32_C(0x008ECB8C)) = 456U;
    g_esp = stack_va;
    sub_0040F000();
    ok("F000 preserves the previous cursor point when polling fails",
       MEM32(UINT32_C(0x008ECB88)) == 123U &&
       MEM32(UINT32_C(0x008ECB8C)) == 456U);

    /* Text mode consumes a translated key into the caller's buffer. */
    {
        static const uint32_t max_length = 8U;
        for (uint32_t i = 0U; i < 16U; ++i)
            MEM8(text_buffer + i) = 0U;
        MEM32(UINT32_C(0x008ED564)) = UINT32_MAX;
        MEM32(UINT32_C(0x008ECF48)) = text_buffer;
        MEM32(UINT32_C(0x008ECE74)) = max_length;
        MEM32(UINT32_C(0x008ECEF0)) = 0U;
        MEM32(UINT32_C(0x008ECEEC)) = UINT32_C(0xFF);
        MEM8(SPINWIN_KEY_STATE + 66U) = 1U;
        hle_input_text("B");
        g_esp = stack_va;
        sub_0040F000();
        ok("F000 translates and appends printable text in key order",
           MEM8(text_buffer) == (uint8_t)'B' &&
           MEM8(text_buffer + 1U) == 0U &&
           MEM32(UINT32_C(0x008ECEF0)) == 1U &&
           MEM8(key_state + 66U) == 0U && g_eax == 1U);
    }

    /* Backspace is checked before ordinary key translation and leaves other
     * pressed bytes for the next frame. */
    MEM8(text_buffer) = (uint8_t)'C';
    MEM8(text_buffer + 1U) = (uint8_t)'D';
    MEM8(text_buffer + 2U) = 0U;
    MEM32(UINT32_C(0x008ECEF0)) = 2U;
    MEM8(SPINWIN_KEY_STATE + 8U) = 1U;
    MEM8(SPINWIN_KEY_STATE + 65U) = 1U;
    g_esp = stack_va;
    sub_0040F000();
    ok("F000 backspace shortens text and returns before scanning other keys",
       MEM32(UINT32_C(0x008ECEF0)) == 1U &&
       MEM8(text_buffer + 1U) == 0U &&
       MEM8(key_state + 8U) == 0U &&
       MEM8(key_state + 65U) == 1U);

    /* Return wins over Escape when both edge bytes are set, and dispatches
     * the completion callback with result 0. */
    {
        const uint32_t old_calls = g_text_test_callback_calls;
        MEM32(UINT32_C(0x008ECEF4)) =
            hle_resolve("SpinWinSelftestTextCallback");
        MEM8(SPINWIN_KEY_STATE + 13U) = 1U;
        MEM8(SPINWIN_KEY_STATE + 27U) = 1U;
        g_esp = stack_va;
        sub_0040F000();
        ok("F000 Return has priority and invokes the text completion callback",
           g_text_test_callback_calls == old_calls + 1U &&
           g_text_test_callback_argument == 0U &&
           MEM32(UINT32_C(0x008ED564)) == 0U);
    }

    /* joyGetPos's error result is translated to no pressed joystick inputs.
     * On success the comparisons are strict at both calibrated thresholds. */
    {
        const uint32_t args[1] = { 0U };
        MEM32(stack_va + 4U) = args[0];
        g_joy_status = 167U;
        g_joy_last_id = UINT32_MAX;
        g_esi = UINT32_C(0xABCDEF01);
        g_esp = stack_va;
        sub_0040F160();
        ok("F160 returns a zero mask when WinMM reports no joystick",
           g_eax == 0U && g_joy_last_id == 0U &&
           g_esi == UINT32_C(0xABCDEF01) &&
           g_esp == stack_va + 4U);
    }
    g_joy_status = 0U;
    g_joy_x = UINT32_C(0x36AF);
    g_joy_y = UINT32_C(0xC351);
    g_joy_buttons = UINT32_C(0x05);
    MEM32(stack_va + 4U) = 1U;
    g_esp = stack_va;
    sub_0040F160();
    ok("F160 maps low/high axes and buttons 1/3 into bits 0/3/4/6",
       g_eax == UINT32_C(0x59) && g_joy_last_id == 1U);
    g_joy_x = UINT32_C(0x36B0);
    g_joy_y = UINT32_C(0xC350);
    g_joy_buttons = UINT32_C(0x02);
    MEM32(stack_va + 4U) = 0U;
    g_esp = stack_va;
    sub_0040F160();
    ok("F160 uses strict axis thresholds and reports button 2",
       g_eax == UINT32_C(0x20) && g_joy_last_id == 0U);

    /* The initializer stores 34 qwords at a four-byte stride. The resulting
     * 17-word table therefore retains each generated qword's low DWORD. */
    {
        const double seed = 0.7;
        const uint32_t random_table = UINT32_C(0x008ECCC8);
        memcpy(hle_ptr(stack_va + 4U), &seed, sizeof seed);
        memset(hle_ptr(random_table), 0xCC, SPINWIN_RANDOM_TABLE_BYTES);
        MEM32(UINT32_C(0x008ECD54)) = UINT32_MAX;
        MEM32(UINT32_C(0x008ECD58)) = 0U;
        MEM32(UINT32_C(0x008ECD60)) = UINT32_MAX;
        MEM32(UINT32_C(0x008ECD64)) = 0U;
        g_fpu_cw = UINT16_C(0x027F);
        g_esi = UINT32_C(0x13572468);
        g_edi = UINT32_C(0x24681357);
        g_ebp = UINT32_C(0xABCDEF01);
        g_esp = stack_va;
        sub_0040F1F0();

        {
            int all_words_match = 1;
            for (uint32_t i = 0U; i < UINT32_C(34); ++i) {
                if (MEM32(random_table + i * 4U) != expected_random_words[i])
                    all_words_match = 0;
            }
            ok("F1F0 reproduces all 34 overlapping qword seed stores",
               all_words_match);
        }
        ok("F1F0 resets the PRNG accumulator and range globals",
           MEM32(UINT32_C(0x008ECD54)) == 0U &&
           MEM32(UINT32_C(0x008ECD58)) == 10U &&
           MEM32(UINT32_C(0x008ECD60)) == 0U &&
           MEM32(UINT32_C(0x008ECD64)) == UINT32_C(0x3FF80000));
        ok("F1F0 leaves the CRT round-down control word and preserves frame registers",
           g_fpu_cw == UINT16_C(0x173F) &&
           g_esi == UINT32_C(0x13572468) &&
           g_edi == UINT32_C(0x24681357) &&
           g_ebp == UINT32_C(0xABCDEF01) &&
           g_esp == stack_va + 4U);
        ok("F1F0 exits with the terminal table-bound comparison flags",
           g_flag_k == FK_CMP &&
           g_flag_a == UINT32_C(0x008ECD50) &&
           g_flag_b == UINT32_C(0x008ECD50) &&
           g_flag_cf == 0U);
    }

    MEM32(UINT32_C(0x0041D140)) = old_get_cursor_pos;
    MEM32(UINT32_C(0x0041D148)) = old_screen_to_client;
    MEM32(UINT32_C(0x0041D1B8)) = old_joy_get_pos;

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    g_fpu_cw = saved_fpu_cw;
    mach_leave();

    hle_free(guest_stack);
    if (own_globals) hle_vm_release(globals, UINT32_C(0x10000));
    if (own_iat_page) hle_vm_release(iat_page, UINT32_C(0x10000));
}


static uint32_t spinwin_test_ror32(uint32_t value, unsigned int count)
{
    return (value >> count) | (value << (32U - count));
}

static void test_spinwin_random_step_text_copy_escape_gate(void)
{
    const uint32_t globals_base = UINT32_C(0x008EC000);
    const uint32_t table = UINT32_C(0x008ECCC8);
    const uint32_t text_buffer = UINT32_C(0x008ECF4C);
    const uint32_t marker = UINT32_C(0x008ED568);
    const uint32_t escape_gate = UINT32_C(0x00424A14);
    uint32_t globals = 0U;
    uint32_t exit_page = 0U;
    int own_globals = 0;
    int own_exit_page = 0;
    uint32_t *guest_stack = (uint32_t *)hle_alloc(512U);
    uint32_t stack_va = 0U;
    char *source = (char *)hle_alloc(64U);
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    int saved_fp_top;

    if (!hle_vm_accessible(globals_base, UINT32_C(0x2000))) {
        globals = hle_vm_reserve(globals_base, UINT32_C(0x2000));
        own_globals = globals != 0U;
    }
    if (!hle_vm_accessible(escape_gate, 4U)) {
        exit_page = hle_vm_reserve(escape_gate, 4U);
        own_exit_page = exit_page != 0U;
    }

    ok("F2B0/F350 guest globals are mapped",
       hle_vm_accessible(globals_base, UINT32_C(0x2000)));
    ok("F3A0 Escape-gate DWORD is mapped",
       hle_vm_accessible(escape_gate, 4U));
    ok("allocate random/text guest stack and source",
       guest_stack != NULL && source != NULL);
    if (!hle_vm_accessible(globals_base, UINT32_C(0x2000)) ||
        !hle_vm_accessible(escape_gate, 4U) ||
        guest_stack == NULL || source == NULL) {
        if (source != NULL) hle_free(source);
        if (guest_stack != NULL) hle_free(guest_stack);
        if (own_exit_page) hle_vm_release(exit_page, UINT32_C(0x10000));
        if (own_globals) hle_vm_release(globals, UINT32_C(0x10000));
        return;
    }

    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;
    saved_fp_top = g_fp_top;

    stack_va = A(guest_stack + 32U);
    MEM32(stack_va) = UINT32_C(0xDEADC0DE);

    /* F2B0 mixes the current high/low halves with the partner halves. */
    {
        const uint32_t current = 7U;
        const uint32_t partner = 3U;
        const uint32_t current_low = UINT32_C(0x89ABCDEF);
        const uint32_t current_high = UINT32_C(0x12345678);
        const uint32_t partner_low = UINT32_C(0x76543210);
        const uint32_t partner_high = UINT32_C(0xABCDEF01);
        const uint32_t expected_low =
            spinwin_test_ror32(current_high, 5U) + partner_high;
        const uint32_t expected_high_raw =
            spinwin_test_ror32(current_low, 13U) + partner_low;
        const uint32_t expected_high =
            (expected_high_raw & UINT32_C(0x000FFFFF)) |
            UINT32_C(0x3FF00000);
        const uint64_t expected_bits =
            ((uint64_t)expected_high << 32) | expected_low;
        double expected_fraction;
        double actual_fraction;
        uint32_t fp_before;

        memcpy(&expected_fraction, &expected_bits, sizeof expected_fraction);
        expected_fraction -= 1.0;

        MEM32(table + current * 8U) = current_low;
        MEM32(table + current * 8U + 4U) = current_high;
        MEM32(table + partner * 8U) = partner_low;
        MEM32(table + partner * 8U + 4U) = partner_high;
        MEM32(UINT32_C(0x008ECD54)) = current;
        MEM32(UINT32_C(0x008ECD58)) = partner;
        g_esi = UINT32_C(0x13572468);
        g_edi = UINT32_C(0x24681357);
        g_esp = stack_va;
        fp_before = g_fp_top;
        sub_0040F2B0();

        ok("F2B0 writes the rotated/additive low and high words",
           MEM32(table + current * 8U) == expected_low &&
           MEM32(table + current * 8U + 4U) == expected_high_raw);
        ok("F2B0 advances the two indices independently",
           MEM32(UINT32_C(0x008ECD54)) == current - 1U &&
           MEM32(UINT32_C(0x008ECD58)) == partner - 1U);
        ok("F2B0 returns high/low words in EAX/ECX and constant 16 in EDX",
           g_eax == expected_high && g_ecx == expected_low &&
           g_edx == 16U);
        ok("F2B0 preserves ESI/EDI and returns cdecl",
           g_esi == UINT32_C(0x13572468) &&
           g_edi == UINT32_C(0x24681357) &&
           g_esp == stack_va + 4U);
        ok("F2B0 returns the expected x87 fraction",
           g_fp_top == fp_before + 1);
        actual_fraction = fp_pop_impl(g_st, &g_fp_top);
        ok("F2B0 x87 result matches the PE's subtract-one step",
           actual_fraction == expected_fraction &&
           g_fp_top == fp_before);
        ok("F2B0 publishes the final OR/TEST flags",
           g_flag_k == FK_TEST && g_flag_a == expected_high &&
           g_flag_b == expected_high && g_flag_cf == 0U);
    }

    /* Both countdowns wrap from zero back to index 16. */
    MEM32(table) = UINT32_C(0x13579BDF);
    MEM32(table + 4U) = UINT32_C(0x2468ACE0);
    MEM32(UINT32_C(0x008ECD54)) = 0U;
    MEM32(UINT32_C(0x008ECD58)) = 0U;
    g_esp = stack_va;
    sub_0040F2B0();
    ok("F2B0 wraps both zero indices to slot 16",
       MEM32(UINT32_C(0x008ECD54)) == 16U &&
       MEM32(UINT32_C(0x008ECD58)) == 16U);
    (void)fp_pop_impl(g_st, &g_fp_top);

    /* Non-NULL F350 input copies the whole string, including the NUL byte. */
    {
        static const char text[] = "Ada Lovelace";
        const uint32_t byte_count = (uint32_t)sizeof text;
        for (uint32_t i = 0U; i < 32U; ++i)
            MEM8(text_buffer + i) = UINT8_C(0xA5);
        memcpy(source, text, sizeof text);
        MEM32(stack_va + 4U) = A(source);
        MEM32(marker) = 0U;
        g_eax = UINT32_C(0x11223344);
        g_ecx = UINT32_C(0x55667788);
        g_esi = UINT32_C(0xA1A2A3A4);
        g_edi = UINT32_C(0xB1B2B3B4);
        g_esp = stack_va;
        sub_0040F350();
        ok("F350 copies the NUL-terminated text buffer",
           memcmp(hle_ptr(text_buffer), text, sizeof text) == 0 &&
           MEM8(text_buffer + byte_count) == UINT8_C(0xA5));
        ok("F350 returns byte count and REP MOVSB remainder",
           g_eax == byte_count && g_ecx == (byte_count & 3U));
        ok("F350 preserves ESI/EDI, marks text state, and returns cdecl",
           g_esi == UINT32_C(0xA1A2A3A4) &&
           g_edi == UINT32_C(0xB1B2B3B4) &&
           MEM32(marker) == UINT32_MAX &&
           g_esp == stack_va + 4U);
        ok("F350 publishes the final AND flags",
           g_flag_k == FK_TEST && g_flag_a == byte_count &&
           g_flag_b == 3U && g_flag_cf == 0U);
    }

    /* A NULL pointer skips the copy and leaves EAX/ECX and the buffer intact. */
    {
        uint8_t before[16];
        for (uint32_t i = 0U; i < sizeof before; ++i) {
            before[i] = (uint8_t)(0xC0U + i);
            MEM8(text_buffer + i) = before[i];
        }
        MEM32(stack_va + 4U) = 0U;
        MEM32(marker) = 0U;
        g_eax = UINT32_C(0x11223344);
        g_ecx = UINT32_C(0x55667788);
        g_esp = stack_va;
        sub_0040F350();
        ok("F350 NULL input preserves the target text bytes and EAX/ECX",
           memcmp(hle_ptr(text_buffer), before, sizeof before) == 0 &&
           g_eax == UINT32_C(0x11223344) &&
           g_ecx == UINT32_C(0x55667788));
        ok("F350 NULL input still sets its marker and TEST-zero flags",
           MEM32(marker) == UINT32_MAX &&
           g_flag_k == FK_TEST && g_flag_a == 0U &&
           g_flag_b == 0U && g_flag_cf == 0U &&
           g_esp == stack_va + 4U);
    }

    /* Startup's F3A0 clears the same gate tested by the Escape WNDPROC. */
    {
        g_eax = UINT32_C(0x11223344);
        g_ecx = UINT32_C(0x22334455);
        g_edx = UINT32_C(0x33445566);
        g_ebx = UINT32_C(0x44556677);
        g_esi = UINT32_C(0x55667788);
        g_edi = UINT32_C(0x66778899);
        g_ebp = UINT32_C(0x778899AA);
        g_flag_k = FK_TEST;
        g_flag_a = UINT32_C(0x12345678);
        g_flag_b = UINT32_C(0x87654321);
        g_flag_cf = 1U;
        MEM32(escape_gate) = UINT32_MAX;
        g_esp = stack_va;
        sub_0040F3A0();
        ok("F3A0 clears the Escape-to-quit gate",
           MEM32(escape_gate) == 0U);
        ok("F3A0 preserves all registers and caller flags",
           g_eax == UINT32_C(0x11223344) &&
           g_ecx == UINT32_C(0x22334455) &&
           g_edx == UINT32_C(0x33445566) &&
           g_ebx == UINT32_C(0x44556677) &&
           g_esi == UINT32_C(0x55667788) &&
           g_edi == UINT32_C(0x66778899) &&
           g_ebp == UINT32_C(0x778899AA) &&
           g_flag_k == FK_TEST &&
           g_flag_a == UINT32_C(0x12345678) &&
           g_flag_b == UINT32_C(0x87654321) &&
           g_flag_cf == 1U &&
           g_esp == stack_va + 4U);
    }

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    hle_free(source);
    hle_free(guest_stack);
    if (own_exit_page) hle_vm_release(exit_page, UINT32_C(0x10000));
    if (own_globals) hle_vm_release(globals, UINT32_C(0x10000));
}


/* Five consecutive Spin & Win PE helpers: timer, search, display and exit. */
static uint32_t spinwin_test_trace[32];
static uint32_t spinwin_test_trace_count;
static uint32_t spinwin_test_pause_calls;
static uint32_t spinwin_test_pause_args[4];
static uint32_t spinwin_test_rect_calls;
static uint32_t spinwin_test_show_calls;
static uint32_t spinwin_test_show_arg;
static uint32_t spinwin_test_shell_calls;
static uint32_t spinwin_test_shell_args[6];

static void spinwin_test_record(uint32_t event)
{
    if (spinwin_test_trace_count < 32U)
        spinwin_test_trace[spinwin_test_trace_count++] = event;
}

void sub_0040CB80(void) { spinwin_test_record(1U); }
void sub_0040D700(void) { spinwin_test_record(2U); }
void sub_0040DA70(void) { spinwin_test_record(3U); }
void sub_0040D3A0(void) { spinwin_test_record(4U); }
void sub_0040D750(void) { spinwin_test_record(5U); }
void sub_0040CB50(void) { spinwin_test_record(6U); }
void sub_0040D290(void) { spinwin_test_record(7U); }
void sub_00414190(void) { spinwin_test_record(8U); }

static void spinwin_test_set_paused(void)
{
    const uint32_t n = spinwin_test_pause_calls * 2U;
    if (n + 1U < 4U) {
        spinwin_test_pause_args[n] = A32(0);
        spinwin_test_pause_args[n + 1U] = A32(1);
    }
    ++spinwin_test_pause_calls;
    RET(1U, 2);
}

static void spinwin_test_get_window_rect(void)
{
    const uint32_t rect = A32(1);
    ++spinwin_test_rect_calls;
    MEM32(rect) = UINT32_C(1234);
    MEM32(rect + 4U) = UINT32_C(5678);
    MEM32(rect + 8U) = UINT32_C(2234);
    MEM32(rect + 12U) = UINT32_C(6678);
    RET(1U, 2);
}

static void spinwin_test_show_cursor(void)
{
    ++spinwin_test_show_calls;
    spinwin_test_show_arg = A32(0);
    RET(0U, 1);
}

static void spinwin_test_shell_execute(void)
{
    for (uint32_t i = 0U; i < 6U; ++i)
        spinwin_test_shell_args[i] = A32((int)i);
    ++spinwin_test_shell_calls;
    RET(77U, 6);
}

static const win32hle_shim spinwin_function_test_shims[] = {
    { "SpinWinTestSetPaused", spinwin_test_set_paused },
    { "SpinWinTestGetWindowRect", spinwin_test_get_window_rect },
    { "SpinWinTestShowCursor", spinwin_test_show_cursor },
    { "SpinWinTestShellExecute", spinwin_test_shell_execute },
    { NULL, NULL }
};

static void test_spinwin_f3b0_f5d0_entries(void)
{
    const uint32_t globals_base = UINT32_C(0x008EC000);
    const uint32_t iat_base = UINT32_C(0x0041D000);
    const uint32_t flags_base = UINT32_C(0x00424000);
    uint32_t globals_map = 0U, iat_map = 0U, flags_map = 0U;
    int own_globals = 0, own_iat = 0, own_flags = 0;
    uint32_t *guest_stack = (uint32_t *)hle_alloc(1024U);
    char *pattern = (char *)hle_alloc(96U);
    uint8_t *output = (uint8_t *)hle_alloc(320U);
    uint32_t frame = 0U;
    uint32_t saved_eax, saved_ecx, saved_edx, saved_ebx;
    uint32_t saved_esp, saved_esi, saved_edi, saved_ebp;
    uint32_t saved_flag_k, saved_flag_a, saved_flag_b, saved_flag_cf;
    uint32_t timer_first = 0U;
    const char *filename = "SpinWinFindSelftest_4f1c.tmp";
    FILE *file = NULL;
    int fixture_created = 0;

    if (!hle_vm_accessible(globals_base, UINT32_C(0x2000))) {
        globals_map = hle_vm_reserve(globals_base, UINT32_C(0x2000));
        own_globals = globals_map != 0U;
    }
    if (!hle_vm_accessible(iat_base, UINT32_C(0x200))) {
        iat_map = hle_vm_reserve(iat_base, UINT32_C(0x1000));
        own_iat = iat_map != 0U;
    }
    if (!hle_vm_accessible(flags_base, UINT32_C(0x1000))) {
        flags_map = hle_vm_reserve(flags_base, UINT32_C(0x1000));
        own_flags = flags_map != 0U;
    }

    ok("allocate SpinWin timer/file test buffers",
       guest_stack != NULL && pattern != NULL && output != NULL);
    ok("map SpinWin timer, global and import addresses",
       hle_vm_accessible(globals_base, UINT32_C(0x2000)) &&
       hle_vm_accessible(iat_base, UINT32_C(0x200)) &&
       hle_vm_accessible(flags_base, UINT32_C(0x1000)));
    if (guest_stack == NULL || pattern == NULL || output == NULL ||
        !hle_vm_accessible(globals_base, UINT32_C(0x2000)) ||
        !hle_vm_accessible(iat_base, UINT32_C(0x200)) ||
        !hle_vm_accessible(flags_base, UINT32_C(0x1000))) {
        if (output) hle_free(output);
        if (pattern) hle_free(pattern);
        if (guest_stack) hle_free(guest_stack);
        if (own_flags) hle_vm_release(flags_map, UINT32_C(0x10000));
        if (own_iat) hle_vm_release(iat_map, UINT32_C(0x10000));
        if (own_globals) hle_vm_release(globals_map, UINT32_C(0x10000));
        return;
    }

    MEM32(UINT32_C(0x0041D0D4)) = hle_resolve("QueryPerformanceCounter");
    MEM32(UINT32_C(0x0041D0D8)) = hle_resolve("QueryPerformanceFrequency");
    MEM32(UINT32_C(0x0041D1B4)) = hle_resolve("timeGetTime");
    MEM32(UINT32_C(0x0041D0CC)) = hle_resolve("FindFirstFileA");
    MEM32(UINT32_C(0x0041D0C8)) = hle_resolve("FindNextFileA");
    MEM32(UINT32_C(0x0041D1C8)) = hle_resolve("SpinWinTestSetPaused");
    MEM32(UINT32_C(0x0041D184)) = hle_resolve("SpinWinTestGetWindowRect");
    MEM32(UINT32_C(0x0041D144)) = hle_resolve("SpinWinTestShowCursor");
    MEM32(UINT32_C(0x0041D114)) = hle_resolve("SpinWinTestShellExecute");

    frame = A(guest_stack + 64U);
    MEM32(frame) = UINT32_C(0xDEADC0DE);
    mach_enter();
    saved_eax = g_eax; saved_ecx = g_ecx; saved_edx = g_edx;
    saved_ebx = g_ebx; saved_esp = g_esp; saved_esi = g_esi;
    saved_edi = g_edi; saved_ebp = g_ebp;
    saved_flag_k = g_flag_k; saved_flag_a = g_flag_a;
    saved_flag_b = g_flag_b; saved_flag_cf = g_flag_cf;

    MEM32(UINT32_C(0x00424A18)) = 1U;
    MEM32(UINT32_C(0x008ECB98)) = 0U;
    MEM32(UINT32_C(0x008ECB9C)) = 0U;
    MEM32(UINT32_C(0x008ECE98)) = 0U;
    MEM32(UINT32_C(0x008ECE9C)) = 0U;
    g_esi = UINT32_C(0x13572468);
    g_esp = frame;
    sub_0040F3B0();
    timer_first = g_eax;
    ok("F3B0 initializes and clears its one-shot performance timer flag",
       MEM32(UINT32_C(0x00424A18)) == 0U &&
       MEM32(UINT32_C(0x008ECB98)) == UINT32_C(1000000) &&
       (MEM32(UINT32_C(0x008ECE98)) |
        MEM32(UINT32_C(0x008ECE9C))) != 0U);
    ok("F3B0 returns cdecl, preserves ESI and publishes ADD flags",
       g_esp == frame + 4U && g_esi == UINT32_C(0x13572468) &&
       g_flag_k == FK_ADD);
    g_esp = frame;
    sub_0040F3B0();
    ok("F3B0 returns a nondecreasing elapsed millisecond count",
       g_eax >= timer_first && g_esp == frame + 4U);

    file = fopen(filename, "wb");
    if (file != NULL) {
        (void)fwrite("x", 1U, 1U, file);
        fclose(file);
        file = NULL;
        fixture_created = 1;
    }
    ok("create one-file SpinWin search fixture", fixture_created);
    if (fixture_created) {
        strcpy(pattern, filename);
        memset(output, 0xA5, 320U);
        MEM32(frame + 4U) = A(pattern);
        MEM32(frame + 8U) = A(output);
        g_esi = UINT32_C(0x11112222);
        g_edi = UINT32_C(0x33334444);
        g_esp = frame;
        sub_0040F440();
        ok("F440 finds the fixture and stores its handle",
           g_eax == UINT32_MAX &&
           MEM32(UINT32_C(0x008ECF20)) != UINT32_MAX);
        ok("F440 converts the result record and returns cdecl",
           MEM32(A(output)) == 0U &&
           strcmp((const char *)output + 4U, filename) == 0 &&
           g_esp == frame + 4U);
        ok("F440 preserves ESI/EDI and leaves REP MOVSB count at zero",
           g_esi == UINT32_C(0x11112222) &&
           g_edi == UINT32_C(0x33334444) && g_ecx == 0U);

        {
            const uint32_t old_word = MEM32(A(output));
            const char old_name[32] = "SpinWinFindSelftest_4f1c.tmp";
            MEM32(frame + 4U) = A(output);
            g_esp = frame;
            sub_0040F4B0();
            ok("F4B0 reports end-of-search after the only entry",
               g_eax == 0U && g_esp == frame + 4U &&
               MEM32(A(output)) == old_word &&
               strcmp((const char *)output + 4U, old_name) == 0);
            {
                uint32_t close_args[1] = { MEM32(UINT32_C(0x008ECF20)) };
                (void)hle_call_guest(hle_resolve("FindClose"), 1, close_args);
            }
        }
        (void)remove(filename);
    }

    spinwin_test_trace_count = 0U;
    spinwin_test_pause_calls = 0U;
    spinwin_test_rect_calls = 0U;
    spinwin_test_show_calls = 0U;
    MEM32(UINT32_C(0x008ED55C)) = 0U;
    MEM32(UINT32_C(0x008ECCB0)) = 24U;
    MEM32(UINT32_C(0x008ECBA4)) = UINT32_C(0x12345678);
    MEM32(frame + 4U) = 32U;
    MEM32(frame + 8U) = UINT32_MAX;
    g_esi = UINT32_C(0xAABBCCDD);
    g_esp = frame;
    sub_0040F520();
    ok("F520 windowed-to-fullscreen call order",
       spinwin_test_trace_count == 4U &&
       spinwin_test_trace[0] == 1U && spinwin_test_trace[1] == 3U &&
       spinwin_test_trace[2] == 4U && spinwin_test_trace[3] == 6U);
    ok("F520 saves the window origin and changes cursor visibility",
       spinwin_test_rect_calls == 1U &&
       MEM32(UINT32_C(0x00424A0C)) == 1234U &&
       MEM32(UINT32_C(0x00424A10)) == 5678U &&
       spinwin_test_show_calls == 1U && spinwin_test_show_arg == 0U);
    ok("F520 pauses then resumes FMOD selector -1000",
       spinwin_test_pause_calls == 2U &&
       spinwin_test_pause_args[0] == UINT32_C(0xFFFFFC18) &&
       spinwin_test_pause_args[1] == UINT32_MAX &&
       spinwin_test_pause_args[2] == UINT32_C(0xFFFFFC18) &&
       spinwin_test_pause_args[3] == 0U);
    ok("F520 writes requested mode and preserves ESI/cdecl stack",
       MEM32(UINT32_C(0x008ECCB0)) == 32U &&
       MEM32(UINT32_C(0x008ED55C)) == UINT32_MAX &&
       g_esi == UINT32_C(0xAABBCCDD) && g_esp == frame + 4U);

    spinwin_test_trace_count = 0U;
    spinwin_test_pause_calls = 0U;
    spinwin_test_rect_calls = 0U;
    spinwin_test_show_calls = 0U;
    MEM32(UINT32_C(0x008ED55C)) = UINT32_MAX;
    MEM32(frame + 4U) = 16U;
    MEM32(frame + 8U) = 0U;
    g_esp = frame;
    sub_0040F520();
    ok("F520 fullscreen-to-windowed selects the alternate setup path",
       spinwin_test_trace_count == 4U &&
       spinwin_test_trace[0] == 1U && spinwin_test_trace[1] == 2U &&
       spinwin_test_trace[2] == 5U && spinwin_test_trace[3] == 6U &&
       spinwin_test_rect_calls == 0U);
    ok("F520 shows cursor when the final mode flag changes to zero",
       spinwin_test_show_calls == 1U &&
       spinwin_test_show_arg == UINT32_MAX &&
       MEM32(UINT32_C(0x008ECCB0)) == 16U &&
       MEM32(UINT32_C(0x008ED55C)) == 0U);

    spinwin_test_trace_count = 0U;
    spinwin_test_shell_calls = 0U;
    MEM32(UINT32_C(0x008ED55C)) = 0U;
    MEM32(UINT32_C(0x008ECF4C)) = 0U;
    MEM32(UINT32_C(0x008ECBA4)) = UINT32_C(0x76543210);
    g_eax = UINT32_C(0x12345678);
    g_esp = frame;
    sub_0040F5D0();
    ok("F5D0 runs system cleanup and windowed teardown",
       spinwin_test_trace_count == 3U &&
       spinwin_test_trace[0] == 7U &&
       spinwin_test_trace[1] == 8U &&
       spinwin_test_trace[2] == 3U);
    ok("F5D0 skips ShellExecute for an empty URL and returns cdecl",
       spinwin_test_shell_calls == 0U &&
       g_eax == UINT32_C(0x12345600) &&
       g_esp == frame + 4U &&
       g_flag_k == FK_NARROW(FK_TEST, 24));

    spinwin_test_shell_calls = 0U;
    MEM8(UINT32_C(0x008ECF4C)) = (uint8_t)'h';
    MEM8(UINT32_C(0x008ECF4D)) = (uint8_t)'t';
    MEM8(UINT32_C(0x008ECF4E)) = (uint8_t)'t';
    MEM8(UINT32_C(0x008ECF4F)) = (uint8_t)'p';
    MEM8(UINT32_C(0x008ECF50)) = 0U;
    g_esp = frame;
    sub_0040F5D0();
    fprintf(stderr,
            "[spinwin shutdown test] first=%02x iat=%08x calls=%u eax=%08x args=%08x,%08x,%08x,%08x,%08x,%08x\\n",
            MEM8(UINT32_C(0x008ECF4C)), MEM32(UINT32_C(0x0041D114)),
            spinwin_test_shell_calls, g_eax,
            spinwin_test_shell_args[0], spinwin_test_shell_args[1],
            spinwin_test_shell_args[2], spinwin_test_shell_args[3],
            spinwin_test_shell_args[4], spinwin_test_shell_args[5]);
    ok("F5D0 sees a non-empty text buffer",
       MEM8(UINT32_C(0x008ECF4C)) == (uint8_t)'h');
    ok("F5D0 invokes ShellExecute once",
       spinwin_test_shell_calls == 1U);
    ok("F5D0 passes the expected ShellExecute HWND and file buffer",
       spinwin_test_shell_args[0] == UINT32_C(0x76543210) &&
       spinwin_test_shell_args[1] == 0U &&
       spinwin_test_shell_args[2] == UINT32_C(0x008ECF4C));
    ok("F5D0 passes the expected ShellExecute directory and show flag",
       spinwin_test_shell_args[3] == 0U &&
       spinwin_test_shell_args[4] == UINT32_C(0x008ED56C) &&
       spinwin_test_shell_args[5] == 1U);
    ok("F5D0 leaves ShellExecute's return value in EAX", g_eax == 77U);
    ok("F5D0 ShellExecute path retains TEST AL flags and cdecl return",
       g_flag_k == FK_NARROW(FK_TEST, 24) &&
       g_esp == frame + 4U);

    g_eax = saved_eax; g_ecx = saved_ecx; g_edx = saved_edx;
    g_ebx = saved_ebx; g_esp = saved_esp; g_esi = saved_esi;
    g_edi = saved_edi; g_ebp = saved_ebp;
    g_flag_k = saved_flag_k; g_flag_a = saved_flag_a;
    g_flag_b = saved_flag_b; g_flag_cf = saved_flag_cf;
    mach_leave();

    if (output) hle_free(output);
    if (pattern) hle_free(pattern);
    if (guest_stack) hle_free(guest_stack);
    if (own_flags) hle_vm_release(flags_map, UINT32_C(0x10000));
    if (own_iat) hle_vm_release(iat_map, UINT32_C(0x10000));
    if (own_globals) hle_vm_release(globals_map, UINT32_C(0x10000));
}

int main(void) {
    recomp_host_init();
    ok("register text-input completion selftest shim",
       win32hle_register(spinwin_text_test_shims) == 1);
    ok("register frame/joystick selftest shims",
       win32hle_register(spinwin_frame_joystick_test_shims) == 3);
    ok("register SpinWin lifecycle import test shims",
       win32hle_register(spinwin_function_test_shims) == 4);
    uint32_t *out = (uint32_t *)hle_alloc(4);
    uint32_t a0[3] = { 0, A(out), 0 };
    call("DirectDrawCreate", 3, a0);
    uint8_t *iid = (uint8_t *)hle_alloc(16);             /* IID_IDirectDraw4 */
    const uint8_t dd4[16] = { 0x9A, 0x50, 0x59, 0x9C, 0xBD, 0x39, 0xD1, 0x11, 0x8C, 0x4A, 0x00, 0xC0, 0x4F, 0xD9, 0x30, 0xC5 };
    memcpy(iid, dd4, 16);
    g_dd = *out;
    uint32_t a1[3] = { *out, A(iid), A(out) };
    ok("IDirectDraw4", call("IDirectDraw::QueryInterface", 3, a1) == 0 && *out);
    g_dd4 = *out;

    test_host_create_surface_bridge();
    test_guest_surface_pool_entry();
    test_surface_restore_entry_uses_live_hle_surfaces();
    test_rect_fill_entry_clips_and_fills_real_backbuffer();
    test_clipped_bltfast_entry_points();
    test_extended_blit_entry_wraps_real_backbuffer();
    test_mask_extended_blit_entry_wraps_real_backbuffer();
    test_frame_flip_entry_dispatches_primary_vtable();
    test_backbuffer_text_renderer_uses_surface_dc();
    test_backbuffer_text_measure_returns_gdi_text_width();
    test_cursor_delta_helper_updates_and_clamps_targets();
    test_cursor_recenter_entry_tracks_delta_and_recenters();
    test_context_state_sentinel_sets_all_bits();
    test_spinwin_input_state_queries_and_reset();
    test_spinwin_text_input_entries();
    test_spinwin_frame_joystick_random_entries();
    test_spinwin_random_step_text_copy_escape_gate();
    test_spinwin_f3b0_f5d0_entries();
    test_cursor_release_entry_restores_saved_pointer();
    test_windowed_present_entry_blits_backbuffer_to_client_rect();
    test_masked_backbuffer_blit_entry();
    test_single_surface_pool_record_release_entry();
    test_surface_pool_release_entry_scans_all_64_records();

    /* uniqueness values are each surface's own */
    uint32_t s1 = surface(2, 2, 0), s2 = surface(2, 2, 0);
    uint32_t u1 = uniqueness(s1), u2 = uniqueness(s2);
    call("IDirectDrawSurface4::ChangeUniquenessValue", 1, &s1);
    ok("ChangeUniquenessValue moves its own surface's", uniqueness(s1) != u1);
    ok("...and not another's", uniqueness(s2) == u2);
    uint8_t *desc = (uint8_t *)hle_alloc(124);
    ((uint32_t *)desc)[0] = 124;
    uint32_t lk[5] = { s2, 0, A(desc), 0, 0 }, un[2] = { s2, 0 };
    u1 = uniqueness(s1);
    call("IDirectDrawSurface::Lock", 5, lk);
    call("IDirectDrawSurface::Unlock", 2, un);
    ok("a Lock moves the locked surface's", uniqueness(s2) != u2);
    ok("...and not another's", uniqueness(s1) == u1);

    /* an attached z-buffer: DeleteAttachedSurface gives its reference back */
    uint32_t target = surface(4, 4, 0), z = surface(4, 4, 1);
    uint32_t at[2] = { target, z };
    call("IDirectDrawSurface::AddAttachedSurface", 2, at);
    ok("AddAttachedSurface holds the z-buffer", refs(z) == 2);
    uint32_t de[3] = { target, 0, z };
    call("IDirectDrawSurface::DeleteAttachedSurface", 3, de);
    ok("DeleteAttachedSurface lets it go", refs(z) == 1);

    /* ...and a render target that goes gives its reference back too (the
     * game's own reference is kept, so the z-buffer is still there to look at) */
    call("IDirectDrawSurface::AddAttachedSurface", 2, at);
    ok("attached again", refs(z) == 2);
    call("IDirectDrawSurface::Release", 1, &target);
    ok("the target's reference goes with it", refs(z) == 1);
    call("IDirectDrawSurface::Release", 1, &z);

    /* Direct3D's texture cache follows SetSurfaceDesc to a larger size */
    uint32_t tex = surface(2, 2, 0);
    rstate_t st;
    memset(&st, 0, sizeof st);
    st.tex = hle_dd_surf(tex);
    ok("hle_dd_surf", st.tex != NULL);
    d3d_raster_prepare(&st);
    ok("a 2x2 cache", st.tex->argb && st.tex->argb_w == 2 && st.tex->argb_h == 2);
    uint16_t *px = (uint16_t *)hle_alloc(4 * 4 * 2);
    for (int i = 0; i < 16; i++) px[i] = 0x001F;         /* blue */
    px[15] = 0xF800;                                     /* the last pixel red */
    uint32_t *sd = (uint32_t *)hle_alloc(124);
    sd[0] = 124, sd[1] = 0x2 | 0x4 | 0x8 | 0x800;        /* HEIGHT WIDTH PITCH LPSURFACE */
    sd[2] = 4, sd[3] = 4, sd[4] = 8, sd[9] = A(px);
    uint32_t ss[3] = { tex, A(sd), 0 };
    call("IDirectDrawSurface3::SetSurfaceDesc", 3, ss);
    d3d_raster_prepare(&st);
    ok("a 4x4 cache after SetSurfaceDesc", st.tex->argb_w == 4 && st.tex->argb_h == 4);
    ok("its last texel is the new red", st.tex->argb[15] == 0xFFFF0000u);
    ok("its first the new blue", st.tex->argb[0] == 0xFF0000FFu);

    test_bltfast_copy_and_source_colour_key();
    test_bltfast_overlapping_self_copy_and_validation();
    test_blt_uses_nearest_neighbour_scaling();
    test_lock_unlock_and_surface_desc_rebind();

    if (!fails) printf("ok\n");
    return fails != 0;
}
