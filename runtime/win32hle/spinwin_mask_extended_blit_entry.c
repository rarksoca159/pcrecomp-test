/* Live replacement for SpinWin.exe sub_0040E780. */
#include "win32hle.h"
#include "spinwin_mask_extended_blit.h"
#include "spinwin_mask_blit.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void sub_0040E210(void);

static int32_t signed_from_u32_bits(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void submit_mask_piece(uint32_t *call_stack,
                              uint32_t call_stack_va,
                              const SpinWinBlitPiece *piece,
                              uint32_t source_adjustment)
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
    call_stack[8] = source_adjustment;
    fprintf(stderr, "[maskwrap-hle] call E210 stack=%08X d=(%d,%d) s=(%d,%d) size=(%d,%d) adj=%u\\n", call_stack_va, piece->destination_x, piece->destination_y, piece->source_x, piece->source_y, piece->width, piece->height, source_adjustment);
    g_esp = call_stack_va;
    sub_0040E210();
    fprintf(stderr, "[maskwrap-hle] returned E210 eax=%08X esp=%08X\\n", g_eax, g_esp);
    g_esp = saved_esp;
}

void sub_0040E780(void)
{
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t entry_esp;
    uint32_t saved_ebx, saved_ebp, saved_esi, saved_edi;
    uint32_t scratch_mark = 0U;
    uint32_t scratch_base_va = 0U;
    uint32_t call_stack_va = 0U;
    uint32_t *call_stack = NULL;
    uint32_t source_adjustment = 0U;
    SpinWinExtendedBlitRequest request;
    SpinWinExtendedBlitPlan plan;

    RECOMP_ENTER(SPINWIN_MASK_EXTENDED_BLIT_FUNCTION);
    entry_esp = g_esp;
    saved_ebx = g_ebx;
    saved_ebp = g_ebp;
    saved_esi = g_esi;
    saved_edi = g_edi;

    fprintf(stderr, "[maskwrap-hle] enter esp=%08X\\n", entry_esp);
    mach_enter();
    if (hle_vm_accessible(entry_esp, 0x28U) &&
        hle_vm_accessible(SPINWIN_EXTENDED_BLIT_WIDTH_GLOBAL, 4U) &&
        hle_vm_accessible(SPINWIN_EXTENDED_BLIT_HEIGHT_GLOBAL, 4U)) {
        const uint32_t resource_va = MEM32(entry_esp + 0x0CU);
        if (resource_va != 0U && hle_vm_accessible(resource_va, 0x38U)) {
            memset(&request, 0, sizeof(request));
            request.destination_x = signed_from_u32_bits(
                MEM32(entry_esp + 4U));
            request.destination_y = signed_from_u32_bits(
                MEM32(entry_esp + 8U));
            request.surface_record = hle_ptr(resource_va);
            request.source_x = signed_from_u32_bits(
                MEM32(entry_esp + 0x10U));
            request.source_y = signed_from_u32_bits(
                MEM32(entry_esp + 0x14U));
            request.width = signed_from_u32_bits(
                MEM32(entry_esp + 0x18U));
            request.height = signed_from_u32_bits(
                MEM32(entry_esp + 0x1CU));
            source_adjustment = MEM32(entry_esp + 0x20U);
            request.flags = MEM8(entry_esp + 0x24U);

            fprintf(stderr, "[maskwrap-hle] args resource=%08X adjust=%u flags=%u\\n", resource_va, source_adjustment, request.flags);
            plan = spinwin_mask_extended_blit_plan(
                &request,
                signed_from_u32_bits(
                    MEM32(SPINWIN_EXTENDED_BLIT_WIDTH_GLOBAL)),
                signed_from_u32_bits(
                    MEM32(SPINWIN_EXTENDED_BLIT_HEIGHT_GLOBAL)),
                source_adjustment != 0U &&
                    MEM32(resource_va +
                          SPINWIN_MASK_BLIT_SECONDARY_SURFACE_OFFSET) != 0U);

            fprintf(stderr, "[maskwrap-hle] plan valid=%d pieces=%zu h=%d v=%d\\n", plan.request_valid, plan.piece_count, plan.horizontal_split, plan.vertical_split);
            if (plan.request_valid && plan.piece_count != 0U) {
                scratch_mark = hle_scratch_mark();
                /* Nested hle_call_guest calls push below ESP; reserve stack. */
                scratch_base_va = hle_scratch(4096U + 9U * sizeof(uint32_t));
                call_stack_va = scratch_base_va + 4096U;
                call_stack = (uint32_t *)hle_ptr(call_stack_va);
                fprintf(stderr, "[maskwrap-hle] scratch va=%08X ptr=%p\\n", call_stack_va, (void *)call_stack);
                if (call_stack != NULL && call_stack_va != 0U) {
                    for (size_t i = 0U; i < plan.piece_count; ++i) {
                        submit_mask_piece(call_stack, call_stack_va,
                                          &plan.pieces[i],
                                          source_adjustment);
                    }
                }
                fprintf(stderr, "[maskwrap-hle] release scratch\\n");
                hle_scratch_release(scratch_mark);
            }
        }
    }
    mach_leave();

    /* The PE saves/restores EBX, EBP, ESI and EDI; ECX is scratch state. */
    g_ebx = saved_ebx;
    g_ebp = saved_ebp;
    g_esi = saved_esi;
    g_edi = saved_edi;
    g_esp = entry_esp + 4U;
}
