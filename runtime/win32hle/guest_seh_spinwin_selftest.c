/*
 * guest_seh_spinwin_selftest.c
 *
 * Integration test: drive the real Spin & Win 0x00414AE4 callback through
 * host_lite's native-to-guest dispatch while the guest SEH unwind walker is
 * active. This tests the callback ABI, guest dispatcher output DWORD, and
 * nested machine-lock accounting together.
 */
#include <stdint.h>
#include <stdio.h>
#include "win32hle.h"

#define TEST_VA 0x00400800u
#define TEST_RESULT 0x53454832u
#define SEH_END 0xFFFFFFFFu
#define SPINWIN_CPP_HANDLER 0x004149D2u
#define SPINWIN_FILTER 0x00414AE4u
#define TEST_RTL_UNWIND_VA 0x00400930u

extern void sub_00414820(void);
extern void sub_004149D2(void);
extern void sub_00414AC4(void);
extern void sub_00414AE4(void);
extern void sub_00414B06(void);
extern void sub_00414B9A(void);
extern void sub_004196CC(void);

/* The accepted-filter path exercises the C++ handler's nested RtlUnwind. */
static void scope_filter_accept(void) { g_eax = 1U; }
static void rtl_unwind_thunk(void) { hle_guest_seh_rtl_unwind(); }

/* First-pass type search is unrelated to the second-pass unwind tests. */
static void unexpected_dispatch(void) {
    hle_fatal("unexpected first-pass type search from unwind integration test");
}
extern int hle_debug_machine_depth(void);

static unsigned int failures;
static uint32_t scope_cleanup_calls;
static uint32_t scope_cleanup_ebp;

static uint32_t invoke_rtl_unwind(uint32_t target_frame, uint32_t target_ip,
                                  uint32_t exception_record,
                                  uint32_t return_value) {
    const uint32_t args[4] = {
        target_frame, target_ip, exception_record, return_value
    };
    return hle_call_guest(TEST_RTL_UNWIND_VA, 4, args);
}

static void scope_cleanup_funclet(void) {
    ++scope_cleanup_calls;
    scope_cleanup_ebp = g_ebp;
    /* The generated indirect CALL pushed only its synthetic return address. */
    g_esp += 4U;
}

static void check(const char *name, int condition) {
    if (condition) printf("ok    %s\n", name);
    else { printf("FAIL  %s\n", name); ++failures; }
}

