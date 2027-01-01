/*
 * guest_seh.c - bounds-checked validation and bounded second-pass handler walk
 * for the guest x86 SEH registration chain.
 *
 * Handler execution is deliberately limited to the verified ContinueSearch
 * and same-frame ExceptionCollidedUnwind subset. This is not yet a complete
 * Windows dispatcher or RtlUnwind implementation.
 */
#include <stdint.h>
#include <string.h>
#include "win32hle.h"

#define GUEST_SEH_END 0xFFFFFFFFu
#define GUEST_TIB_MIN_SIZE 0x0Cu

static int stack_record_address(uint32_t address, uint32_t limit,
                                uint32_t base) {
    if ((address & 3u) || address < limit || base < 8u ||
        address > base - 8u)
        return 0;
    return hle_vm_accessible(address, 8u);
}

hle_guest_seh_status hle_guest_seh_validate_chain(
    uint32_t target_frame, hle_guest_seh_chain_info *info) {
    uint32_t limit, base, head, record, previous = 0;
    uint32_t count = 0;
    uint64_t max_records;

    if (info) memset(info, 0, sizeof *info);

    /* The guest TIB is itself guest memory. Check it before reading FS:[0]. */
    if (!g_fs_base || g_fs_base > UINT32_MAX - GUEST_TIB_MIN_SIZE ||
        !hle_vm_accessible(g_fs_base, GUEST_TIB_MIN_SIZE))
        return HLE_GUEST_SEH_BAD_TIB;

    limit = MEM32(g_fs_base + 8u);
    base  = MEM32(g_fs_base + 4u);
    if (limit >= base || (limit & 3u) || (base & 3u) ||
        (uint64_t)base - limit < 8u ||
        !hle_vm_accessible(limit, base - limit))
        return HLE_GUEST_SEH_BAD_STACK_BOUNDS;

    head = MEM32(g_fs_base);
    if (info) {
        info->head = head;
        info->stack_limit = limit;
        info->stack_base = base;
    }

    /* A non-null target must at least be a valid stack-record address. */
    if (target_frame &&
        !stack_record_address(target_frame, limit, base))
        return HLE_GUEST_SEH_BAD_TARGET_ADDRESS;

    if (head == GUEST_SEH_END)
        return target_frame ? HLE_GUEST_SEH_TARGET_NOT_FOUND
                            : HLE_GUEST_SEH_CHAIN_VALID;

    if (!stack_record_address(head, limit, base))
        return HLE_GUEST_SEH_BAD_RECORD_ADDRESS;

    /* Records are at least two DWORDs and Next points toward older frames,
     * hence to a strictly higher address. This also rejects cycles. */
    max_records = ((uint64_t)base - limit) / 8u;
    record = head;
    while (record != GUEST_SEH_END) {
        uint32_t next;

        if (!stack_record_address(record, limit, base))
            return HLE_GUEST_SEH_BAD_RECORD_ADDRESS;

        count++;
        if ((uint64_t)count > max_records)
            return HLE_GUEST_SEH_NON_MONOTONIC_CHAIN;

        if (target_frame == record && info)
            info->target_previous = previous;

        next = MEM32(record);
        if (next != GUEST_SEH_END) {
            if (!stack_record_address(next, limit, base))
                return HLE_GUEST_SEH_BAD_NEXT_ADDRESS;
            if ((uint64_t)next < (uint64_t)record + 8u)
                return HLE_GUEST_SEH_NON_MONOTONIC_CHAIN;
        }

        previous = record;
        record = next;
    }

    if (info) {
        info->tail = previous;
        info->record_count = count;
    }

    if (target_frame) {
        int found = 0;
        /* The chain is small and already bounded by the stack span. Search
         * again rather than allocating a temporary host-side record array. */
        record = head;
        while (record != GUEST_SEH_END) {
            if (record == target_frame) { found = 1; break; }
            record = MEM32(record);
        }
        if (!found) return HLE_GUEST_SEH_TARGET_NOT_FOUND;
    }

    return HLE_GUEST_SEH_CHAIN_VALID;
}

const char *hle_guest_seh_status_name(hle_guest_seh_status status) {
    switch (status) {
    case HLE_GUEST_SEH_CHAIN_VALID: return "valid";
    case HLE_GUEST_SEH_BAD_TIB: return "bad TIB";
    case HLE_GUEST_SEH_BAD_STACK_BOUNDS: return "bad stack bounds";
    case HLE_GUEST_SEH_BAD_RECORD_ADDRESS: return "bad registration record";
    case HLE_GUEST_SEH_BAD_NEXT_ADDRESS: return "bad Next pointer";
    case HLE_GUEST_SEH_NON_MONOTONIC_CHAIN: return "non-monotonic or cyclic chain";
    case HLE_GUEST_SEH_BAD_TARGET_ADDRESS: return "bad target frame address";
    case HLE_GUEST_SEH_TARGET_NOT_FOUND: return "target frame is not in the chain";
    case HLE_GUEST_SEH_BAD_EXCEPTION_RECORD: return "bad exception record";
    case HLE_GUEST_SEH_BAD_HANDLER: return "handler is not in the guest dispatch table";
    case HLE_GUEST_SEH_BAD_DISPOSITION: return "unsupported handler disposition";
    case HLE_GUEST_SEH_BAD_COLLIDED_FRAME: return "unsupported collided-unwind target";
    case HLE_GUEST_SEH_SCRATCH_UNAVAILABLE: return "could not allocate guest unwind context";
    case HLE_GUEST_SEH_HANDLER_CHANGED_CHAIN: return "handler changed the active registration chain";
    default: return "unknown guest SEH validation status";
    }
}


