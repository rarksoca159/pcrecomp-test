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
static uint32_t collision_override;
static uint32_t collision_calls, continue_calls, target_calls;
static uint32_t seen_exception_code, seen_exception_flags;
static uint32_t seen_context_eax, seen_context_ebp;
static uint32_t seen_context_eip, seen_context_esp, seen_context_eflags;

static void check(const char *name, int ok) {
    if (ok) printf("ok    %s\n", name);
    else { printf("FAIL  %s\n", name); failures++; }
}

static void seh_handler_collision(void) {
    const uint32_t sp = g_esp;
    const uint32_t record = MEM32(sp + 4u);
    const uint32_t establisher = MEM32(sp + 8u);
    const uint32_t context = MEM32(sp + 12u);
    const uint32_t dispatcher = MEM32(sp + 16u);

    ++collision_calls;
    seen_exception_code = MEM32(record);
    seen_exception_flags = MEM32(record + 4u);
    seen_context_eax = MEM32(context + 0xB0u);
    seen_context_ebp = MEM32(context + 0xB4u);
    seen_context_eip = MEM32(context + 0xB8u);
    seen_context_esp = MEM32(context + 0xC4u);
    seen_context_eflags = MEM32(context + 0xC0u);
    MEM32(dispatcher) = collision_override ? collision_override : establisher;
    g_eax = 3u;
    g_esp = sp + 4u;
}

static void seh_handler_continue(void) {
    const uint32_t sp = g_esp;
    const uint32_t record = MEM32(sp + 4u);
    const uint32_t context = MEM32(sp + 12u);

    ++continue_calls;
    seen_exception_code = MEM32(record);
    seen_exception_flags = MEM32(record + 4u);
    seen_context_eax = MEM32(context + 0xB0u);
    seen_context_ebp = MEM32(context + 0xB4u);
    seen_context_eip = MEM32(context + 0xB8u);
    seen_context_esp = MEM32(context + 0xC4u);
    seen_context_eflags = MEM32(context + 0xC0u);
    g_eax = 1u;
    g_esp = sp + 4u;
}