static void integration_guest(void) {
    const uint32_t fs = g_fs_base;
    const uint32_t limit = MEM32(fs + 8u);
    const uint32_t base = MEM32(fs + 4u);
    const uint32_t frame = (limit + 0x180u + 3u) & ~3u;
    const uint32_t target = frame + 8u;
    const uint32_t saved_head = MEM32(fs);
    uint32_t result;

    check("real callback test records fit within the guest stack",
          target <= base - 8u && hle_vm_accessible(frame, 16u));
    if (target > base - 8u || !hle_vm_accessible(frame, 16u)) {
        g_eax = 0U;
        return;
    }

    MEM32(frame) = target;
    MEM32(frame + 4u) = SPINWIN_FILTER;
    MEM32(target) = SEH_END;
    MEM32(target + 4u) = SPINWIN_FILTER;
    MEM32(fs) = frame;

    /* Exercise the public stdcall import body through guest dispatch, with a
     * real caller-supplied EXCEPTION_RECORD and the binary's TargetIp. */
    {
        const uint32_t exception = frame + 0x180u;
        MEM32(exception + 0x00u) = 0xE1234567u;
        MEM32(exception + 0x04u) = 0x10u;
        MEM32(exception + 0x08u) = 0U;
        MEM32(exception + 0x0Cu) = 0x00403000u;
        MEM32(exception + 0x10u) = 0U;
        const uint32_t wrapper_args[2] = { target, exception };
        result = hle_call_guest(0x00414820u, 2, wrapper_args);
        printf("RtlUnwind wrapper result=0x%08X exception_flags=0x%08X\\n",
               result, MEM32(exception + 4u));
        check("real sub_00414820 wrapper returns the masked exception flags",
              result == 0x10u);
        check("real sub_00414820 wrapper clears EXCEPTION_UNWINDING in the record",
              MEM32(exception + 4u) == 0x10u);
        check("real 0x00414AE4 callback runs and wrapper reconnects the target chain",
              MEM32(fs) == frame && MEM32(frame) == target &&
              MEM32(frame + 4u) == SPINWIN_FILTER);
    }
    check("real sub_00414820 wrapper leaves the outer registration installed",
          MEM32(fs) == frame);
    check("real RtlUnwind wrapper returns with the outer machine depth intact",
          hle_debug_machine_depth() == 1);

    /*
     * A real first-pass filter accepts an exception in sub_004196CC. That
     * path calls sub_00414AC4, which makes a nested RtlUnwind to the current
     * registration. The thunk must return through the real wrapper before
     * the scope cleanup and accepted funclet continue.
     */
    {
        const uint32_t cpp_frame = frame;
        const uint32_t scope_table = frame + 0x100u;
        const uint32_t exception = frame + 0x180u;
        const uint32_t context = frame + 0x1A0u;
        const uint32_t call_args[3] = { exception, cpp_frame, context };

        MEM32(cpp_frame) = SEH_END;
        MEM32(cpp_frame + 4u) = 0x004196CCu;
        MEM32(cpp_frame + 8u) = scope_table;
        MEM32(cpp_frame + 0x0Cu) = 0U;
        MEM32(scope_table) = SEH_END;
        MEM32(scope_table + 4u) = 0x00401010u;
        MEM32(scope_table + 8u) = 0x00401000u;
        MEM32(exception + 0x00u) = 0xE1234567u;
        MEM32(exception + 0x04u) = 0U;
        MEM32(exception + 0x08u) = 0U;
        MEM32(exception + 0x0Cu) = 0x00403000u;
        MEM32(exception + 0x10u) = 0U;
        MEM32(fs) = cpp_frame;
        scope_cleanup_calls = 0U;
        scope_cleanup_ebp = 0U;

        (void)hle_call_guest(0x004196CCu, 3, call_args);

        check("accepted C++ filter returns through nested sub_00414AC4 RtlUnwind",
              MEM32(fs) == cpp_frame);
        check("nested RtlUnwind completes the accepted scope's cleanup funclet",
              MEM32(cpp_frame + 0x0Cu) == SEH_END &&
              scope_cleanup_calls == 1U);
        check("nested cleanup funclet runs with EBP at establisher plus 0x10",
              scope_cleanup_ebp == cpp_frame + 0x10u);
        check("nested RtlUnwind preserves the enclosing machine depth",
              hle_debug_machine_depth() == 1);
    }

    /* Exercise the actual C++ frame cleanup handler. It calls generated
     * __local_unwind2 (0x00414B06), which walks the three-DWORD scope entry
     * and calls its cleanup funclet through the guest dispatch table. */
    {
        const uint32_t cpp_scope_frame = frame;
        const uint32_t scope_target = frame + 0x80u;
        const uint32_t scope_table = frame + 0x100u;
        const uint32_t cleanup_va = 0x00401000u;

        MEM32(cpp_scope_frame) = scope_target;
        MEM32(cpp_scope_frame + 4u) = 0x004196CCu;
        MEM32(cpp_scope_frame + 8u) = scope_table;
        MEM32(cpp_scope_frame + 0x0Cu) = 0U;
        MEM32(scope_target) = SEH_END;
        MEM32(scope_target + 4u) = SPINWIN_FILTER;
        MEM32(scope_table) = SEH_END;
        MEM32(scope_table + 4u) = 0U;
        MEM32(scope_table + 8u) = cleanup_va;
        MEM32(fs) = cpp_scope_frame;
        scope_cleanup_calls = 0U;
        scope_cleanup_ebp = 0U;
        result = invoke_rtl_unwind(scope_target, 0x00414ADCu, 0U,
                                   0x56473829u);

        check("real 0x004196CC handler and generated 0x00414B06 cleanup run",
              result == 0x56473829u && scope_cleanup_calls == 1U);
        check("real local-unwind updates the C++ frame to state -1",
              MEM32(cpp_scope_frame + 0x0Cu) == SEH_END);
        check("cleanup funclet runs with EBP at establisher plus 0x10",
              scope_cleanup_ebp == cpp_scope_frame + 0x10u);
        check("C++ cleanup path preserves target registration and ReturnValue",
              MEM32(fs) == scope_target && result == 0x56473829u &&
              hle_debug_machine_depth() == 1);
    }

    /* The game's C++ handler uses EXCEPTION_UNWINDING to take its
     * disposition-1 path and marks the establisher's +0x24 completion field.
     * Follow it with the real 0x00414AE4 collided-unwind filter. */
    {
        const uint32_t cpp_frame = frame;
        const uint32_t filter_frame = frame + 0x40u;
        const uint32_t target_frame = frame + 0x80u;

        MEM32(cpp_frame) = filter_frame;
        MEM32(cpp_frame + 4u) = SPINWIN_CPP_HANDLER;
        MEM32(cpp_frame + 0x24u) = 0U;
        MEM32(filter_frame) = target_frame;
        MEM32(filter_frame + 4u) = SPINWIN_FILTER;
        MEM32(target_frame) = SEH_END;
        MEM32(target_frame + 4u) = SPINWIN_FILTER;
        MEM32(fs) = cpp_frame;
        result = invoke_rtl_unwind(target_frame, 0x00414848u, 0U,
                                   0x10293847u);

        check("real C++ handler and real collided-unwind filter both execute",
              result == 0x10293847u);
        check("real C++ unwind handler marks its frame complete and advances",
              MEM32(cpp_frame + 0x24u) == 1U &&
              MEM32(fs) == target_frame);
        check("mixed real-handler path preserves ReturnValue and machine depth",
              result == 0x10293847u && hle_debug_machine_depth() == 1);
    }

    /* Now unwind both real callback frames to the end marker. NULL target
     * must set EXIT_UNWIND as well as UNWINDING, so the real callback returns
     * disposition 3 for both registrations. */
    MEM32(frame) = target;
    MEM32(frame + 4u) = SPINWIN_FILTER;
    MEM32(target) = SEH_END;
    MEM32(target + 4u) = SPINWIN_FILTER;
    MEM32(fs) = frame;
    result = invoke_rtl_unwind(0U, 0x00414ADCu, 0U, 0x24681357u);

    check("real 0x00414AE4 callbacks handle both records in exit unwind",
          result == 0x24681357u);
    check("real collided-unwind callbacks clear FS:[0] for exit unwind",
          MEM32(fs) == SEH_END);
    check("real exit-unwind callbacks preserve ReturnValue and machine depth",
          result == 0x24681357u && hle_debug_machine_depth() == 1);
    MEM32(fs) = saved_head;
    g_eax = TEST_RESULT;
}

