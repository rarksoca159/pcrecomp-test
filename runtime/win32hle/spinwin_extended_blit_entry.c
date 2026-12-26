/* Live replacement for SpinWin.exe sub_0040E5E0. */
#include "win32hle.h"
#include "spinwin_extended_blit.h"

#include <stdint.h>
#include <string.h>

void sub_0040E0E0(void);

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void submit_piece(uint32_t *call_stack,
                         uint32_t call_stack_va,
                         const SpinWinBlitPiece *piece)
{
    const uint32_t saved_esp = g_esp;

    call_stack[0] = UINT32_C(0xDEADC0DE);
    call_stack[1] = (uint32_t)piece->destination_x;
    call_stack[2] = (uint32_t)piece->destination_y;
    call_stack[3] = piece->surface_record != NULL
        ? hle_va(piece->surface_record) : 0U;
    call_stack[4] = (uint32_t)piece->source_x;
    call_stack[5] = (uint32_t)piece->source_y;
    call_stack[6] = (uint32_t)piece->width;
    call_stack[7] = (uint32_t)piece->height;

    /* sub_0040E0E0 is a cdecl lifted entry and returns with only RET popped. */
    g_esp = call_stack_va;
    sub_0040E0E0();
    g_esp = saved_esp;
}

void sub_0040E5E0(void)
{
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp;
    uint32_t saved_ecx, saved_ebx, saved_ebp, saved_esi, saved_edi;
    uint32_t call_stack_va = 0U;
    uint32_t scratch_mark = 0U;
    uint32_t *call_stack = NULL;
    SpinWinExtendedBlitRequest request;
    SpinWinExtendedBlitPlan plan;

    RECOMP_ENTER(SPINWIN_EXTENDED_BLIT_FUNCTION);
    entry_esp = g_esp;
    saved_ecx = g_ecx;
    saved_ebx = g_ebx;
    saved_ebp = g_ebp;
    saved_esi = g_esi;
    saved_edi = g_edi;

    mach_enter();
    if (hle_vm_accessible(entry_esp, 0x24U) &&
        hle_vm_accessible(SPINWIN_EXTENDED_BLIT_WIDTH_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_EXTENDED_BLIT_HEIGHT_GLOBAL, 4U)) {
        const uint32_t surface_record_va = MEM32(entry_esp + 0x0CU);
        if (surface_record_va == 0U ||
            hle_vm_accessible(surface_record_va, 0x14U)) {
            memset(&request, 0, sizeof(request));
            request.destination_x = signed_from_u32_bits(MEM32(entry_esp + 4U));
            request.destination_y = signed_from_u32_bits(MEM32(entry_esp + 8U));
            request.surface_record = hle_ptr(surface_record_va);
            request.source_x = signed_from_u32_bits(MEM32(entry_esp + 0x10U));
            request.source_y = signed_from_u32_bits(MEM32(entry_esp + 0x14U));
            request.width = signed_from_u32_bits(MEM32(entry_esp + 0x18U));
            request.height = signed_from_u32_bits(MEM32(entry_esp + 0x1CU));
            /* The guest reads CL, so high bits of argument eight are ignored. */
            request.flags = MEM8(entry_esp + 0x20U);

            plan = spinwin_extended_blit_plan(
                &request,
                signed_from_u32_bits(MEM32(SPINWIN_EXTENDED_BLIT_WIDTH_GLOBAL)),
                signed_from_u32_bits(MEM32(SPINWIN_EXTENDED_BLIT_HEIGHT_GLOBAL)));

            if (plan.request_valid && plan.piece_count != 0U) {
                scratch_mark = hle_scratch_mark();
                call_stack_va = hle_scratch(8U * sizeof(uint32_t));
                call_stack = (uint32_t *)hle_ptr(call_stack_va);
                if (call_stack != NULL && call_stack_va != 0U) {
                    for (size_t i = 0U; i < plan.piece_count; ++i)
                        submit_piece(call_stack, call_stack_va, &plan.pieces[i]);
                }
                hle_scratch_release(scratch_mark);
            }
        }
    }
    mach_leave();

    /* The original saves and restores ECX plus all four callee-saved GPRs. */
    g_ecx = saved_ecx;
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_esp = entry_esp + 4U;
}
