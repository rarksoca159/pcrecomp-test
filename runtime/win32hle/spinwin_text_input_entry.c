/*
 * Live replacements for SpinWin.exe:
 *   sub_0040EF10 — virtual-key to ANSI byte translation
 *   sub_0040EF80 — text-input session setup
 *   sub_0040EFD0 — text-input completion and callback dispatch
 */
#include "win32hle.h"

#include <stdint.h>

#define SPINWIN_TEXT_STATE_BYTES UINT32_C(0x008ECD74)
#define SPINWIN_TEXT_ACTIVE      UINT32_C(0x008ED564)
#define SPINWIN_TEXT_BUFFER      UINT32_C(0x008ECF48)
#define SPINWIN_TEXT_MAX_LENGTH UINT32_C(0x008ECE74)
#define SPINWIN_TEXT_LENGTH     UINT32_C(0x008ECEF0)
#define SPINWIN_TEXT_CALLBACK   UINT32_C(0x008ECEF4)
#define SPINWIN_TEXT_MAX_CHAR   UINT32_C(0x008ECEEC)
#define SPINWIN_TEXT_MOUSE_OPT  UINT32_C(0x008ECF2C)

static uint32_t spinwin_text_call_api(uint32_t function, int nargs,
                                      const uint32_t *args,
                                      uint32_t *flag_k, uint32_t *flag_a,
                                      uint32_t *flag_b, uint32_t *flag_cf)
{
    uint32_t result;

    /* Publish the caller's lazy flags around the native -> guest call, then
     * retrieve any flags the import shim left behind. */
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

void sub_0040EF10(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_esi = g_esi;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;
    uint32_t scratch_mark = 0U;
    uint32_t key_state_va = 0U;
    uint32_t translated_word_va = 0U;

    RECOMP_ENTER(UINT32_C(0x0040EF10));
    mach_enter();

    if (entry_esp <= UINT32_MAX - 4U &&
        hle_vm_accessible(entry_esp + 4U, 4U)) {
        const uint32_t virtual_key = MEM32(entry_esp + 4U);
        const uint32_t get_layout = hle_resolve("GetKeyboardLayout");
        const uint32_t get_state = hle_resolve("GetKeyboardState");
        const uint32_t map_virtual_key = hle_resolve("MapVirtualKeyExA");
        const uint32_t to_ascii = hle_resolve("ToAsciiEx");

        if (get_layout != 0U && get_state != 0U &&
            map_virtual_key != 0U && to_ascii != 0U) {
            const uint32_t layout_args[1] = { 0U };
            const uint32_t layout =
                spinwin_text_call_api(get_layout, 1, layout_args,\n                    &_flag_k, &_flag_a, &_flag_b, &_cf);

            scratch_mark = hle_scratch_mark();
            key_state_va = hle_scratch(UINT32_C(0x100));
            translated_word_va = hle_scratch(4U);

            if (key_state_va != 0U && translated_word_va != 0U &&
                hle_vm_accessible(key_state_va, UINT32_C(0x100)) &&
                hle_vm_accessible(translated_word_va, 2U)) {
                uint32_t state_args[1] = { key_state_va };

                MEM32(translated_word_va) = 0U;
                if (spinwin_text_call_api(get_state, 1, state_args,\n                                          &_flag_k, &_flag_a, &_flag_b, &_cf) != 0U) {
                    const uint32_t map_args[3] = {
                        virtual_key, 0U, layout
                    };
                    uint32_t scan_code;
                    uint32_t ascii_args[6];

                    /* These are the two temporary pointers held in ECX/EDX
                     * for the ToAsciiEx call in the lifted body.
                     */
                    g_ecx = translated_word_va;
                    g_edx = key_state_va;
                    scan_code =
                        spinwin_text_call_api(map_virtual_key, 3, map_args,\n                            &_flag_k, &_flag_a, &_flag_b, &_cf);

                    ascii_args[0] = virtual_key;
                    ascii_args[1] = scan_code;
                    ascii_args[2] = key_state_va;
                    ascii_args[3] = translated_word_va;
                    ascii_args[4] = 0U;
                    ascii_args[5] = layout;

                    if (spinwin_text_call_api(to_ascii, 6, ascii_args,\n                                              &_flag_k, &_flag_a, &_flag_b, &_cf) != 0U) {
                        const uint32_t word =
                            (uint32_t)MEM8(translated_word_va) |
                            ((uint32_t)MEM8(translated_word_va + 1U) << 8);
                        result = word <= UINT32_C(0xFF)
                            ? word : (word & UINT32_C(0xFF00));
                    }
                }
            }
            hle_scratch_release(scratch_mark);
        }
    }

    g_eax = result;
    g_esi = saved_esi;
    g_edi = saved_edi;
    mach_leave();

    /* All original paths reach ADD ESP,0x104 before the plain RET. */
    _flag_a = entry_esp - UINT32_C(0x104);
    _flag_b = UINT32_C(0x104);
    _cf = entry_esp < UINT32_C(0x104) ? 1U : 0U;
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

/* The guest supplies a valid NUL-terminated byte buffer but no size. The HLE
 * adapter stops at unreadable guest memory or a generous safety ceiling.
 */
void sub_0040EF80(void)
{
    const uint32_t entry_esp = g_esp;
    const uint32_t saved_edi = g_edi;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t buffer = 0U;
    uint32_t maximum_length = 0U;
    uint32_t callback = 0U;
    uint32_t maximum_character = 0U;
    uint32_t finish_on_mouse_move = 0U;
    uint32_t length = 0U;
    int terminated = 0;

    RECOMP_ENTER(UINT32_C(0x0040EF80));
    mach_enter();

    if (entry_esp <= UINT32_MAX - UINT32_C(0x14) &&
        hle_vm_accessible(entry_esp + 4U, UINT32_C(0x14))) {
        buffer = MEM32(entry_esp + 4U);
        maximum_length = MEM32(entry_esp + 8U);
        callback = MEM32(entry_esp + UINT32_C(0x0C));
        maximum_character = MEM32(entry_esp + UINT32_C(0x10));
        finish_on_mouse_move = MEM32(entry_esp + UINT32_C(0x14));

        if (buffer != 0U) {
            while (length < UINT32_C(0x100000) &&
                   buffer <= UINT32_MAX - length) {
                const uint32_t address = buffer + length;
                if (!hle_vm_accessible(address, 1U))
                    break;
                if (MEM8(address) == 0U) {
                    terminated = 1;
                    break;
                }
                ++length;
            }
        }

        if (terminated) {
            MEM32(SPINWIN_TEXT_ACTIVE) = UINT32_MAX;
            MEM32(SPINWIN_TEXT_BUFFER) = buffer;
            MEM32(SPINWIN_TEXT_MAX_LENGTH) = maximum_length;
            MEM32(SPINWIN_TEXT_LENGTH) = length;
            MEM32(SPINWIN_TEXT_CALLBACK) = callback;
            MEM32(SPINWIN_TEXT_MAX_CHAR) = maximum_character;
            MEM32(SPINWIN_TEXT_MOUSE_OPT) = finish_on_mouse_move;

            g_eax = finish_on_mouse_move;
            g_ecx = callback;
            g_edx = maximum_character;
            _flag_a = length + 1U;
            _flag_b = 1U;
            _cf = 0U;
            _flag_k = FK_DEC;
        } else {
            g_eax = 0U;
            _flag_a = 0U;
            _flag_b = 0U;
            _cf = 0U;
            _flag_k = FK_TEST;
        }
    } else {
        g_eax = 0U;
        _flag_a = 0U;
        _flag_b = 0U;
        _cf = 0U;
        _flag_k = FK_TEST;
    }

    g_edi = saved_edi;
    mach_leave();

    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}

static void spinwin_text_reset_guest_state(void)
{
    static const uint32_t clear_words[] = {
        UINT32_C(0x008ECE7C),
        UINT32_C(0x008EE678),
        UINT32_C(0x008EEE90),
        UINT32_C(0x008EE67C),
        UINT32_C(0x008EEE94),
        UINT32_C(0x008ED554),
        UINT32_C(0x008ECEA8),
        UINT32_C(0x008ECB84),
        UINT32_C(0x008ECCB4)
    };

    if (hle_vm_accessible(SPINWIN_TEXT_STATE_BYTES, UINT32_C(0x100))) {
        for (uint32_t i = 0U; i < UINT32_C(0x40); ++i)
            MEM32(SPINWIN_TEXT_STATE_BYTES + i * 4U) = 0U;
    }
    for (size_t i = 0U; i < sizeof clear_words / sizeof clear_words[0]; ++i) {
        if (hle_vm_accessible(clear_words[i], 4U))
            MEM32(clear_words[i]) = 0U;
    }
    g_eax = 0U;
    g_ecx = 0U;
}

void sub_0040EFD0(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t active = 0U;
    uint32_t callback = 0U;

    RECOMP_ENTER(UINT32_C(0x0040EFD0));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_TEXT_ACTIVE, 4U))
        active = MEM32(SPINWIN_TEXT_ACTIVE);

    g_eax = active;
    _flag_a = active;
    _flag_b = active;
    _cf = 0U;
    _flag_k = FK_TEST;

    if (active != 0U) {
        if (hle_vm_accessible(SPINWIN_TEXT_ACTIVE, 4U))
            MEM32(SPINWIN_TEXT_ACTIVE) = 0U;

        spinwin_text_reset_guest_state();

        if (hle_vm_accessible(SPINWIN_TEXT_CALLBACK, 4U))
            callback = MEM32(SPINWIN_TEXT_CALLBACK);

        g_eax = callback;
        _flag_a = callback;
        _flag_b = callback;
        _cf = 0U;
        _flag_k = FK_TEST;

        if (callback != 0U && entry_esp <= UINT32_MAX - 4U &&
            hle_vm_accessible(entry_esp + 4U, 4U)) {
            const uint32_t callback_argument = MEM32(entry_esp + 4U);
            const uint32_t callback_args[1] = { callback_argument };

            g_ecx = callback_argument;
            RECOMP_FLAGS_OUT();
            g_eax = hle_call_guest(callback, 1, callback_args);
            RECOMP_FLAGS_IN();
            g_ecx = callback_argument;
        }
    }

    mach_leave();

    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
