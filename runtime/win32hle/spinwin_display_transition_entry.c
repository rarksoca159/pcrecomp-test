/*
 * Spin & Win sub_0040F520 / sub_0040F5D0 — display transition and shutdown.
 * Direct calls below preserve the original helper call order.
 */
#include "win32hle.h"
#include <stdint.h>
#include <string.h>

#define MODE_FLAG       UINT32_C(0x008ED55C)
#define MODE_BPP        UINT32_C(0x008ECCB0)
#define WINDOW_HANDLE   UINT32_C(0x008ECBA4)
#define WINDOW_LEFT     UINT32_C(0x00424A0C)
#define WINDOW_TOP      UINT32_C(0x00424A10)
#define TEXT_BUFFER     UINT32_C(0x008ECF4C)
#define TEXT_DIRECTORY  UINT32_C(0x008ED56C)
#define IAT_FMOD_PAUSE  UINT32_C(0x0041D1C8)
#define IAT_GET_RECT    UINT32_C(0x0041D184)
#define IAT_SHOW_CURSOR UINT32_C(0x0041D144)
#define IAT_SHELL_EXEC  UINT32_C(0x0041D114)

void sub_0040CB80(void);
void sub_0040D700(void);
void sub_0040DA70(void);
void sub_0040D3A0(void);
void sub_0040D750(void);
void sub_0040CB50(void);
void sub_0040EED0(void);
void sub_0040D290(void);
void sub_00414190(void);
void sub_0040DC80(void);

static uint32_t display_import(uint32_t iat, int argc, const uint32_t *argv)
{
    if (!hle_vm_accessible(iat, 4U)) return 0U;
    const uint32_t fn = MEM32(iat);
    return fn ? hle_call_guest(fn, argc, argv) : 0U;
}

static int display_call_local(
    recomp_func_t function, int argc, const uint32_t *argv)
{
    uint8_t *storage;
    uint32_t frame, saved_esp;
    if (function == NULL) return 0;
    storage = (uint8_t *)hle_alloc(2048U);
    if (storage == NULL) return 0;
    memset(storage, 0, 2048U);
    frame = hle_va(storage + 1024U);
    MEM32(frame) = UINT32_C(0xDEADC0DE);
    for (int i = 0; i < argc; ++i)
        MEM32(frame + 4U + (uint32_t)i * 4U) = argv[i];
    saved_esp = g_esp;
    g_esp = frame;
    function();
    g_esp = saved_esp;
    hle_free(storage);
    return 1;
}

static void display_call_void(recomp_func_t function)
{
    (void)display_call_local(function, 0, NULL);
}

void sub_0040F520(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t target_bpp = 0U, target_mode = 0U, old_mode, rectangle;

    RECOMP_ENTER(UINT32_C(0x0040F520));
    mach_enter();
    if (entry_esp <= UINT32_MAX - 8U &&
        hle_vm_accessible(entry_esp + 4U, 8U)) {
        target_bpp = MEM32(entry_esp + 4U);
        target_mode = MEM32(entry_esp + 8U);
    }

    {
        const uint32_t args[2] = { UINT32_C(0xFFFFFC18), UINT32_MAX };
        (void)display_import(IAT_FMOD_PAUSE, 2, args);
    }
    display_call_void(sub_0040CB80);

    if (hle_vm_accessible(MODE_FLAG, 4U) && MEM32(MODE_FLAG) != 0U) {
        display_call_void(sub_0040D700);
    } else {
        const uint32_t mark = hle_scratch_mark();
        rectangle = hle_scratch(16U);
        if (rectangle != 0U) {
            const uint32_t args[2] = {
                hle_vm_accessible(WINDOW_HANDLE, 4U) ? MEM32(WINDOW_HANDLE) : 0U,
                rectangle
            };
            (void)display_import(IAT_GET_RECT, 2, args);
            /* The original copies left/top without testing GetWindowRect's BOOL. */
            if (hle_vm_accessible(rectangle, 8U)) {
                if (hle_vm_accessible(WINDOW_LEFT, 4U))
                    MEM32(WINDOW_LEFT) = MEM32(rectangle);
                if (hle_vm_accessible(WINDOW_TOP, 4U))
                    MEM32(WINDOW_TOP) = MEM32(rectangle + 4U);
            }
        }
        display_call_void(sub_0040DA70);
        hle_scratch_release(mark);
    }

    /* The old raw mode DWORD is sampled after teardown and before the write. */
    old_mode = hle_vm_accessible(MODE_FLAG, 4U) ? MEM32(MODE_FLAG) : 0U;
    if (hle_vm_accessible(MODE_BPP, 4U)) MEM32(MODE_BPP) = target_bpp;
    if (hle_vm_accessible(MODE_FLAG, 4U)) MEM32(MODE_FLAG) = target_mode;

    if (target_mode != 0U)
        display_call_void(sub_0040D3A0);
    else
        display_call_void(sub_0040D750);

    {
        const uint32_t effective_mode =
            hle_vm_accessible(MODE_FLAG, 4U) ? MEM32(MODE_FLAG) : target_mode;
        if (old_mode != effective_mode) {
            const uint32_t args[1] = {
                effective_mode != 0U ? 0U : UINT32_MAX
            };
            (void)display_import(IAT_SHOW_CURSOR, 1, args);
        }
    }

    display_call_void(sub_0040CB50);
    display_call_void(sub_0040EED0);
    {
        const uint32_t args[2] = { UINT32_C(0xFFFFFC18), 0U };
        (void)display_import(IAT_FMOD_PAUSE, 2, args);
    }

    g_esi = saved_esi;
    mach_leave();
    _flag_a = entry_esp - 16U;
    _flag_b = 16U;
    _cf = (uint32_t)((_flag_a + 16U) < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

void sub_0040F5D0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U, _flag_a = 0U, _flag_b = 0U;
    uint32_t _flag_k = FK_NONE, first_character = 0U;

    RECOMP_ENTER(UINT32_C(0x0040F5D0));
    mach_enter();
    display_call_void(sub_0040D290);
    display_call_void(sub_00414190);

    if (hle_vm_accessible(MODE_FLAG, 4U) && MEM32(MODE_FLAG) != 0U) {
        const uint32_t args[2] = { 24U, 0U };
        (void)display_call_local(sub_0040F520, 2, args);
    }

    display_call_void(sub_0040DC80);
    if (hle_vm_accessible(MODE_FLAG, 4U) && MEM32(MODE_FLAG) != 0U)
        display_call_void(sub_0040D700);
    else
        display_call_void(sub_0040DA70);

    if (hle_vm_accessible(TEXT_BUFFER, 1U))
        first_character = MEM8(TEXT_BUFFER);
    g_eax = (g_eax & UINT32_C(0xFFFFFF00)) | first_character;

    /* TEST AL,AL is the last flag-writing instruction on both branches. */
    _flag_a = first_character << 24;
    _flag_b = first_character << 24;
    _cf = 0U;
    _flag_k = FK_NARROW(FK_TEST, 24);

    if (first_character != 0U) {
        const uint32_t args[6] = {
            hle_vm_accessible(WINDOW_HANDLE, 4U) ? MEM32(WINDOW_HANDLE) : 0U,
            0U, TEXT_BUFFER, 0U, TEXT_DIRECTORY, 1U
        };
        g_eax = display_import(IAT_SHELL_EXEC, 6, args);
    }

    mach_leave();
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