const recomp_dispatch_entry_t recomp_dispatch_table[] = {
    { TEST_VA, integration_guest },
    { TEST_RTL_UNWIND_VA, hle_guest_seh_rtl_unwind },
    { 0x00401000u, scope_cleanup_funclet },
    { 0x00401010u, scope_filter_accept },
    { 0x00414820u, sub_00414820 },
    { SPINWIN_CPP_HANDLER, sub_004149D2 },
    { 0x00414AC4u, sub_00414AC4 },
    { SPINWIN_FILTER, sub_00414AE4 },
    { 0x00414B06u, sub_00414B06 },
    { 0x00414B9Au, sub_00414B9A },
    { 0x004166FBu, unexpected_dispatch },
    { 0x004196CCu, sub_004196CC },
    { 0x0041C440u, rtl_unwind_thunk }
};
const uint32_t recomp_dispatch_count = 13U;

int main(void) {
    uint32_t result;
    hle_mem_init();
    result = hle_call_guest(TEST_VA, 0, NULL);
    check("integration guest returned normally", result == TEST_RESULT);
    check("host machine depth returned to zero", hle_debug_machine_depth() == 0);
    if (failures == 0U)
        puts("guest_seh_spinwin_selftest: all checks passed");
    else
        printf("guest_seh_spinwin_selftest: %u failure(s)\n", failures);
    return failures != 0U;
}