/*
 * Bounded first implementation of the x86 second-pass handler walk.
 *
 * Each handler is called with the 32-bit x86 language-handler ABI:
 *   (ExceptionRecord, EstablisherFrame, ContextRecord, DispatcherContext)
 * The guest DispatcherContext slot is the byte-verified one-DWORD output
 * location used by Spin & Win's 0x00414AE4 handler.
 *
 * The walker deliberately stops short of transferring to TargetIp. It only
 * executes the callbacks and updates FS:[0]; callers must not treat this as
 * a complete RtlUnwind implementation until collided/nested unwind behavior
 * and the target-frame restoration are covered by further tests.
 */
#define GUEST_SEH_END 0xFFFFFFFFu
#define GUEST_SEH_EXCEPTION_UNWINDING 0x00000002u
#define GUEST_SEH_EXCEPTION_EXIT_UNWIND 0x00000004u
#define GUEST_SEH_EXCEPTION_CONTINUE_SEARCH 1u
#define GUEST_SEH_EXCEPTION_COLLIDED_UNWIND 3u
#define GUEST_SEH_STATUS_UNWIND 0xC0000027u
#define GUEST_SEH_CONTEXT_SIZE 0x2CCu
#define GUEST_SEH_SCRATCH_SIZE 0x1000u

extern recomp_func_t recomp_lookup(uint32_t va);

static void guest_seh_build_context(uint32_t context, uint32_t target_frame,
                                    uint32_t target_ip, uint32_t post_call_esp,
                                    uint32_t return_value) {
    /* Windows x86 CONTEXT layout: integer/control fields at the documented
     * 32-bit offsets. The floating-save and debug-register areas are zero. */
    hle_vm_zero(context, GUEST_SEH_CONTEXT_SIZE);
    MEM32(context + 0x00u) = 0x00010007u; /* CONTEXT_FULL */
    MEM32(context + 0x8Cu) = (uint32_t)g_seg_gs;
    MEM32(context + 0x90u) = (uint32_t)g_seg_fs;
    MEM32(context + 0x94u) = (uint32_t)g_seg_es;
    MEM32(context + 0x98u) = (uint32_t)g_seg_ds;
    MEM32(context + 0x9Cu) = g_edi;
    MEM32(context + 0xA0u) = g_esi;
    MEM32(context + 0xA4u) = g_ebx;
    MEM32(context + 0xA8u) = g_edx;
    MEM32(context + 0xACu) = g_ecx;
    MEM32(context + 0xB0u) = return_value;
    MEM32(context + 0xB4u) = g_ebp;
    MEM32(context + 0xB8u) = target_frame ? target_ip : 0u;
    MEM32(context + 0xBCu) = (uint32_t)g_seg_cs;
    /* Keep the emulated arithmetic flags visible to unwind handlers.
     * The current runtime does not persist DF separately, so this context
     * carries the arithmetic tuple with DF clear. */
    MEM32(context + 0xC0u) =
        recomp_eflags(g_flag_k, g_flag_a, g_flag_b, g_flag_cf, 0);
    MEM32(context + 0xC4u) = post_call_esp;
    MEM32(context + 0xC8u) = (uint32_t)g_seg_ss;
}

