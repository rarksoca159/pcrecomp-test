/*
 * guest_seh_selftest.c - validates in-stack x86 registration chains and
 * rejects malformed pointers before any handler can be called.
 */
#define RECOMP_GENERATED_CODE
#include <stdint.h>
#include <stdio.h>
#include "win32hle.h"

extern int hle_debug_machine_depth(void);

#define TEST_VA     0x00400800u
#define TEST_RESULT 0x53454831u
#define SEH_END     0xFFFFFFFFu

static int failures;

static void check(const char *name, int ok) {
    if (ok) printf("ok    %s\n", name);
    else { printf("FAIL  %s\n", name); failures++; }
}

static void seh_test_guest(void) {
    uint32_t _cf = 0, _flag_a = 0, _flag_b = 0, _flag_k = FK_NONE;
    uint32_t fs = g_fs_base;
    uint32_t limit = MEM32(fs + 8u);
    uint32_t base = MEM32(fs + 4u);
    uint32_t first = (limit + 0x100u + 3u) & ~3u;
    uint32_t second = first + 8u;
    uint32_t third = second + 8u;
    uint32_t original_head = MEM32(fs);
    hle_guest_seh_chain_info info;
    hle_guest_seh_status status;

    check("test records fit inside the active guest stack",
          second <= base - 8u && hle_vm_accessible(first, 16u));

    MEM32(first) = second;
    MEM32(first + 4u) = 0x00401000u;
    MEM32(second) = SEH_END;
    MEM32(second + 4u) = 0x00402000u;
    MEM32(fs) = first;

    status = hle_guest_seh_validate_chain(second, &info);
    check("two-record chain validates and locates the target",
          status == HLE_GUEST_SEH_CHAIN_VALID &&
          info.head == first && info.tail == second &&
          info.target_previous == first && info.record_count == 2);
    check("whole-chain validation accepts an exit-unwind target",
          hle_guest_seh_validate_chain(0, &info) == HLE_GUEST_SEH_CHAIN_VALID &&
          info.record_count == 2);

    check("a stack address absent from the chain is not accepted as a target",
          hle_guest_seh_validate_chain(third, NULL) == HLE_GUEST_SEH_TARGET_NOT_FOUND);
    check("an unaligned target is rejected before dereference",
          hle_guest_seh_validate_chain(first + 1u, NULL) == HLE_GUEST_SEH_BAD_TARGET_ADDRESS);

    MEM32(fs) = first + 1u;
    check("an unaligned FS:[0] head is rejected",
          hle_guest_seh_validate_chain(0, NULL) == HLE_GUEST_SEH_BAD_RECORD_ADDRESS);

    MEM32(fs) = first;
    MEM32(second) = first;
    check("a backward link is rejected as cyclic/non-monotonic",
          hle_guest_seh_validate_chain(0, NULL) == HLE_GUEST_SEH_NON_MONOTONIC_CHAIN);

    MEM32(second) = SEH_END;
    MEM32(first) = limit - 8u;
    check("a Next pointer below StackLimit is rejected",
          hle_guest_seh_validate_chain(0, NULL) == HLE_GUEST_SEH_BAD_NEXT_ADDRESS);

    MEM32(first) = second;
    MEM32(fs) = limit - 8u;
    check("an FS:[0] head below StackLimit is rejected",
          hle_guest_seh_validate_chain(0, NULL) == HLE_GUEST_SEH_BAD_RECORD_ADDRESS);

    MEM32(fs) = SEH_END;
    check("the empty exception chain validates for exit unwind",
          hle_guest_seh_validate_chain(0, &info) == HLE_GUEST_SEH_CHAIN_VALID &&
          info.record_count == 0 && info.tail == 0);
    check("the empty exception chain cannot contain a target",
          hle_guest_seh_validate_chain(first, NULL) == HLE_GUEST_SEH_TARGET_NOT_FOUND);

    MEM32(fs) = original_head;
    g_eax = TEST_RESULT;
    RECOMP_REGS_OUT();
    return;
}

const recomp_dispatch_entry_t recomp_dispatch_table[] = {
    { TEST_VA, seh_test_guest }
};
const uint32_t recomp_dispatch_count = 1;

int main(void) {
    uint32_t result;
    hle_mem_init();
    result = hle_call_guest(TEST_VA, 0, NULL);
    check("self-test guest returned through the ordinary call path",
          result == TEST_RESULT);
    check("guest machine depth returned to zero",
          hle_debug_machine_depth() == 0);

    if (!failures) printf("guest_seh_selftest: all checks passed\n");
    else printf("guest_seh_selftest: %d failure(s)\n", failures);
    return failures != 0;
}
