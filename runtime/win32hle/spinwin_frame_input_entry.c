/*
 * Spin & Win sub_0040F000 — per-frame cursor and keyboard/text-input update.
 * Reconstructed from the original PE and connected to the Android HLE entry.
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_CURSOR_X       UINT32_C(0x008ECB88)
#define SPINWIN_CURSOR_Y       UINT32_C(0x008ECB8C)
#define SPINWIN_CURSOR_MODE    UINT32_C(0x008ED55C)
#define SPINWIN_TEXT_ACTIVE    UINT32_C(0x008ED564)
#define SPINWIN_INPUT_CHANGED  UINT32_C(0x008ECE7C)
#define SPINWIN_KEY_STATE      UINT32_C(0x008ECD74)
#define SPINWIN_TEXT_BUFFER    UINT32_C(0x008ECF48)
#define SPINWIN_TEXT_MAX       UINT32_C(0x008ECE74)
#define SPINWIN_TEXT_LENGTH    UINT32_C(0x008ECEF0)
#define SPINWIN_TEXT_MAX_CHAR  UINT32_C(0x008ECEEC)
#define SPINWIN_RETURN_KEY     UINT32_C(0x008ECD81)
#define SPINWIN_ESCAPE_KEY     UINT32_C(0x008ECD8F)
#define SPINWIN_BACKSPACE_KEY  UINT32_C(0x008ECD7C)

#define SPINWIN_GET_CURSOR_POS_IAT UINT32_C(0x0041D140)
#define SPINWIN_SCREEN_TO_CLIENT_IAT UINT32_C(0x0041D148)

void sub_0040EF10(void);
void sub_0040EFD0(void);

static uint32_t spinwin_frame_call_api(
    uint32_t function,
    int nargs,
    const uint32_t *args,
    uint32_t *flag_k,
    uint32_t *flag_a,
    uint32_t *flag_b,
    uint32_t *flag_cf)
{
    uint32_t result;

    g_flag_k = *flag_k;
    g_flag_a = *flag_a;
    g_flag_b = *flag_b;
    g_flag_cf = *flag_cf;
    result = hle_call_guest(function, nargs, args);
    *flag_k = g_flag_k;
    *flag_a = g_flag_a;
    *flag_b = g_flag_b;
    *flag_cf = g_flag_cf;
    return result;
}

/* The two helpers are live reconstructed C entries rather than import
 * shims. Give them an ordinary guest cdecl frame while preserving this
 * function's guest stack pointer. */
static uint32_t spinwin_frame_call_local(
    recomp_func_t function,
    int nargs,
    const uint32_t *args)
{
    uint32_t *guest_stack = (uint32_t *)hle_alloc(256U);
    uint32_t frame;
    uint32_t saved_esp;
    uint32_t result;

    if (guest_stack == NULL)
        return 0U;

    /* HLE calls push their return address and arguments below ESP. Keep a
     * real stack area below this frame; scratch allocations begin at their
     * allocation boundary and are not safe as a downward-growing call stack.
     */
    frame = hle_va(guest_stack + 32U);
    MEM32(frame) = UINT32_C(0xDEADC0DE);
    for (int i = 0; i < nargs; ++i)
        MEM32(frame + 4U + (uint32_t)i * 4U) = args[i];

    saved_esp = g_esp;
    g_esp = frame;
    function();
    result = g_eax;
    g_esp = saved_esp;

    hle_free(guest_stack);
    return result;
}

static void spinwin_frame_finish_text(uint32_t result)
{
    const uint32_t args[1] = { result };
    (void)spinwin_frame_call_local(sub_0040EFD0, 1, args);
}