hle_guest_seh_status hle_guest_seh_run_unwind_handlers(
    uint32_t target_frame, uint32_t target_ip, uint32_t exception_record,
    uint32_t return_value, uint32_t *handlers_called) {
    hle_guest_seh_chain_info chain;
    hle_guest_seh_status status;
    uint32_t scratch, record_va, context_va, dispatcher_va;
    uint32_t exception_va, original_flags = 0U, unwind_flags;
    uint32_t current, called = 0U;

    if (handlers_called) *handlers_called = 0U;
    status = hle_guest_seh_validate_chain(target_frame, &chain);
    if (status != HLE_GUEST_SEH_CHAIN_VALID) return status;

    if (g_esp > UINT32_MAX - 20U)
        return HLE_GUEST_SEH_BAD_STACK_BOUNDS;
    if (exception_record != 0U) {
        uint32_t parameter_count;
        uint32_t record_size;
        if (!hle_vm_accessible(exception_record, 0x14u))
            return HLE_GUEST_SEH_BAD_EXCEPTION_RECORD;
        parameter_count = MEM32(exception_record + 0x10u);
        if (parameter_count > 15u)
            return HLE_GUEST_SEH_BAD_EXCEPTION_RECORD;
        record_size = 0x14u + parameter_count * 4u;
        if (!hle_vm_accessible(exception_record, record_size))
            return HLE_GUEST_SEH_BAD_EXCEPTION_RECORD;
    }

    scratch = hle_vm_reserve(0U, GUEST_SEH_SCRATCH_SIZE);
    if (scratch == 0U) return HLE_GUEST_SEH_SCRATCH_UNAVAILABLE;
    hle_vm_zero(scratch, GUEST_SEH_SCRATCH_SIZE);

    record_va = scratch;
    context_va = scratch + 0x100u;
    dispatcher_va = scratch + 0x500u;
    exception_va = exception_record ? exception_record : record_va;

    unwind_flags = GUEST_SEH_EXCEPTION_UNWINDING;
    if (target_frame == 0U)
        unwind_flags |= GUEST_SEH_EXCEPTION_EXIT_UNWIND;

    if (exception_record == 0U) {
        MEM32(exception_va + 0x00u) = GUEST_SEH_STATUS_UNWIND;
        MEM32(exception_va + 0x04u) = unwind_flags;
        MEM32(exception_va + 0x08u) = 0U;
        MEM32(exception_va + 0x0Cu) = target_ip;
        MEM32(exception_va + 0x10u) = 0U;
    } else {
        original_flags = MEM32(exception_va + 0x04u);
        MEM32(exception_va + 0x04u) = original_flags | unwind_flags;
    }

    guest_seh_build_context(context_va, target_frame, target_ip,
                            g_esp + 20u, return_value);

    status = HLE_GUEST_SEH_CHAIN_VALID;
    current = chain.head;
    while (current != target_frame && current != GUEST_SEH_END) {
        const uint32_t next = MEM32(current);
        const uint32_t handler = MEM32(current + 4u);
        const uint32_t args[4] = {
            exception_va, current, context_va, dispatcher_va
        };
        uint32_t disposition;

        if (handler == 0U || handler == GUEST_SEH_END ||
            recomp_lookup(handler) == NULL) {
            status = HLE_GUEST_SEH_BAD_HANDLER;
            break;
        }

        /* The game callback writes its establisher frame to this DWORD when
         * it returns ExceptionCollidedUnwind (3). */
        MEM32(dispatcher_va) = current;
        disposition = hle_call_guest(handler, 4, args);
        ++called;

        /* A handler may install a temporary record while running, but must
         * restore this active registration before it returns. Nested
         * RtlUnwind is intentionally unsupported in this first pass. */
        if (MEM32(g_fs_base) != current) {
            /* This first pass has no nested-unwind dispatcher state. Restore
             * the active record before failing so a callback cannot leave a
             * malformed head behind. */
            MEM32(g_fs_base) = current;
            status = HLE_GUEST_SEH_HANDLER_CHANGED_CHAIN;
            break;
        }

        if (disposition == GUEST_SEH_EXCEPTION_CONTINUE_SEARCH) {
            current = next;
            MEM32(g_fs_base) = current;
        } else if (disposition == GUEST_SEH_EXCEPTION_COLLIDED_UNWIND) {
            const uint32_t collided_frame = MEM32(dispatcher_va);
            if (collided_frame != current) {
                status = HLE_GUEST_SEH_BAD_COLLIDED_FRAME;
                break;
            }
            current = next;
            MEM32(g_fs_base) = current;
        } else {
            status = HLE_GUEST_SEH_BAD_DISPOSITION;
            break;
        }
    }

    if (status == HLE_GUEST_SEH_CHAIN_VALID) {
        MEM32(g_fs_base) = current;
        g_eax = return_value;
    } else if (exception_record != 0U) {
        MEM32(exception_va + 0x04u) = original_flags;
    }

    if (handlers_called) *handlers_called = called;
    hle_vm_release(scratch, GUEST_SEH_SCRATCH_SIZE);
    return status;
}


/* Win32 RtlUnwind import body. Entry ESP is [ret][TargetFrame][TargetIp]
 * [ExceptionRecord][ReturnValue]. The two observed Spin & Win call sites use
 * the post-call TargetIp values 0x00414848 and 0x00414ADC; after the bounded
 * second-pass walk, an ordinary stdcall return resumes those exact lifted
 * wrapper continuations, which perform their own saved-frame/cleanup work. */
void hle_guest_seh_rtl_unwind(void) {
    const uint32_t target_frame = A32(0);
    const uint32_t target_ip = A32(1);
    const uint32_t exception_record = A32(2);
    const uint32_t return_value = A32(3);
    uint32_t handlers_called = 0U;
    const hle_guest_seh_status status = hle_guest_seh_run_unwind_handlers(
        target_frame, target_ip, exception_record, return_value,
        &handlers_called);

    if (status != HLE_GUEST_SEH_CHAIN_VALID) {
        hle_fatal("RtlUnwind failed: %s (target=0x%08X, ip=0x%08X, caller=0x%08X, handlers=%u)",
                  hle_guest_seh_status_name(status), target_frame, target_ip,
                  g_cur_func, handlers_called);
    }

    RET(return_value, 4);
}
