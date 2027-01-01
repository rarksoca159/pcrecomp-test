/*
 * guest_seh.c - bounds-checked validation of a guest x86 SEH registration chain.
 *
 * This deliberately does not execute handlers. It establishes that FS:[0]
 * and every {Next, Handler} record describe an increasing chain of live guest
 * stack records before a later search/unwind implementation is allowed to
 * dereference them.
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
    default: return "unknown guest SEH validation status";
    }
}