static void seh_handler_target(void) {
    ++target_calls;
    g_eax = 1u;
    g_esp += 4u;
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

    /* Run the callbacks above a selected frame. The selected target's
     * handler is deliberately not called by this bounded second-pass walk. */
    {
        const uint32_t exception = first + 0x80u;
        const uint32_t api_entry_esp = g_esp - 0x20u;
        const uint32_t saved_ebp = g_ebp;
        const uint32_t saved_flag_k = g_flag_k;
        const uint32_t saved_flag_a = g_flag_a;
        const uint32_t saved_flag_b = g_flag_b;
        const uint32_t saved_flag_cf = g_flag_cf;
        uint32_t called = 0U;

        check("three unwind records and a synthetic exception record fit",
              hle_vm_accessible(first, 24u) &&
              hle_vm_accessible(exception, 0x20u));

        MEM32(first) = second;
        MEM32(first + 4u) = 0x00400900u;
        MEM32(second) = third;
        MEM32(second + 4u) = 0x00400910u;
        MEM32(third) = SEH_END;
        MEM32(third + 4u) = 0x00400920u;
        MEM32(exception) = 0xE1234567u;
        MEM32(exception + 4u) = 0U;
        MEM32(exception + 8u) = 0U;
        MEM32(exception + 12u) = 0x00403000u;
        MEM32(exception + 16u) = 0U;
        MEM32(fs) = first;

        /* NumberParameters is bounded by the x86 EXCEPTION_RECORD's
         * fifteen-entry ExceptionInformation array. */
        MEM32(exception + 0x10u) = 16u;
        called = 99U;
        g_esp = api_entry_esp;
        status = hle_guest_seh_run_unwind_handlers(
            third, 0x00402000u, exception, 0U, &called);
        check("malformed exception parameter counts are rejected before callbacks",
              status == HLE_GUEST_SEH_BAD_EXCEPTION_RECORD &&
              called == 0U && MEM32(fs) == first);
        MEM32(exception + 0x10u) = 0U;

        collision_calls = continue_calls = target_calls = 0U;
        collision_override = 0U;
        seen_exception_code = seen_exception_flags = 0U;
        g_ebp = 0x33334444u;
        /* CMP 0x42,0x42 => ZF and PF set, all other modeled arithmetic
         * flags clear; fixed x86 EFLAGS bits produce 0x246. */
        g_flag_k = FK_CMP;
        g_flag_a = 0x42u;
        g_flag_b = 0x42u;
        g_flag_cf = 0U;
        RECOMP_FLAGS_IN();
        g_eax = 0x11112222u;
        g_esp = api_entry_esp;
        status = hle_guest_seh_run_unwind_handlers(
            third, 0x00402000u, exception, 0xAABBCCDDu, &called);

        check("unwind invokes the collision and continue handlers above the target",
              status == HLE_GUEST_SEH_CHAIN_VALID && called == 2U &&
              collision_calls == 1U && continue_calls == 1U);
        check("unwind leaves the target record installed and skips its handler",
              MEM32(fs) == third && target_calls == 0U);
        check("unwind callback sees flags, return EAX, EBP and target EIP",
              seen_exception_flags == 2U &&
              seen_context_eax == 0xAABBCCDDu &&
              seen_context_ebp == 0x33334444u &&
              seen_context_eip == 0x00402000u);
        check("unwind callback sees the post-call stack pointer and EAX is returned",
              seen_context_esp == api_entry_esp + 20u &&
              g_eax == 0xAABBCCDDu);
        check("unwind CONTEXT preserves the modeled guest arithmetic flags",
              seen_context_eflags == 0x00000246u);
        check("the caller-supplied exception record retains the unwind flag",
              MEM32(exception + 4u) == 2U);

        /* Null ExceptionRecord means STATUS_UNWIND and an exit unwind. */
        MEM32(first) = second;
        MEM32(first + 4u) = 0x00400910u;
        MEM32(second) = SEH_END;
        MEM32(second + 4u) = 0x00400910u;
        MEM32(fs) = first;
        collision_calls = continue_calls = target_calls = 0U;
        seen_exception_code = seen_exception_flags = 0U;
        g_esp = api_entry_esp;
        status = hle_guest_seh_run_unwind_handlers(
            0U, 0x00409999u, 0U, 0x12345678u, &called);

        check("null-record exit unwind synthesizes STATUS_UNWIND and invokes both handlers",
              status == HLE_GUEST_SEH_CHAIN_VALID && called == 2U &&
              continue_calls == 2U && seen_exception_code == 0xC0000027u &&
              seen_exception_flags == 6U);
        check("exit unwind clears FS:[0] and returns its requested EAX",
              MEM32(fs) == SEH_END && g_eax == 0x12345678u);

        /* Unexpected collided-unwind redirection fails closed and restores
         * the caller's exception flags instead of trusting another frame. */
        MEM32(first) = third;
        MEM32(first + 4u) = 0x00400900u;
        MEM32(third) = SEH_END;
        MEM32(third + 4u) = 0x00400920u;
        MEM32(exception + 4u) = 0U;
        MEM32(fs) = first;
        collision_calls = continue_calls = target_calls = 0U;
        collision_override = third;
        g_esp = api_entry_esp;
        status = hle_guest_seh_run_unwind_handlers(
            third, 0x00402000u, exception, 0U, &called);

        check("unexpected collided-unwind redirection is rejected without popping the frame",
              status == HLE_GUEST_SEH_BAD_COLLIDED_FRAME &&
              called == 1U && MEM32(fs) == first &&
              MEM32(exception + 4u) == 0U);
        collision_override = 0U;
        g_ebp = saved_ebp;
        g_flag_k = saved_flag_k;
        g_flag_a = saved_flag_a;
        g_flag_b = saved_flag_b;
        g_flag_cf = saved_flag_cf;
        _flag_k = saved_flag_k;
        _flag_a = saved_flag_a;
        _flag_b = saved_flag_b;
        _cf = saved_flag_cf;
        g_esp = api_entry_esp + 0x20u;
    }

    MEM32(fs) = original_head;
    g_eax = TEST_RESULT;
    RECOMP_REGS_OUT();
    return;
}

const recomp_dispatch_entry_t recomp_dispatch_table[] = {
    { TEST_VA, seh_test_guest },
    { 0x00400900u, seh_handler_collision },
    { 0x00400910u, seh_handler_continue },
    { 0x00400920u, seh_handler_target }
};
const uint32_t recomp_dispatch_count = 4;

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