void sub_0040F000(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_ebx = g_ebx;
    const uint32_t saved_esi = g_esi;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U;
    uint32_t _flag_b = 0U;
    uint32_t _flag_k = FK_NONE;
    uint32_t point_mark;
    uint32_t point = 0U;

    RECOMP_ENTER(UINT32_C(0x0040F000));
    mach_enter();

    /* GetCursorPos(&point). The original keeps the last guest cursor point
     * when polling fails, but clears the one-frame changed flag either way. */
    point_mark = hle_scratch_mark();
    point = hle_scratch(8U);
    if (point != 0U && hle_vm_accessible(point, 8U)) {
        const uint32_t get_cursor_pos = MEM32(SPINWIN_GET_CURSOR_POS_IAT);
        MEM32(point) = 0U;
        MEM32(point + 4U) = 0U;

        if (get_cursor_pos != 0U) {
            const uint32_t cursor_args[1] = { point };
            if (spinwin_frame_call_api(get_cursor_pos, 1, cursor_args,
                    &_flag_k, &_flag_a, &_flag_b, &_cf) != 0U) {
                if (MEM32(SPINWIN_CURSOR_MODE) == 0U) {
                    const uint32_t screen_to_client =
                        MEM32(SPINWIN_SCREEN_TO_CLIENT_IAT);
                    if (screen_to_client != 0U) {
                        const uint32_t convert_args[2] = {
                            MEM32(UINT32_C(0x008ECBA4)), point
                        };
                        (void)spinwin_frame_call_api(screen_to_client, 2,
                            convert_args, &_flag_k, &_flag_a, &_flag_b, &_cf);
                    }
                }

                MEM32(SPINWIN_CURSOR_X) = MEM32(point);
                MEM32(SPINWIN_CURSOR_Y) = MEM32(point + 4U);
            }
        }
    }
    hle_scratch_release(point_mark);

    if (hle_vm_accessible(SPINWIN_INPUT_CHANGED, 4U))
        MEM32(SPINWIN_INPUT_CHANGED) = 0U;

    if (hle_vm_accessible(SPINWIN_TEXT_ACTIVE, 4U) &&
        MEM32(SPINWIN_TEXT_ACTIVE) == 0U) {
        /* Normal input: turn just-pressed bytes (1) into held (2), and
         * one-frame release bytes (3) into idle (0). */
        if (hle_vm_accessible(SPINWIN_KEY_STATE, UINT32_C(0x100))) {
            for (uint32_t key = 0U; key < UINT32_C(0x100); ++key) {
                uint8_t state = MEM8(SPINWIN_KEY_STATE + key);
                if (state == 1U)
                    MEM8(SPINWIN_KEY_STATE + key) = 2U;
                else if (state == 3U)
                    MEM8(SPINWIN_KEY_STATE + key) = 0U;
            }
        }
        g_eax = UINT32_C(0x100);
    } else if (hle_vm_accessible(SPINWIN_TEXT_ACTIVE, 4U) &&
               MEM32(SPINWIN_TEXT_ACTIVE) != 0U &&
               hle_vm_accessible(SPINWIN_KEY_STATE, UINT32_C(0x100))) {
        if (MEM8(SPINWIN_RETURN_KEY) == 1U) {
            spinwin_frame_finish_text(0U);
            MEM8(SPINWIN_RETURN_KEY) = 0U;
        } else if (MEM8(SPINWIN_ESCAPE_KEY) == 1U) {
            spinwin_frame_finish_text(UINT32_MAX);
            MEM8(SPINWIN_ESCAPE_KEY) = 0U;
        } else if (MEM8(SPINWIN_BACKSPACE_KEY) == 1U) {
            const uint32_t length = MEM32(SPINWIN_TEXT_LENGTH);
            if ((int32_t)length > 0) {
                const uint32_t new_length = length - 1U;
                const uint32_t buffer = MEM32(SPINWIN_TEXT_BUFFER);
                MEM32(SPINWIN_TEXT_LENGTH) = new_length;
                if (buffer != 0U && buffer <= UINT32_MAX - new_length &&
                    hle_vm_accessible(buffer + new_length, 1U))
                    MEM8(buffer + new_length) = 0U;
            }
            MEM8(SPINWIN_BACKSPACE_KEY) = 0U;
            g_eax = MEM32(SPINWIN_TEXT_LENGTH);
        } else {
            /* The key table is scanned in ascending virtual-key order. A
             * pressed byte is consumed before capacity/translation checks. */
            for (uint32_t key = 0U; key < UINT32_C(0x100); ++key) {
                uint32_t length;
                uint32_t maximum_length;
                uint32_t buffer;
                uint32_t translated;
                int32_t character;

                if (MEM8(SPINWIN_KEY_STATE + key) != 1U)
                    continue;
                MEM8(SPINWIN_KEY_STATE + key) = 0U;

                length = MEM32(SPINWIN_TEXT_LENGTH);
                maximum_length = MEM32(SPINWIN_TEXT_MAX);
                if ((int32_t)length >= (int32_t)(maximum_length - 1U))
                    continue;

                {
                    const uint32_t translate_args[1] = { key };
                    translated = spinwin_frame_call_local(
                        sub_0040EF10, 1, translate_args);
                }
                character = (int32_t)(int8_t)(uint8_t)translated;
                if (character > (int32_t)MEM32(SPINWIN_TEXT_MAX_CHAR))
                    continue;
                if (character < 0x20)
                    continue;

                buffer = MEM32(SPINWIN_TEXT_BUFFER);
                if (buffer == 0U || buffer > UINT32_MAX - length - 1U ||
                    !hle_vm_accessible(buffer + length, 2U))
                    continue;

                MEM8(buffer + length) = (uint8_t)character;
                MEM8(buffer + length + 1U) = 0U;
                MEM32(SPINWIN_TEXT_LENGTH) = length + 1U;
                g_eax = length + 1U;
            }
        }
    }

    g_ebx = saved_ebx;
    g_esi = saved_esi;
    mach_leave();

    /* Every exit follows POP EBX; ADD ESP,8; RET. */
    _flag_a = entry_esp - 8U;
    _flag_b = 8U;
    _cf = (_flag_a + 8U) < _flag_a ? 1U : 0U;
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
